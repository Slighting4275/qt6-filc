#include "process.h"
#include "../tests/sarcasm/inputs.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <fstream>
#include <future>
#include <initializer_list>
#include <iostream>
#include <span>
#include <sstream>
#include <string_view>
#include <utility>

#include <sys/resource.h>
#include <sys/utsname.h>

#ifndef __FILC__
#error Build this program with fil++.
#endif

namespace {

std::string readFile(const fs::path &path)
{
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file)
        throw std::runtime_error("Cannot read " + path.string());
    const auto length = file.tellg();
    if (length < 0)
        throw std::runtime_error("Cannot size " + path.string());
    std::string result(static_cast<size_t>(length), '\0');
    file.seekg(0);
    if (!file.read(result.data(), result.size()))
        throw std::runtime_error("Cannot read " + path.string());
    return result;
}

void writeFile(const fs::path &path, std::string_view contents)
{
    std::ofstream file(path, std::ios::binary);
    file << contents;
    if (!file)
        throw std::runtime_error("Cannot write " + path.string());
}

std::string replace(std::string_view input, std::string_view from, std::string_view to)
{
    std::string result(input);
    const auto offset = result.find(from);
    if (offset == std::string::npos)
        throw std::runtime_error("Missing fixture text " + std::string(from));
    return result.replace(offset, from.size(), to);
}

void require(bool condition, std::string message)
{
    if (!condition)
        throw std::runtime_error(std::move(message));
}

struct TestRun
{
    const fs::path root = fs::read_symlink("/proc/self/exe").parent_path().parent_path();
    const fs::path fil = env("FILC_ROOT", "/opt/fil");
    const fs::path cc = fil / "bin/filcc";
    const std::string native = env("NATIVE_CC", "clang");
    TemporaryDirectory scratch{root / "build/port-tests"};
    const fs::path out = scratch.path;

    struct Result {
        int status;
        std::string text;
    };

    Result capture(const Args &args, const fs::path &directory = {}, bool combine = false) const
    {
        const auto log = out / "output";
        const auto status = run(args, directory, log, combine);
        return {status, readFile(log)};
    }

    std::string output(const Args &args, const fs::path &directory = {}) const
    {
        auto result = capture(args, directory);
        require(result.status == 0, args.front() + " exited with status " +
                std::to_string(result.status) + "\n" + result.text);
        while (!result.text.empty() && result.text.back() == '\n')
            result.text.pop_back();
        return result.text;
    }

    void expect(const Args &args, int status, std::string_view expected) const
    {
        auto result = capture(args);
        while (!result.text.empty() && result.text.back() == '\n')
            result.text.pop_back();
        require(result.status == status && result.text == expected,
                args.front() + " exited with status " + std::to_string(result.status) +
                "\n" + result.text + "\nExpected " + std::string(expected));
    }

    void reject(const Args &args, std::span<const std::string_view> diagnostics) const
    {
        const auto result = capture(args, {}, true);
        require(result.status != 0 &&
                std::ranges::any_of(diagnostics, [&](std::string_view diagnostic) {
                    return result.text.contains(diagnostic);
                }), "Unexpected result from " + args.front() + " (exit " +
                std::to_string(result.status) + ")\n" + result.text);
    }
};

Args splitCommand(std::string_view command)
{
    Args args;
    std::string word;
    char quote = 0;
    bool escaped = false;
    bool started = false;
    for (const char character : command) {
        if (escaped) {
            word += character;
            escaped = false;
        } else if (character == '\\' && quote != '\'') {
            escaped = true;
            started = true;
        } else if (quote) {
            if (character == quote)
                quote = 0;
            else
                word += character;
        } else if (character == '\'' || character == '"') {
            quote = character;
            started = true;
        } else if (std::isspace(static_cast<unsigned char>(character))) {
            if (started) {
                args.push_back(std::move(word));
                word.clear();
                started = false;
            }
        } else {
            word += character;
            started = true;
        }
    }
    require(!escaped && !quote, "Incomplete quoted argument from Ninja");
    if (started)
        args.push_back(std::move(word));
    return args;
}

Args::iterator option(Args &args, std::string_view name)
{
    const auto found = std::ranges::find(args, name);
    require(found != args.end() && std::next(found) != args.end(),
            "Ninja compiler command is missing " + std::string(name));
    return found;
}

void libdrmFourcc(const TestRun &test, const fs::path &gn)
{
    const fs::path target = "gen/third_party/libdrm/src/generated_static_table_fourcc.h";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 4 &&
            fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "libdrm-fourcc",
            "The libdrm format table must invoke the Fil-C generator directly");

    const auto input = test.out / "drm input.h";
    const auto output = test.out / "format tables" / "generated.h";
    writeFile(input,
              "#define DRM_FORMAT_MOD_VENDOR_NVIDIA 3\r\n"
              "#define DRM_FORMAT_MOD_ARM_TYPE_MISC 1\r\n"
              "#define DRM_FORMAT_MOD_NVIDIA_BLOCK_LINEAR_2D(c, s, g, k, h) 0\r\n"
              "#define DRM_FORMAT_MOD_NVIDIA_16BX2_BLOCK_ONE_GOB \\\r\n"
              "        1\r\n"
              "#define I915_FORMAT_MOD_Yf_TILED 2\r\n"
              "#define DRM_FORMAT_MOD_VENDOR_INTEL 1");
    const Args generate{command[0], command[1], input, output};
    execute(generate, gn);
    const auto generated = readFile(output);
    const auto table = generated.find("static const struct");
    require(table != generated.npos && generated.substr(table) ==
            "static const struct drmFormatModifierInfo drm_format_modifier_table[] = {\n"
            "    { DRM_MODIFIER_INVALID(NONE, INVALID) },\n"
            "    { DRM_MODIFIER_LINEAR(NONE, LINEAR) },\n"
            "    { DRM_MODIFIER_INTEL(Yf_TILED, Yf_TILED) },\n"
            "    { DRM_MODIFIER(NVIDIA, 16BX2_BLOCK_ONE_GOB, 16BX2_BLOCK_ONE_GOB) },\n"
            "};\n"
            "static const struct drmFormatModifierVendorInfo drm_format_modifier_vendor_table[] = {\n"
            "    { DRM_FORMAT_MOD_VENDOR_NVIDIA, \"NVIDIA\" },\n"
            "    { DRM_FORMAT_MOD_VENDOR_INTEL, \"INTEL\" },\n"
            "};\n", "Incorrect libdrm modifier or vendor table");

    const auto timestamp = fs::last_write_time(output) - std::chrono::seconds(10);
    fs::last_write_time(output, timestamp);
    const auto savedTimestamp = fs::last_write_time(output);
    execute(generate, gn);
    require(fs::last_write_time(output) == savedTimestamp,
            "Unchanged libdrm output was rewritten");
    fs::remove(input);
    require(test.capture(generate, gn, true).status != 0 && readFile(output) == generated,
            "Unreadable libdrm input did not preserve the existing output");
    std::cout << "libdrm format and vendor tables passed\n";
}

void gpuWorkarounds(const TestRun &test, const fs::path &gn)
{
    const fs::path target = "gen/gpu/config/gpu_driver_bug_workaround_autogen.h";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 5 &&
            fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "gpu-workarounds",
            "The GPU workaround action must invoke the Fil-C generator directly");

    const auto chromium = test.out / "chromium list.txt";
    const auto skia = test.out / "skia list.txt";
    const auto output = test.out / "generated files" / "workarounds.h";
    writeFile(chromium, "  zeta_99 \r\n shared \r\n");
    writeFile(skia, "\talpha_workaround\rshared");
    const Args generate{command[0], command[1], output, chromium, skia};
    execute(generate, gn);
    const auto fixture = output.parent_path() / "check.cpp";
    writeFile(fixture, R"cpp(
#include <string_view>
#include "workarounds.h"
#define GPU_OP(upper, lower) upper,
enum Workaround { GPU_DRIVER_BUG_WORKAROUNDS(GPU_OP) END };
#undef GPU_OP
#define GPU_OP(upper, lower) #lower,
constexpr std::string_view names[] = {GPU_DRIVER_BUG_WORKAROUNDS(GPU_OP)};
#undef GPU_OP
static_assert(ALPHA_WORKAROUND == 0 && SHARED == 1 && ZETA_99 == 2 && END == 3);
static_assert(names[0] == "alpha_workaround" && names[1] == "shared" &&
              names[2] == "zeta_99");
)cpp");
    execute({test.fil / "bin/fil++", "-std=c++23", "-Werror", "-fsyntax-only", fixture});

    const auto generated = readFile(output);
    fs::last_write_time(output, fs::last_write_time(output) - std::chrono::seconds(10));
    const auto timestamp = fs::last_write_time(output);
    execute(generate, gn);
    require(fs::last_write_time(output) == timestamp, "Unchanged workaround header was rewritten");
    writeFile(skia, "broken-token\n");
    const auto failure = test.capture(generate, gn, true);
    require(failure.status != 0 && failure.text.contains("Invalid GPU workaround") &&
            readFile(output) == generated && fs::last_write_time(output) == timestamp,
            "An invalid workaround did not preserve the previous header");
    std::cout << "GPU workaround merge, macro expansion, and output preservation passed\n";
}

void gpuControlLists(const TestRun &test, const fs::path &gn)
{
    const fs::path target = "gen/gpu/config/gpu_driver_bug_list_autogen.h";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 5 &&
            fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "gpu-control-lists",
            "The GPU control-list action must invoke the Fil-C generator directly");

    const auto source = test.out / "gpu inputs";
    const auto output = test.out / "gpu outputs";
    fs::create_directory(source);
    fs::create_directory(output);
    writeFile(source / "gpu_feature_type.h",
              "enum GpuFeatureType {\n  GPU_FEATURE_TYPE_SAMPLE,\n"
              "  NUMBER_OF_GPU_FEATURE_TYPES\n};\n");
    writeFile(output / "gpu_driver_bug_workaround_autogen.h",
              "#define GPU_DRIVER_BUG_WORKAROUNDS(GPU_OP) \\\n"
              "  GPU_OP(SAMPLE, \\\n         sample) \\\n// The End\n");
    const auto softwareInput = source / "software_rendering_list.json";
    writeFile(softwareInput, R"json(
{"entries":[{"id":10,"description":"Software", "features":["sample"]}]}
)json");
    const auto driver = source / "gpu_driver_bug_list.json";
    writeFile(driver, R"json(
{"entries":[
  {"id":20,"description":"Linux entry","os":{"type":"linux"},"vendor_id":"0x8086",
   "features":["sample"],"exceptions":[{"device_id":["0x1234"]}]},
  {"id":21,"description":"Windows entry","os":{"type":"win"}}
]}
)json");
    const Args generate{command[0], command[1], source, output, "linux"};
    execute(generate, gn);
    const auto data = output / "gpu_driver_bug_list_autogen.cc";
    const auto exceptions = readFile(output / "gpu_driver_bug_list_exceptions_autogen.h");
    const auto generated = readFile(data);
    const auto softwareData = output / "software_rendering_list_autogen.cc";
    const auto previousSoftware = readFile(softwareData);
    const auto software = readFile(output / "software_rendering_list_arrays_and_structs_autogen.h");
    require(generated.contains("Linux entry") && !generated.contains("Windows entry") &&
            exceptions.contains("0x8086") && software.contains("GPU_FEATURE_TYPE_SAMPLE"),
            "GPU control-list OS filtering, features, or exception vendor inheritance failed");
    const auto timestamp = fs::last_write_time(data) - std::chrono::seconds(10);
    fs::last_write_time(data, timestamp);
    const auto savedTimestamp = fs::last_write_time(data);
    execute(generate, gn);
    require(fs::last_write_time(data) == savedTimestamp,
            "Unchanged GPU control-list output was rewritten");
    writeFile(softwareInput, R"json({"entries":[{"id":11,"description":"Changed"}]})json");
    writeFile(driver, R"json({"entries":[{"id":1,"description":"Bad","vendor_id":"xyz"}]})json");
    require(test.capture(generate, gn, true).status != 0 && readFile(data) == generated &&
            readFile(softwareData) == previousSoftware,
            "Invalid GPU control-list input did not preserve the previous output");
    std::cout << "GPU control-list filtering, features, exceptions and output preservation passed\n";
}

void v8ToolRunner(const TestRun &test, const fs::path &gn)
{
    const fs::path target = "gen/v8/builtins-generated/bytecodes-builtins-list.h";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 3 &&
            fs::path(command[0]).filename() == "qt_filc_v8_tool_runner" &&
            fs::path(command[1]).filename() == "bytecode_builtins_list_generator",
            "The V8 action must invoke the Fil-C tool runner directly");

    const auto source = test.out / "child tool.cpp";
    const auto child = test.out / "child tool";
    const auto output = test.out / "captured output" / "stdout.log";
    writeFile(source, R"cpp(
#include <csignal>
#include <iostream>
#include <string_view>

int main(int argc, char **argv)
{
    if (argc != 3 || std::string_view(argv[1]) != "argument with spaces")
        return 91;
    const std::string_view mode(argv[2]);
    if (mode == "signal")
        std::raise(SIGTERM);
    std::cout << "stdout\n";
    if (mode == "large")
        for (int i = 0; i < 100000; ++i)
            std::cout.put('x');
    std::cerr << "stderr\n";
    return mode == "fail" ? 23 : 0;
}
)cpp");
    execute({test.fil / "bin/fil++", "-std=c++23", source, "-o", child});

    const auto& runner = command[0];
    const auto run = [&](std::string_view mode, bool redirect) {
        Args args{runner};
        if (redirect)
            args.insert(args.end(), {"--redirect-stdout", output});
        args.insert(args.end(), {child, "argument with spaces", std::string(mode)});
        return test.capture(args, gn, true);
    };
    const auto direct = run("ok", false);
    require(direct.status == 0 && direct.text == "stdout\nstderr\n",
            "V8 runner changed child arguments or inherited streams");
    const auto captured = run("large", true);
    require(captured.status == 0 && captured.text == "stderr\n" &&
            readFile(output) == "stdout\n" + std::string(100000, 'x'),
            "V8 runner did not capture all stdout while preserving stderr");
    const auto failure = run("fail", true);
    require(failure.status == 23 && failure.text.contains("Return code is 23") &&
            readFile(output) == "stdout\n",
            "V8 runner lost the child exit status or its captured diagnostics");
    const auto launched = test.capture({runner, "--redirect-stdout", output,
                                        test.out / "missing executable"}, gn, true);
    require(launched.status != 0 && readFile(output) == "stdout\n",
            "Failed V8 tool launch replaced the previous stdout capture");
    require(run("signal", false).status == 128 + SIGTERM,
            "V8 runner did not report signal termination");
    std::cout << "V8 tool arguments, stdout capture and failure propagation passed\n";
}

void dafsaTables(const TestRun &test, const fs::path &gn)
{
    const fs::path target = "gen/net/base/registry_controlled_domains/effective_tld_names-inc.cc";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 4 &&
            fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "dafsa", "The DAFSA action must invoke the Fil-C generator directly");

    const auto input = test.out / "word list.gperf";
    const auto output = test.out / "generated tables" / "words-inc.cc";
    const Args generate{command[0], command[1], input, output};
    writeFile(input, "ignored declarations\r\n%%\r\naa, 1\r\na, 2\r\n%%\r\n");
    execute(generate, gn);
    require(readFile(output).contains("0x81, 0xe1, 0x02, 0x81, 0x82, 0x61, 0x81,"),
            "DAFSA bytes differ from the upstream prefix-sharing example");
    writeFile(input, "%%\naa, 1\nbbb, 2\nbaa, 1\n%%\n");
    execute(generate, gn);
    require(readFile(output).contains(
                "0x02, 0x83, 0xe2, 0x02, 0x83, 0x61, 0x61, 0x81, 0x62, 0x62, 0x82,"),
            "DAFSA bytes differ from the upstream suffix-sharing example");
    writeFile(input, "%%\ncom, 0\n%%\n");
    execute({command[0], command[1], "--reverse", input, output}, gn);
    const auto reversed = readFile(output);
    require(reversed.contains("0x81, 0x6d, 0x6f, 0x63, 0x80,"),
            "DAFSA reverse mode changed the return code or key order");
    for (const char *invalid : {"%%\ncom, 0\n", "%%\ncom, 8\n%%\n",
                                "%%\ncom, 0\ncom, 1\n%%\n",
                                "%%\nnon-ascii-\xc3\xa9, 0\n%%\n"}) {
        writeFile(input, invalid);
        require(test.capture(generate, gn, true).status != 0 && readFile(output) == reversed,
                "Malformed DAFSA input replaced the previous table");
    }
    std::cout << "DAFSA reference bytes, reverse mode, and output preservation passed\n";
}

void spirvLanguageHeader(const TestRun &test, const fs::path &gn)
{
    const fs::path target = "gen/third_party/spirv-tools/src/DebugInfo.h";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 4 &&
            fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "spirv-language-header",
            "The SPIR-V language-header action must invoke the Fil-C generator directly");

    const auto grammar = test.out / "fixture grammar.json";
    const auto header = test.out / "generated headers" / "Fixture.h";
    const Args generate{command[0], command[1], grammar, header};
    writeFile(grammar, R"json({
  "copyright":["Fixture notice"], "version":0, "revision":0,
  "instructions":[{"opname":"Show","opcode":7},{"opname":"1st","opcode":9}],
  "operand_kinds":[{"kind":"Flags","enumerants":[{"enumerant":"Named","value":"0x04"}]}]
})json");
    execute(generate, gn);
    const auto text = readFile(header);
    require(text.contains("// Fixture notice") && text.contains("SPIRV_EXTINST_Fixture_H_") &&
            !text.contains("FixtureVersion") && text.contains("FixtureRevision = 0") &&
            text.contains("FixtureShow = 7") && text.contains("Fixture_1st = 9") &&
            text.contains("FixtureNamed = 0x04") &&
            text.contains("FixtureFlagsMax = 0x7ffffff"),
            "SPIR-V header lost grammar metadata, values, or identifier spelling");
    const auto fixture = header.parent_path() / "check.c";
    writeFile(fixture, R"c(
#ifndef __FILC__
#error Build this fixture with Fil-C.
#endif
#include "Fixture.h"
#include "Fixture.h"
static_assert(FixtureShow == 7 && Fixture_1st == 9 && FixtureNamed == 4);
)c");
    execute({test.fil / "bin/filcc", "-std=c23", "-Werror", "-fsyntax-only", fixture});
    execute({test.fil / "bin/fil++", "-x", "c++", "-std=c++23", "-Werror", "-fsyntax-only", fixture});
    const auto timestamp = fs::last_write_time(header) - std::chrono::seconds(10);
    fs::last_write_time(header, timestamp);
    const auto savedTimestamp = fs::last_write_time(header);
    execute(generate, gn);
    require(fs::last_write_time(header) == savedTimestamp, "Unchanged SPIR-V header was rewritten");
    writeFile(grammar, R"json({
  "copyright":[], "version":1, "revision":0, "instructions":[],
  "operand_kinds":[{"kind":"Flags","enumerants":[{"enumerant":"Named","value":"0x04;"}]}]
})json");
    require(test.capture(generate, gn, true).status != 0 && readFile(header) == text,
            "Invalid SPIR-V grammar replaced the previous header");
    std::cout << "SPIR-V language header metadata, enums, and output preservation passed\n";
}

void glslangHeaders(const TestRun &test, const fs::path &gn)
{
    const auto getCommand = [&](std::string_view header) {
        return splitCommand(test.output({"ninja", "-t", "commands", "-s",
            std::string("gen/third_party/glslang/src/include/glslang/") + std::string(header)}, gn));
    };
    const auto version = getCommand("build_info.h");
    const auto intrinsics = getCommand("glsl_intrinsic_header.h");
    require(version.size() == 5 && intrinsics.size() == 4 &&
            fs::path(version[0]).filename() == "qt_filc_header_generators" &&
            fs::path(intrinsics[0]).filename() == "qt_filc_header_generators" &&
            version[1] == "glslang-build-info" && intrinsics[1] == "glslang-intrinsics",
            "The glslang header actions must invoke the Fil-C generator directly");

    const auto changes = test.out / "change log.md";
    const auto versionTemplate = test.out / "version template.h";
    const auto versionHeader = test.out / "version.h";
    const Args buildInfo{version[0], version[1], changes, versionTemplate, versionHeader};
    writeFile(changes, "# History\r\n## 2.3.4-dev 2026-01-04\r\n## 1.2.3 2024-01-01\r\n");
    writeFile(versionTemplate, "@major@.@minor@.@patch@@-flavor@ @flavor@ @date@\r\n");
    execute(buildInfo, gn);
    const auto expected = readFile(versionHeader);
    require(expected == "2.3.4-dev dev 2026-01-04\n", "glslang rendered the wrong version fields");
    writeFile(changes, "# No release\n");
    require(test.capture(buildInfo, gn, true).status != 0 && readFile(versionHeader) == expected,
            "An invalid glslang changelog replaced the previous header");

    const auto first = test.out / "First.glsl";
    const auto second = test.out / "Second.glsl";
    const auto header = test.out / "generated headers" / "intrinsics.h";
    writeFile(first, "first )\" payload\r\n");
    writeFile(second, "second payload");
    const Args embed{intrinsics[0], intrinsics[1], header, second, first};
    execute(embed, gn);
    const auto fixture = header.parent_path() / "check.cpp";
    const auto binary = test.out / "check-intrinsics";
    writeFile(fixture, R"cpp(
#include <cstring>
#include <string>
#include "intrinsics.h"
int main()
{
    const char* shaders[] = {"First Second", "Unknown", "First"};
    return getIntrinsic(shaders, 3) ==
        "\nsecond payload\n\nfirst )\" payload\n\n\nfirst )\" payload\n\n" ? 0 : 1;
}
)cpp");
    execute({test.fil / "bin/fil++", "-std=c++23", "-Wall", "-Wextra", "-Werror",
             fixture, "-o", binary});
    execute({binary});
    const auto before = readFile(header);
    require(test.capture({intrinsics[0], intrinsics[1], header, first, first}, gn, true)
                .status != 0 && readFile(header) == before,
            "Duplicate glslang inputs replaced the previous intrinsic header");
    std::cout << "glslang version fields, intrinsic payloads, and output preservation passed\n";
}

void spirvMetadata(const TestRun &test, const fs::path &gn)
{
    const auto generator = [&](std::string_view name, std::string_view subcommand) {
        const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s",
            fs::path("gen/third_party/spirv-tools/src") / name}, gn));
        require(command.size() == 4 &&
                fs::path(command[0]).filename() == "qt_filc_header_generators" &&
                command[1] == subcommand,
                "SPIRV-Tools must generate " + std::string(name) + " directly with Fil-C");
        return command[0];
    };
    const auto versionTool = generator("build-version.inc", "spirv-build-version");
    const auto registryTool = generator("generators.inc", "spirv-generator-registry");

    const auto source = test.out / "source tree";
    fs::create_directory(source);
    const auto changes = source / "CHANGES";
    const auto version = test.out / "build-version.inc";
    const auto registry = test.out / "registry.xml";
    const auto table = test.out / "generators.inc";
    writeFile(changes, "v0.0 missing-date\r\nv2025.2-dev 2025-01-04\t\r\nv2024.4 2024-06-02\r\n");
    const Args revision{"env", "-u", "FORCED_BUILD_VERSION_DESCRIPTION",
                        "GIT_CEILING_DIRECTORIES=" + test.out.string(), "SOURCE_DATE_EPOCH=0",
                        versionTool, "spirv-build-version", changes, version};
    const std::string prefix = "\"v2025.2-dev\", \"SPIRV-Tools v2025.2-dev ";
    execute(revision, gn);
    require(readFile(version) == prefix + "unknown hash, 1970-01-01T00:00:00+00:00\"\n",
            "The SPIRV-Tools version fallback must use SOURCE_DATE_EPOCH");
    execute({"git", "init", "-q"}, source);
    execute({"git", "-c", "user.name=Qt Fil-C", "-c", "user.email=qt-filc@example.invalid",
             "-c", "commit.gpgsign=false", "commit", "--allow-empty", "-qm", "Fixture"}, source);
    const auto head = test.output({"git", "rev-parse", "HEAD"}, source);
    execute(revision, gn);
    require(readFile(version) == prefix + head + "\"\n",
            "The untagged SPIRV-Tools version must use Git HEAD");
    execute({"git", "-c", "tag.gpgSign=false", "tag", "v2025.1"}, source);
    const auto tag = test.output({"git", "describe", "--tags", "--match=v*", "--long"}, source);
    execute(revision, gn);
    require(readFile(version) == prefix + tag + "\"\n",
            "The tagged SPIRV-Tools version must use Git describe");

    const Args forced{"env", "FORCED_BUILD_VERSION_DESCRIPTION=release \"candidate\" \\ 1",
                      versionTool, "spirv-build-version", changes, version};
    execute(forced, gn);
    writeFile(registry, R"xml(<registry>
  <ids type="instruction"><id value="99"/></ids>
  <ids type="vendor"><id value="7" vendor="Khronos"/>
    <id value="2" vendor="A &amp; &#233;" tool="C &quot;Tool&quot;\path"/>
    <id value="3" vendor="B" tool=""/>
  </ids>
</registry>)xml");
    const Args generate{registryTool, "spirv-generator-registry", registry, table};
    execute(generate, gn);
    const auto fixture = test.out / "check.c";
    const auto binary = test.out / "check";
    writeFile(fixture, R"c(
#include <string.h>
static const char *version[] = {
#include "build-version.inc"
};
static const struct { unsigned value; const char *vendor, *tool, *combined; } rows[] = {
#include "generators.inc"
};
int main(void)
{
    return !(strcmp(version[0], "v2025.2-dev") == 0 &&
             strcmp(version[1], "SPIRV-Tools v2025.2-dev release \"candidate\" \\ 1") == 0 &&
             sizeof(rows) / sizeof(*rows) == 3 &&
             rows[0].value == 7 && strcmp(rows[0].vendor, "Khronos") == 0 &&
             strcmp(rows[0].tool, "") == 0 && strcmp(rows[0].combined, "Khronos") == 0 &&
             rows[1].value == 2 && strcmp(rows[1].vendor, "A & é") == 0 &&
             strcmp(rows[1].tool, "C \"Tool\"\\path") == 0 &&
             strcmp(rows[1].combined, "A & é C \"Tool\"\\path") == 0 &&
             rows[2].value == 3 && strcmp(rows[2].combined, "B ") == 0);
}
)c");
    execute({test.cc, "-std=c23", "-Wall", "-Wextra", "-Werror", fixture, "-o", binary});
    execute({binary});
    execute({test.fil / "bin/fil++", "-x", "c++", "-std=c++23", "-Wall", "-Wextra", "-Werror",
             fixture, "-o", binary});
    execute({binary});

    const auto before = readFile(table);
    fs::last_write_time(table, fs::last_write_time(table) - std::chrono::seconds(10));
    const auto savedTime = fs::last_write_time(table);
    execute(generate, gn);
    require(fs::last_write_time(table) == savedTime, "The unchanged SPIR-V registry was rewritten");
    writeFile(registry, "<ids type=\"vendor\"><id value=\"1\" vendor=\"A\"/>");
    require(test.capture(generate, gn, true).status != 0 && readFile(table) == before,
            "Invalid SPIR-V registry XML replaced the previous table");
    writeFile(registry, "<ids type=\"vendor\"><id value=\"1\"/></ids>");
    constexpr std::string_view missingVendor = "Missing SPIR-V registry attribute vendor";
    const auto missing = test.capture(generate, gn, true);
    require(missing.status != 0 && missing.text.contains(missingVendor) && readFile(table) == before,
            "A missing vendor attribute must report the error and preserve the previous table");
    const auto versionBefore = readFile(version);
    writeFile(changes, "No release\n");
    require(test.capture(forced, gn, true).status != 0 && readFile(version) == versionBefore,
            "An invalid SPIRV-Tools changelog replaced the previous version");
    std::cout << "SPIRV-Tools version, XML registry, and output preservation passed\n";
}

void spirvCoreTables(const TestRun &test, const fs::path &gn, const fs::path &chromium)
{
    const auto target = "gen/third_party/spirv-tools/src/core_tables_header.inc";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() >= 2 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "spirv-core-tables",
            "SPIRV-Tools must generate the core tables directly with Fil-C");

    const auto core = test.out / "core grammar.json";
    const auto shader = test.out / "extinst.nonsemantic.shader.debuginfo.100.grammar.json";
    const auto opencl = test.out / "extinst.opencl.debuginfo.100.grammar.json";
    const auto body = test.out / "core_tables_body.inc";
    const auto header = test.out / "core_tables_header.inc";
    writeFile(core, R"json({
      "instruction_printing_class":[{"tag":"Reserved"},{"tag":"Arithmetic"}],
      "instructions":[
        {"opname":"OpIAdd","opcode":128,"class":"Arithmetic","aliases":["OpAddAlias"],
         "operands":[{"kind":"IdResultType"},{"kind":"IdResult"},{"kind":"IdRef"}],
         "capabilities":["Shader"],"extensions":["SPV_TEST_example"],"version":"1.2"},
        {"opname":"OpNop","opcode":0,"class":"Reserved"}],
      "operand_kinds":[{"category":"BitEnum","kind":"ImageOperands","enumerants":[
        {"enumerant":"Bias","value":"0x1","aliases":["HasBias"],"parameters":[{"kind":"IdRef"}]},
        {"enumerant":"None","value":0}]}]
    })json");
    const std::string_view debugGrammar = R"json({
      "instructions":[{"opname":"DebugFirst","opcode":2,"operands":[{"kind":"DebugInfoFlags"}]}],
      "operand_kinds":[{"category":"BitEnum","kind":"DebugInfoFlags",
                       "enumerants":[{"enumerant":"Flag","value":"0x4"}]}]
    })json";
    writeFile(shader, debugGrammar);
    writeFile(opencl, debugGrammar);
    const Args generate{command[0], command[1], "--spirv-core-grammar", core,
                        "--extinst=CLDEBUG100_," + opencl.string(), "--extinst=SHDEBUG100_," + shader.string(),
                        "--core-tables-body-output", body, "--core-tables-header-output", header};
    execute(generate, gn);

    const auto fixture = test.out / "check-core-tables.cpp";
    const auto binary = test.out / "check-core-tables";
    const auto tools = chromium / "third_party/spirv-tools/src";
    writeFile(fixture, R"cpp(
#include "source/table2.cpp"
int main()
{
    using namespace spvtools;
    const InstructionDesc* add;
    const InstructionDesc* byValue;
    if (LookupOpcode("AddAlias", &add) != SPV_SUCCESS ||
        LookupOpcode(spv::Op::OpIAdd, &byValue) != SPV_SUCCESS || add != byValue ||
        !add->hasResult || !add->hasType || add->operands().size() != 3 ||
        add->minVersion != SPV_SPIRV_VERSION_WORD(1, 2) ||
        add->capabilities()[0] != spv::Capability::Shader ||
        add->extensions()[0] != Extension::kSPV_TEST_example ||
        add->printingClass != PrintingClass::kArithmetic) return 1;
    const OperandDesc* operand;
    const OperandDesc* operandByValue;
    if (LookupOperand(SPV_OPERAND_TYPE_OPTIONAL_IMAGE, "HasBias", sizeof("HasBias") - 1, &operand) != SPV_SUCCESS ||
        LookupOperand(SPV_OPERAND_TYPE_IMAGE, 1u, &operandByValue) != SPV_SUCCESS ||
        operand != operandByValue || operand->operands().size() != 1 ||
        operand->operands()[0] != SPV_OPERAND_TYPE_ID) return 2;
    const ExtInstDesc* shader;
    const ExtInstDesc* opencl;
    if (LookupExtInst(SPV_EXT_INST_TYPE_NONSEMANTIC_SHADER_DEBUGINFO_100, "DebugFirst", &shader) != SPV_SUCCESS ||
        LookupExtInst(SPV_EXT_INST_TYPE_OPENCL_DEBUGINFO_100, 2u, &opencl) != SPV_SUCCESS ||
        shader->operands()[0] != SPV_OPERAND_TYPE_SHDEBUG100_DEBUG_INFO_FLAGS ||
        opencl->operands()[0] != SPV_OPERAND_TYPE_CLDEBUG100_DEBUG_INFO_FLAGS) return 3;
}
)cpp");
    execute({test.fil / "bin/fil++", "-std=c++23", "-ffunction-sections", "-fdata-sections",
             "-Wl,--gc-sections", "-I", test.out, "-I", tools, "-I", tools / "include",
             "-I", chromium / "third_party/spirv-headers/src/include", fixture, "-o", binary});
    execute({binary});

    const auto bodyText = readFile(body);
    const auto headerText = readFile(header);
    fs::last_write_time(body, fs::last_write_time(body) - std::chrono::seconds(10));
    const auto bodyTime = fs::last_write_time(body);
    execute(generate, gn);
    require(fs::last_write_time(body) == bodyTime, "Unchanged SPIR-V core tables were rewritten");
    writeFile(shader, "{\"instructions\":[{\"opname\":\"Invalid\"}]}");
    require(test.capture(generate, gn, true).status != 0 && readFile(body) == bodyText &&
            readFile(header) == headerText, "Invalid extended grammar replaced the SPIR-V core tables");
    std::cout << "SPIRV-Tools opcode, alias, operand, and extended instruction lookups passed\n";
}

void lookupTables(const TestRun &test, const fs::path &gn)
{
    const auto generator = [&](std::string_view target, std::string_view subcommand) {
        const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s",
                                                       std::string(target)}, gn));
        require(command.size() == 4 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
                command[1] == subcommand, "The " + std::string(subcommand) + " action must invoke Fil-C directly");
        return command[0];
    };
    const auto htmlTool = generator("gen/third_party/blink/renderer/core/html_entity_table.cc", "html-entity-table");
    const auto usbTool = generator("gen/services/device/public/cpp/usb/usb_ids_gen.cc", "usb-id-table");

    const auto csv = test.out / "entity names.csv";
    const auto html = test.out / "generated tables/html_entity_table.cc";
    const Args entities{htmlTool, "html-entity-table", csv, html};
    writeFile(csv, "\"mp;\",\"U+00040\"\r\na;,U+00026\r\n\"Zz;\",\"U+1D504 U+0338\"\r\n"
                   "\"amp;\",\"U+00027\"\r\na,U+00025");
    execute(entities, gn);
    const auto entityText = readFile(html);
    require(entityText.contains("  {0x1d504, 0x338, 0, 3},\n"
                                "  {0x25, 0x0, 3, 1},\n"
                                "  {0x26, 0x0, 3, 2},\n"
                                "  {0x27, 0x0, 5, 4},\n"
                                "  {0x40, 0x0, 6, 3},\n"),
            "HTML entity order, code points, or shared string offsets are wrong");
    fs::last_write_time(html, fs::last_write_time(html) - std::chrono::seconds(10));
    const auto savedTime = fs::last_write_time(html);
    execute(entities, gn);
    require(fs::last_write_time(html) == savedTime, "An unchanged HTML entity table was rewritten");
    for (const auto *invalid : {"a,U+D800\n", "a,U+0040 U+1D504\n", "a,U+0040\na,U+0041\n", "a,U+0040,extra\n"}) {
        writeFile(csv, invalid);
        require(test.capture(entities, gn, true).status != 0 && readFile(html) == entityText,
                "Invalid HTML entity input replaced the existing table");
    }

    const auto ids = test.out / "usb source.ids";
    const auto usb = test.out / "generated tables/usb_ids_gen.cc";
    const Args devices{usbTool, "usb-id-table", ids, usb};
    writeFile(ids, "# Comment\r\nBEEF  First vendor\r\n\t2000  Quoted \"drive\" \\ path\r\n"
                   "\t0010  Earlier ID\r\n\t\t0011  Ignored interface\r\n"
                   "005a  Final vendor\r\n\t0100  Final product\r\nC 00  Class record\r\n\tABCD  Ignored class");
    execute(devices, gn);
    const auto usbText = readFile(usb);
    require(usbText.contains("  {0x0010, \"Earlier ID\"},\n"
                             "  {0x2000, \"Quoted \\\"drive\\\" \\\\ path\"},\n") &&
            usbText.contains("  {\"Final vendor\", vendor_005a_products, 0x005a},\n"
                             "  {\"First vendor\", vendor_beef_products, 0xbeef},\n") &&
            usbText.contains("  {0x0100, \"Final product\"},\n") && !usbText.contains("Ignored"),
            "USB product order, escaping, class filtering, or final vendor output is wrong");
    writeFile(ids, "\t0010  Product without vendor\nBEEF  Vendor\n");
    require(test.capture(devices, gn, true).status != 0 && readFile(usb) == usbText,
            "A USB product without a vendor replaced the existing table");
    std::cout << "Blink entity and USB identifier table fixtures passed\n";
}

void breadcrumbActions(const TestRun &test, const fs::path &gn)
{
    const auto generator = [&](std::string_view name) {
        const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s",
            fs::path("gen/components/breadcrumbs/core") / name}, gn));
        require(command.size() == 4 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
                command[1] == "breadcrumb-actions", "The breadcrumbs action must invoke Fil-C directly");
        return command[0];
    };
    const auto tool = generator("application_breadcrumbs_not_user_action.inc");
    require(tool == generator("application_breadcrumbs_not_user_action_test.inc"),
            "Production and test breadcrumbs actions must use the same generator");

    const auto input = test.out / "action names.xml";
    const auto output = test.out / "generated files/actions.inc";
    fs::create_directories(output.parent_path());
    const Args generate{tool, "breadcrumb-actions", input, output};
    writeFile(input, R"xml(<?xml version="1.0" encoding="UTF-8"?>
<actions xmlns:test="urn:breadcrumbs-test">
  <action name="Zulu" not_user_triggered="true"><description><obsolete/></description></action>
  <action name="A &quot;quoted&quot; \ &amp; &#233;&#x9;end" not_user_triggered="true"/>
  <action name="Gone" not_user_triggered="true"><obsolete/></action>
  <action name="User" not_user_triggered="false"/>
  <action not_user_triggered="true"><obsolete/></action>
  <action name="Middle" not_user_triggered="true"><test:obsolete/></action>
  <action-suffix><action name="Nested" not_user_triggered="true"/></action-suffix>
</actions>)xml");
    execute(generate, gn);
    const auto generated = readFile(output);
    const auto probe = output.parent_path() / "check.cpp";
    const auto binary = test.out / "check-breadcrumbs";
    writeFile(probe, R"cpp(
#include <algorithm>
#include <iterator>
#include <string>
#include "actions.inc"

int main()
{
    const std::string expected = "A \"quoted\" \\ & é\tend";
    const auto first = std::begin(kNotUserTriggeredActions);
    const auto last = std::end(kNotUserTriggeredActions);
    return !(std::size(kNotUserTriggeredActions) == 3 && first[0] == expected &&
             std::binary_search(first, last, std::string("Middle")) &&
             std::binary_search(first, last, std::string("Zulu")) &&
             !std::binary_search(first, last, std::string("Gone")));
}
)cpp");
    const Args compile{test.fil / "bin/fil++", "-std=c++23", "-Wall", "-Wextra", "-Werror",
                       probe, "-o", binary};
    execute(compile);
    execute({binary});
    fs::last_write_time(output, fs::last_write_time(output) - std::chrono::seconds(10));
    const auto timestamp = fs::last_write_time(output);
    execute(generate, gn);
    require(fs::last_write_time(output) == timestamp, "An unchanged breadcrumbs table was rewritten");
    for (const auto *invalid : {"<actions><action name=\"Partial\" not_user_triggered=\"true\"/>",
                                "<actions><action not_user_triggered=\"true\"/></actions>"}) {
        writeFile(input, invalid);
        require(test.capture(generate, gn, true).status != 0 && readFile(output) == generated,
                "Invalid breadcrumbs XML replaced the existing table");
    }
    writeFile(input, "<actions><action name=\"UserOnly\"/></actions>\n");
    execute(generate, gn);
    writeFile(probe, R"cpp(
#include <algorithm>
#include <iterator>
#include <string>
#include "actions.inc"
int main()
{
    return std::size(kNotUserTriggeredActions) != 0 ||
           std::binary_search(std::begin(kNotUserTriggeredActions),
                              std::end(kNotUserTriggeredActions), std::string("UserOnly"));
}
)cpp");
    execute(compile);
    execute({binary});
    std::cout << "Breadcrumb filtering, sorting, XML decoding, and empty lookup passed\n";
}

void geolanguageData(const TestRun &test, const fs::path &gn)
{
    const auto target = "gen/components/language/content/browser/ulp_language_code_locator/"
                        "ulp_language_code_locator_helper.h";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 6 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "geolanguage-data", "The geolanguage action must invoke Fil-C directly");

    const auto first = test.out / "model rank 0.bin";
    const auto second = test.out / "model rank 1.bin";
    const auto third = test.out / "model rank 2.bin";
    const auto header = test.out / "generated files" / "models.h";
    const Args generate{command[0], command[1], header, first, second, third};
    writeFile(first, " \tpt-BR,zh-Hant \t\r\n" + std::string("\x00\x01\x80\xff\x0d", 5));
    writeFile(second, "en,fr\n" + std::string("\xb6\x0e", 2));
    writeFile(third, "ja\n");
    execute(generate, gn);
    const auto before = readFile(header);

    const auto probe = header.parent_path() / "check.cpp";
    const auto binary = test.out / "check-geolanguage";
    writeFile(probe, R"cpp(
#include "models.h"

int main()
{
    static_assert(kNumBits0 == 64 && kNumBits1 == 32 && kNumBits2 == 0);
    return !(GetLanguagesRank0() == std::vector<std::string>{"pt-BR", "zh-Hant"} &&
             GetLanguagesRank1() == std::vector<std::string>{"en", "fr"} &&
             GetLanguagesRank2() == std::vector<std::string>{"ja"} &&
             GetTreeSerializedRank0().to_ullong() == 0x0000000dff800100ULL &&
             GetTreeSerializedRank1().to_ulong() == 0x00000eb6UL &&
             GetTreeSerializedRank2().none());
}
)cpp");
    execute({test.fil / "bin/fil++", "-std=c++23", "-Wall", "-Wextra", "-Werror", probe, "-o", binary});
    execute({binary});
    fs::last_write_time(header, fs::last_write_time(header) - std::chrono::seconds(10));
    const auto timestamp = fs::last_write_time(header);
    execute(generate, gn);
    require(fs::last_write_time(header) == timestamp, "An unchanged geolanguage header was rewritten");
    for (const auto *invalid : {"no line delimiter", "\xff\n"}) {
        writeFile(third, invalid);
        require(test.capture(generate, gn, true).status != 0 && readFile(header) == before,
                "An invalid geolanguage model replaced the previous header");
    }
    fs::remove(third);
    require(test.capture(generate, gn, true).status != 0 && readFile(header) == before,
            "A missing geolanguage rank replaced the previous header");
    std::cout << "Geolanguage rank order, byte packing, and output preservation passed\n";
}

void autofillPatterns(const TestRun &test, const fs::path &gn)
{
    const auto target = "gen/components/autofill/core/browser/form_parsing/regex_patterns_inl.h";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 4 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "autofill-patterns", "The Autofill pattern action must invoke Fil-C directly");
    const auto input = test.out / "patterns one.json";
    const auto second = test.out / "patterns two.json";
    const auto header = test.out / "generated patterns" / "patterns.h";
    const Args generate{command[0], command[1], header, input, second};
    const std::string_view fixture = R"json({"FIELD": {
      "fr": {"": [{"positive_pattern":"default", "positive_score":2,"negative_pattern":null,
                    "match_field_attributes":["LABEL"],"form_control_types":["INPUT_TEXT"]}],
             "AutofillGreekRegexes": [{"positive_pattern":"é😀\\s+", "positive_score":4,"negative_pattern":"x",
                    "match_field_attributes":["LABEL"],"form_control_types":["INPUT_TEXT"]}]},
      "en": [{"positive_pattern":"english", "positive_score":2,"negative_pattern":null,
               "match_field_attributes":["NAME"],"form_control_types":["INPUT_TEXT"]},
             {"positive_pattern":"label", "positive_score":1,"negative_pattern":null,
               "match_field_attributes":["LABEL"],"form_control_types":["INPUT_TEXT"]}],
      "de": []
    }})json";
    writeFile(input, fixture);
    writeFile(second, fixture);
    execute(generate, gn);
    const auto before = readFile(header);
    require(before.contains(".positive_pattern = u\"é😀\\\\s+\"") &&
            before.contains("OptionalRegexFeatureWithState{RegexFeature::kAutofillGreekRegexes, true}") &&
            before.contains("OptionalRegexFeatureWithState{RegexFeature::kAutofillGreekRegexes, false}") &&
            before.contains("MakeMatchPatternRef(false, 0), MakeMatchPatternRef(false, 1), "
                            "MakeMatchPatternRef(false, 2), MakeMatchPatternRef(false, 3)") &&
            before.contains("MakeMatchPatternRef(false, 0), MakeMatchPatternRef(true, 1), MakeMatchPatternRef(false, 2)") &&
            before.contains("{{\"FIELD\", \"\"}, {kPatternRefs0, kPatternRefs0}}"),
            "Autofill ranking, English supplementation, Unicode text, feature gating, or source deduplication failed");
    fs::last_write_time(header, fs::last_write_time(header) - std::chrono::seconds(10));
    const auto timestamp = fs::last_write_time(header);
    execute(generate, gn);
    require(fs::last_write_time(header) == timestamp, "An unchanged Autofill header was rewritten");
    for (const auto *invalid : {"{", "{\"FIELD\":{\"\":[]}}", "{\"FIELD\":{\"en\":[{}]}}"}) {
        writeFile(second, invalid);
        require(test.capture(generate, gn, true).status != 0 && readFile(header) == before,
                "Invalid Autofill patterns replaced the existing header");
    }
    std::cout << "Autofill ranking, language fallback, feature annotations, and output preservation passed\n";
}

void permissionStrings(const TestRun &test, const fs::path &gn)
{
    const auto target = "gen/third_party/blink/public/strings/permission_element_generated_strings.grd";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 6 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "permission-strings", "The permission strings action must invoke Fil-C directly");
    const auto source = test.out / "source files";
    fs::create_directories(source / "translations");
    const auto base = source / "permission_element_strings.grd";
    const auto en = source / "translations/permission_element_strings_en-GB.xtb";
    const auto pt = source / "translations/permission_element_strings_pt-PT.xtb";
    const auto grd = test.out / "generated files/aggregate.grd";
    const auto mappings = grd.parent_path() / "ids.cc";
    const auto dependencies = grd.parent_path() / "aggregate.d";
    const Args generate{command[0], command[1], base, grd, mappings, dependencies};
    writeFile(base, R"xml(<grit><translations>
      <file path="translations/permission_element_strings_pt-PT.xtb" lang="pt-PT"/>
      <file path="translations/permission_element_strings_en-GB.xtb" lang="en-GB"/>
    </translations><release><messages>
      <message name="IDS_TEST_FIRST"> abc </message>
      <message name="IDS_TEST_SECOND">hello</message>
    </messages></release></grit>)xml");
    writeFile(en, R"xml(<translationbundle lang="en-GB">
      <translation id="1153291594369224624">abc</translation>
    </translationbundle>)xml");
    writeFile(pt, R"xml(<translationbundle lang="pt-PT">
      <translation id="6719722671305337462">segundo</translation>
      <translation id="1153291594369224624">&#xA0;élan &amp; &lt;abc&gt;&#xA0;</translation>
    </translationbundle>)xml");
    execute(generate, gn);
    const auto translated = readFile(grd);
    const auto map = readFile(mappings);
    const auto depfile = readFile(dependencies);
    require(translated.contains("<message name=\"IDS_TEST_FIRST_en_GB\" translateable=\"false\">abc</message>") &&
            translated.contains("<message name=\"IDS_TEST_FIRST_pt_PT\" translateable=\"false\">élan &amp; &lt;abc&gt;</message>") &&
            map.contains("\"enpt\";") && map.contains("{{{0, 2}, IDS_TEST_FIRST}, IDS_TEST_FIRST_en_GB}") &&
            map.find("IDS_TEST_FIRST_pt_PT") < map.find("IDS_TEST_SECOND_pt_PT") &&
            depfile.contains("source\\ files/translations/permission_element_strings_pt-PT.xtb") &&
            depfile.contains("source\\ files/translations/permission_element_strings_en-GB.xtb"),
            "Permission resource fingerprints, locale aliases, map order, or dependencies are wrong");
    fs::last_write_time(grd, fs::last_write_time(grd) - std::chrono::seconds(10));
    const auto timestamp = fs::last_write_time(grd);
    execute(generate, gn);
    require(fs::last_write_time(grd) == timestamp, "Unchanged permission strings were rewritten");
    writeFile(pt, "<translationbundle><translation id=\"42\">unknown</translation></translationbundle>");
    require(test.capture(generate, gn, true).status != 0 && readFile(grd) == translated &&
            readFile(mappings) == map && readFile(dependencies) == depfile,
            "An unknown permission message ID replaced the existing outputs");
    std::cout << "Permission-string fingerprints, locale aliases, XML escaping, and dependency tracking passed\n";
}

void ctLogTable(const TestRun &test, const fs::path &gn)
{
    const auto target = "gen/components/certificate_transparency/data/log_list-inc.cc";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 4 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "ct-log-table", "The CT log table action must invoke Fil-C directly");
    const auto input = test.out / "log list.json";
    const auto header = test.out / "generated tables/logs.inc";
    const Args generate{command[0], command[1], input, header};
    const auto fixture = R"json({"log_list_timestamp":"2025-01-01T00:00:00Z","operators":[{
      "name":"Fixture \"operator\"", "logs":[
        {"state":{"pending":{}}}, {"state":{"rejected":{}}},
        {"key":"AAH/","description":"Qualified","state":{"usable":{}},
         "previous_operators":[{"name":"Later","end_time":"1970-01-01T00:02:00Z"},
                               {"name":"Earlier","end_time":"1970-01-01T00:01:00Z"}]},
        {"key":"AQ==","description":"High","log_id":"@high@","state":{"retired":{"timestamp":"1970-01-02T00:00:00Z"}}}
      ], "tiled_logs":[
        {"key":"AAI=","description":"Static","state":{"qualified":{}}},
        {"key":"Ag==","description":"Low","log_id":"@low@","state":{"retired":{"timestamp":"1970-01-03T00:00:00Z"}}}
      ]}]})json";
    const auto data = replace(replace(fixture, "@high@", std::string(42, '/') + "8="),
                              "@low@", std::string(43, 'A') + "=");
    writeFile(input, data);
    execute(generate, gn);
    const auto before = readFile(header);

    const auto probe = header.parent_path() / "check.cpp";
    const auto binary = test.out / "check-ct-table";
    writeFile(probe, R"cpp(
#include <array>
#include <cstdint>
#include <string_view>
namespace base {
struct Time {
    int64_t seconds;
    static constexpr Time FromTimeT(int64_t value) { return {value}; }
};
}
enum class LogType { kRFC6962, kStaticCTAPI };
struct PreviousOperatorEntry { const char* name; base::Time end_time; };
struct CTLogInfo {
    const char* key;
    std::size_t length;
    const char* name;
    LogType type;
    const char* owner;
    const PreviousOperatorEntry* previous;
    std::size_t previous_count;
};
#include "logs.inc"
int main()
{
    using std::string_view;
    return !(kLogListTimestamp.seconds == 1735689600 && std::size(kCTLogList) == 2 &&
             std::size(kDisqualifiedCTLogList) == 2 &&
             string_view(kCTLogList[0].key, kCTLogList[0].length) == string_view("\x00\x01\xff", 3) &&
             kCTLogList[0].type == LogType::kRFC6962 && kCTLogList[1].type == LogType::kStaticCTAPI &&
             string_view(kCTLogList[0].owner) == "Fixture \"operator\"" &&
             kCTLogList[0].previous_count == 2 && kCTLogList[0].previous[0].end_time.seconds == 60 &&
             string_view(kCTLogList[0].previous[0].name) == "Earlier" &&
             kCTLogList[0].previous[1].end_time.seconds == 120 &&
             string_view(kDisqualifiedCTLogList[0].log_info.name) == "Low" &&
             kDisqualifiedCTLogList[0].disqualification_date.seconds == 172800 &&
             static_cast<unsigned char>(kDisqualifiedCTLogList[1].log_id[31]) == 255 &&
             kDisqualifiedCTLogList[1].disqualification_date.seconds == 86400);
}
)cpp");
    execute({test.fil / "bin/fil++", "-std=c++23", "-Wall", "-Wextra", "-Werror", probe, "-o", binary});
    execute({binary});
    fs::last_write_time(header, fs::last_write_time(header) - std::chrono::seconds(10));
    const auto timestamp = fs::last_write_time(header);
    execute(generate, gn);
    require(fs::last_write_time(header) == timestamp, "An unchanged CT log table was rewritten");
    for (const auto &invalid : {replace(data, "AAH/", "A?H/"),
                                replace(data, "2025-01-01", "2025-02-29"),
                                replace(data, "\"usable\":{}", "\"usable\":{},\"retired\":{}")}) {
        writeFile(input, invalid);
        require(test.capture(generate, gn, true).status != 0 && readFile(header) == before,
                "Invalid CT log input replaced the previous table");
    }
    std::cout << "CT log states, binary keys, retirement order, and operator history passed\n";
}

void hyphenationZip(const TestRun &test, const fs::path &gn)
{
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", "hyphens-data.zip"}, gn));
    require(command.size() > 4 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "hyphenation-zip", "The hyphenation ZIP action must invoke Fil-C directly");
    const auto source = test.out / "dictionary files";
    fs::create_directories(source / "nested");
    const auto small = source / "a sample.hyb";
    const auto large = source / "nested/z.hyb";
    const auto link = source / "link.hyb";
    const auto archive = test.out / "build output/dictionaries.zip";
    const auto binary = std::string("\x00hyb\xff", 5);
    writeFile(small, binary);
    writeFile(large, "Dictionary contents\n");
    fs::permissions(large, fs::perms::owner_exec, fs::perm_options::add);
    fs::create_symlink("nested//z.hyb", link);
    const Args generate{command[0], command[1], archive, source, large, link, small};
    execute(generate, gn);
    const auto before = readFile(archive);
    require(test.output({"unzip", "-Z1", archive}) == "a sample.hyb\nlink.hyb\nnested/z.hyb",
            "ZIP entries must use sorted paths relative to the dictionary directory");
    const auto extracted = test.capture({"unzip", "-p", archive, "a sample.hyb"});
    require(extracted.status == 0 && extracted.text == binary,
            "ZIP extraction must preserve NUL and high bytes");
    require(test.output({"unzip", "-p", archive, "nested/z.hyb"}) == "Dictionary contents",
            "ZIP extraction must preserve the nested entry");
    require(test.output({"unzip", "-p", archive, "link.hyb"}) == "nested//z.hyb",
            "A ZIP symlink must retain its literal target");
    const auto central = test.output({"zipinfo", "-T", "-l", archive});
    require(central.contains("rw-r--r--") && central.contains("rwxr--r--") && central.contains("lrw-r--r--") &&
            central.contains("stor 20010101.000000"), "ZIP metadata must preserve executable bits and fixed dates");

    fs::last_write_time(small, fs::last_write_time(small) - std::chrono::hours(24));
    const auto timestamp = fs::last_write_time(archive);
    execute({command[0], command[1], archive, source, small, large, link}, gn);
    require(readFile(archive) == before && fs::last_write_time(archive) == timestamp,
            "Changing input timestamps or argument order rewrote the ZIP");
    const auto outside = test.out / "outside.hyb";
    writeFile(outside, "Outside the dictionary directory");
    for (const auto &bad : {Args{command[0], command[1], archive, source, small, small},
                            Args{command[0], command[1], archive, source, small, outside},
                            Args{command[0], command[1], archive, source, small, source / "missing.hyb"}}) {
        require(test.capture(bad, gn, true).status != 0 && readFile(archive) == before,
                "An invalid ZIP input replaced the previous archive");
    }
    std::cout << "Hyphenation ZIP bytes, entry paths, metadata, and output preservation passed\n";
}

void devToolsGrd(const TestRun &test, const fs::path &gn)
{
    const std::string target =
            "gen/third_party/devtools-frontend/src/front_end/devtools_resources.grd";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require((command.size() == 4 || (command.size() == 5 && command[4] == "--compress")) &&
            fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-grd" && command[3] == target,
            "The DevTools GRD action must invoke Fil-C directly");

    const auto input = test.out / "frontend files.rsp";
    const auto output = test.out / "gen files/devtools_resources.grd";
    const std::string inventory =
            "Images/first-icon.svg 'panels/test & fixture.js' \"images/icon.png\"\n"
            "test/index.html test/theme.css test/list.json test/help.md test/README.MD "
            "test/...css 'test\\nested-file.js'\n";
    writeFile(input, inventory);
    const Args plain{command[0], command[1], input, output};
    execute(plain, gn);
    const auto uncompressed = readFile(output);
    auto compress = plain;
    compress.emplace_back("--compress");
    execute(compress, gn);
    const auto compressed = readFile(output);
    require(compressed.contains("filename=\"grit/devtools_resources.h\" type=\"rc_header\"") &&
            compressed.contains("filename=\"grit/devtools_resources_map.cc\" type=\"resource_file_map_source\"") &&
            compressed.contains("filename=\"grit/devtools_resources_map.h\" type=\"resource_map_header\"") &&
            compressed.contains("filename=\"devtools_resources.pak\" type=\"data_package\"") &&
            compressed.contains("name=\"COMPRESSED_PROTOCOL_JSON\" file=\"${protocol_file}\"") &&
            compressed.contains("compress=\"brotli\" type=\"BINDATA\" skip_in_resource_map=\"true\""),
            "The GRD must retain the standard outputs and the special debugger protocol include");
    require(compressed.contains("file=\"Images/first-icon.svg.compressed\" name=\"IMAGES_FIRST_ICON_SVG\"") &&
            compressed.contains("file=\"panels/test &amp; fixture.js.compressed\" "
                                "name=\"PANELS_TEST &amp; FIXTURE_JS\" "
                                "resource_path=\"panels/test &amp; fixture.js\" type=\"BINDATA\" compress=\"false\"") &&
            compressed.contains("file=\"test\\nested-file.js.compressed\" name=\"TEST_NESTED_FILE_JS\"") &&
            compressed.find("IMAGES_FIRST_ICON_SVG") < compressed.find("PANELS_TEST &amp; FIXTURE_JS") &&
            compressed.find("PANELS_TEST &amp; FIXTURE_JS") < compressed.find("IMAGES_ICON_PNG"),
            "The GRD must retain response-file quoting, paths, transformed IDs, and ordering");
    for (const std::string_view file : {"Images/first-icon.svg", "test/index.html", "test/theme.css",
                                        "test/list.json", "test/help.md"}) {
        require(uncompressed.contains("file=\"" + std::string(file) + "\"") &&
                compressed.contains("file=\"" + std::string(file) + ".compressed\""),
                "Release and debug manifests disagree with the compression rules for " + std::string(file));
    }
    for (const std::string_view file : {"images/icon.png", "test/README.MD", "test/...css"}) {
        require(compressed.contains("file=\"" + std::string(file) + "\""),
                "The release manifest must retain the original file for " + std::string(file));
    }

    const auto timestamp = fs::last_write_time(output);
    execute(compress, gn);
    require(fs::last_write_time(output) == timestamp, "An unchanged DevTools GRD was rewritten");
    for (const auto &bad : {inventory + "Images/first-icon.svg", inventory + "'unterminated"}) {
        writeFile(input, bad);
        require(test.capture(compress, gn, true).status != 0 && readFile(output) == compressed,
                "Invalid DevTools resource entries replaced the previous GRD");
    }
    std::cout << "DevTools GRD ordering, names, compression, and output preservation passed\n";
}

void devToolsCompression(const TestRun &test, const fs::path &gn)
{
    const std::string target =
            "gen/third_party/devtools-frontend/src/front_end/Images/3d-center.svg.compressed";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 2 && fs::path(command[0]).filename() == "qt_filc_devtools_compress",
            "The DevTools compression action must invoke Fil-C directly");

    const auto input = test.out / "frontend files.rsp";
    const auto asset = test.out / "quotes & bytes.svg";
    const auto empty = test.out / "empty.css";
    const fs::path packed = asset.string() + ".compressed";
    const fs::path digest = asset.string() + ".hash";
    const auto inventory = "\"" + asset.string() + "\"\n'" + empty.string() + "'\n";
    const auto bytes = std::string("\x00\xff\x80\x0a", 4);
    writeFile(asset, bytes);
    writeFile(empty, {});
    writeFile(input, inventory);
    const Args compress{command[0], input};
    execute(compress, gn);

    const auto verify = [&](const fs::path &file, const std::string &original,
                            std::string_view expectedSha1) {
        const auto wrapped = readFile(file.string() + ".compressed");
        auto expectedHeader = std::string("\x1e\x9b", 2);
        for (std::uint64_t size = original.size(); expectedHeader.size() < 8; size >>= 8)
            expectedHeader += static_cast<char>(size & 0xff);
        require(wrapped.size() > 8 && wrapped.starts_with(expectedHeader),
                "The DevTools Brotli stream needs GRIT's magic and six-byte input length");
        const auto payload = test.out / "payload.br";
        writeFile(payload, std::string_view(wrapped).substr(8));
        const auto decoded = test.capture({test.fil / "bin/brotli", "-d", "-c", "--", payload});
        require(decoded.status == 0 && decoded.text == original,
                "Brotli decoding must recover the original bytes");
        require(readFile(file.string() + ".hash") == expectedSha1,
                "The compression cache must store the original bytes' lowercase SHA-1");
    };
    verify(asset, bytes, "8241f51896e05daeb30134f6ed965b2e8598c968");
    verify(empty, "", "da39a3ee5e6b4b0d3255bfef95601890afd80709");

    const auto timestamp = fs::last_write_time(packed) - std::chrono::hours(24);
    fs::last_write_time(packed, timestamp);
    fs::last_write_time(digest, timestamp);
    execute(compress, gn);
    require(fs::last_write_time(packed) == timestamp && fs::last_write_time(digest) == timestamp,
            "A valid compression cache entry was rewritten");
    fs::remove(packed);
    execute(compress, gn);
    verify(asset, bytes, "8241f51896e05daeb30134f6ed965b2e8598c968");

    fs::remove(packed);
    fs::create_directory(packed);
    writeFile(asset, "abc");
    require(test.capture(compress, gn, true).status != 0 && !fs::exists(digest),
            "A failed replacement must invalidate the stale cache entry");
    fs::remove(packed);
    execute(compress, gn);
    verify(asset, "abc", "a9993e364706816aba3e25717850c26c9cd0d89d");
    writeFile(input, inventory + "\"" + asset.string() + "\"");
    require(test.capture(compress, gn, true).status != 0,
            "A duplicate input must be rejected before concurrent writes");
    std::cout << "DevTools Brotli payloads, size headers, SHA-1 cache, and retry passed\n";
}

void devToolsCopy(const TestRun &test, const fs::path &gn)
{
    const auto commandFor = [&](std::string_view output) {
        const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s",
                "gen/third_party/devtools-frontend/src/" + std::string(output)}, gn));
        require(command.size() == 3 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
                command[1] == "devtools-copy", "The DevTools copy action must invoke Fil-C directly");
        return command[0];
    };
    const auto tool = commandFor("favicon.ico");
    require(commandFor("front_end/Images/accelerometer-bottom.png") == tool &&
            commandFor("front_end/core/common/common.prebundle.ts") == tool,
            "The DevTools copy rules must share one Fil-C tool");

    const auto input = test.out / "asset list.rsp";
    const auto asset = test.out / "source inputs/test, icon.png";
    const auto script = test.out / "source inputs/main.ts";
    const auto reference = test.out / "old asset.png";
    const auto output = test.out / "generated files/icons/test, icon.png";
    const auto renamed = test.out / "generated files/common.prebundle.ts";
    const auto quote = [](const fs::path &file) { return "\"" + file.string() + "\""; };
    const auto inventory = quote(asset) + "\n" + quote(script) + "\n" +
            quote(output) + "\n" + quote(renamed);
    const std::string bytes("\x00\xff\r\n\x80", 5);
    fs::create_directories(asset.parent_path());
    fs::create_directories(output.parent_path());
    writeFile(asset, bytes);
    writeFile(script, "source\r\n");
    writeFile(reference, "previous asset");
    fs::create_hard_link(reference, output);
    writeFile(input, inventory);
    const Args copy{tool, "devtools-copy", input};
    execute(copy, gn);
    require(readFile(output) == bytes && readFile(renamed) == "source\r\n",
            "The copy must preserve binary bytes and line endings through a rename");
    require(readFile(reference) == "previous asset" && !fs::equivalent(reference, output) &&
            !fs::equivalent(asset, output), "Staging must leave the previous hardlink target intact");

    const auto timestamp = fs::last_write_time(output) - std::chrono::hours(24);
    fs::last_write_time(output, timestamp);
    execute(copy, gn);
    require(fs::last_write_time(output) == timestamp, "An unchanged asset was rewritten");
    writeFile(asset, "replacement");
    execute(copy, gn);
    require(readFile(output) == "replacement", "The changed source was not staged");
    writeFile(input, inventory + "\n" + quote(reference));
    require(test.capture(copy, gn, true).status != 0 && readFile(output) == "replacement",
            "A mismatched copy inventory must preserve the previous outputs");
    std::cout << "DevTools staging passed for binary bytes, renamed paths, hardlinks, and restat\n";
}

void devToolsValidation(const TestRun &test, const fs::path &gn)
{
    const auto commandFor = [&](std::string_view stamp, std::string_view subcommand) {
        const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s",
                "gen/third_party/devtools-frontend/src/" + std::string(stamp)}, gn));
        require(command.size() == 5 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
                command[1] == subcommand, "The DevTools validation rules must invoke Fil-C directly");
        return command[0];
    };
    const auto tool = commandFor("assert_grd.stamp", "devtools-check-grd");
    require(commandFor("assert_third_party_readmes.stamp", "devtools-check-readmes") == tool,
            "The DevTools validation rules must share a Fil-C tool");

    const auto expected = test.out / "expected files.json";
    const auto actual = test.out / "input files.json";
    const auto readmes = test.out / "additional_readme_paths.json";
    const auto grdStamp = test.out / "gen/assert_grd.stamp";
    const auto readmeStamp = test.out / "gen/assert_third_party_readmes.stamp";
    const Args checkGrd{tool, "devtools-check-grd", expected, actual, grdStamp};
    const Args checkReadmes{tool, "devtools-check-readmes", expected, readmes, readmeStamp};
    writeFile(expected, R"(["front_end/third_party/sample/a.js",
                            "front_end/third_party/puppeteer/b.js",
                            "front_end/third_party_tools/é.js"])");
    writeFile(actual, R"(["front_end/third_party_tools/\u00e9.js",
                          "front_end/third_party/puppeteer/b.js"])");
    const auto missing = test.capture(checkGrd, gn, true);
    require(missing.status != 0 && missing.text.contains("Missing generated resource") &&
            missing.text.contains("sample/a.js") && !fs::exists(grdStamp),
            "A missing resource must fail before writing a success stamp");
    writeFile(actual, R"(["front_end/third_party_tools/\u00e9.js",
                          "front_end/third_party/puppeteer/b.js",
                          "front_end/third_party/sample/a.js",
                          "front_end/third_party/sample/a.js"])");
    execute(checkGrd, gn);
    writeFile(readmes, R"(["sample", "puppeteer", "codemirror", "puppeteer/third_party/mitt"])");
    execute(checkReadmes, gn);
    require(readFile(grdStamp).empty() && readFile(readmeStamp).empty(),
            "Both validations must publish empty success stamps");

    const auto timestamp = fs::last_write_time(grdStamp) - std::chrono::hours(24);
    fs::last_write_time(grdStamp, timestamp);
    fs::last_write_time(readmeStamp, timestamp);
    execute(checkGrd, gn);
    execute(checkReadmes, gn);
    writeFile(actual, R"(["front_end/unexpected.js", "front_end/third_party/sample/a.js"])");
    const auto mismatch = test.capture(checkGrd, gn, true);
    require(mismatch.status != 0 && mismatch.text.contains("Missing generated resource") &&
            mismatch.text.contains("Unexpected generated resource") &&
            mismatch.text.contains("unexpected.js"), "Report missing and unexpected resources together");
    writeFile(actual, R"(["front_end/third_party/sample/a.js", 17])");
    require(test.capture(checkGrd, gn, true).status != 0,
            "A resource inventory must be a JSON array of strings");
    writeFile(readmes, R"(["unused", "puppeteer", "codemirror", "puppeteer/third_party/mitt"])");
    const auto licenses = test.capture(checkReadmes, gn, true);
    require(licenses.status != 0 && licenses.text.contains("Missing third-party README: sample") &&
            licenses.text.contains("Unused third-party README: unused") &&
            !licenses.text.contains("codemirror") && !licenses.text.contains("mitt"),
            "Report missing and unused README entries while honoring the existing exceptions");
    require(readFile(grdStamp).empty() && fs::last_write_time(grdStamp) == timestamp &&
            readFile(readmeStamp).empty() && fs::last_write_time(readmeStamp) == timestamp,
            "Unchanged or invalid validation inputs must preserve existing stamps");
    std::cout << "DevTools resource and license inventory validation passed\n";
}

void inspectorProtocol(const TestRun &test, const fs::path &gn)
{
    const std::string target = "gen/third_party/blink/public/devtools_protocol/protocol.json";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 6 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "inspector-protocol" && command[2] == target,
            "The Blink protocol rule must invoke Fil-C directly");

    const auto root = test.out / "schema.pdl";
    const auto included = test.out / "included file.pdl";
    const auto extra = test.out / "extra.json";
    const auto output = test.out / "gen/protocol.json";
    const auto depfile = test.out / "gen/protocol.d";
    const std::string schema =
            "version\n  major 1\n  minor 2\ninclude included file.pdl\n"
            "# Main API.\n# Another line.\n#\nexperimental deprecated domain Example\n"
            "  depends on Shared\n  type Raw extends binary\n"
            "  type State extends string\n    enum\n      ready\n        paused\n"
            "  command fetch\n    parameters\n      optional array of Shared.Value values\n"
            "      enum kind\n        value\n    returns\n      Raw data\n"
            "  event changed\n    parameters\n      string value\n"
            "  command oldFetch\n    redirect Shared\n";
    writeFile(root, schema);
    writeFile(included, "version\n  major 3\n  minor 4\ndomain Shared\n  type Value extends object\n");
    writeFile(extra, R"({"version":{"major":"2","minor":"9"},"domains":[{"domain":"Extra"}]})");
    const Args generate{command[0], command[1], output, depfile, root, extra};
    execute(generate, gn);
    const auto json = readFile(output);
    const auto dependency = readFile(depfile);
    require(json.contains("\"major\": \"2\"") && json.contains("\"minor\": \"9\"") &&
            json.find("\"domain\": \"Shared\"") < json.find("\"domain\": \"Example\"") &&
            json.find("\"domain\": \"Example\"") < json.find("\"domain\": \"Extra\""),
            "Domain order and the final input's version must survive concatenation");
    for (const std::string_view token : {"\"description\": \"Main API.\\nAnother line.\"",
                                        "\"binary\"", "\"ready\"", "\"paused\"", "\"events\"",
                                        "\"experimental\": true", "\"deprecated\": true",
                                        "\"redirect\": \"Shared\"", "\"optional\": true",
                                        "\"type\": \"array\"", "\"$ref\": \"Shared.Value\""}) {
        require(json.contains(token), "Missing protocol field " + std::string(token));
    }
    require(dependency.starts_with(output.string() + ":") && dependency.contains("schema.pdl") &&
            dependency.contains("included\\ file.pdl") && dependency.contains("extra.json"),
            "The Ninja depfile must track included PDL and JSON inputs");
    const auto timestamp = fs::last_write_time(output);
    execute(generate, gn);
    require(fs::last_write_time(output) == timestamp, "An unchanged protocol was rewritten");
    writeFile(included, "include schema.pdl\n");
    const auto rejected = test.capture(generate, gn, true);
    require(rejected.status != 0 && rejected.text.contains("cycle") && readFile(output) == json &&
            readFile(depfile) == dependency, "An include cycle replaced the existing protocol or depfile");
    std::cout << "Inspector protocol order, types, include dependencies, and output preservation passed\n";
}

void inspectorCompatibility(const TestRun &test, const fs::path &gn)
{
    const std::string target = "gen/third_party/blink/public/devtools_protocol/browser_protocol.stamp";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 6 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "inspector-compat" && command[2] == target,
            "The Blink compatibility rule must invoke Fil-C directly");

    const auto source = test.out / "test protocol.pdl";
    const auto baseline = test.out / "test protocol-1.3.json";
    const auto include = test.out / "shared definition.pdl";
    const auto stamp = test.out / "gen/compat.stamp";
    const auto depfile = test.out / "gen/compat.d";
    const Args check{command[0], command[1], stamp, depfile, source};
    const std::string schema =
            "version\n  major 1\n  minor 3\ninclude shared definition.pdl\n"
            "domain Test\n  command request\n    returns\n      array of Shared.Data result\n"
            "      boolean available\n  event changed\n    parameters\n      Shared.Data data\n";
    const std::string sharedSchema = "domain Shared\n  type Data extends object\n    properties\n      binary content\n";
    writeFile(baseline, R"({
        "version":{"major":"1","minor":"3"},
        "domains":[
          {"domain":"Test","commands":[{"name":"request",
            "parameters":[{"name":"obsolete","type":"string"}],
            "returns":[{"name":"result","type":"array","items":{"$ref":"Shared.Data"}}]}],
            "events":[{"name":"changed","parameters":[{"name":"data","$ref":"Shared.Data"}]},
                      {"name":"experimental","experimental":true}]},
          {"domain":"Shared","types":[{"id":"Data","type":"object","properties":[
            {"name":"content","type":"string"},{"name":"temporary","hidden":true,"type":"integer"}
          ]}]}
        ]})");
    writeFile(source, schema);
    writeFile(include, sharedSchema);
    execute(check, gn);
    const auto originalDepfile = readFile(depfile);
    require(readFile(stamp).empty() &&
            originalDepfile.contains("test\\ protocol-1.3.json") &&
            originalDepfile.contains("shared\\ definition.pdl"),
            "A compatible protocol must track its baseline and transitive includes");

    const auto time = fs::last_write_time(stamp) - std::chrono::hours(24);
    fs::last_write_time(stamp, time);
    execute(check, gn);
    writeFile(source, replace(schema, "    returns\n", "    parameters\n      integer mandatory\n    returns\n"));
    writeFile(include, "domain Shared\n  type Data extends object\n    properties\n      optional binary content\n");
    const auto rejected = test.capture(check, gn, true);
    require(rejected.status != 0 && rejected.text.contains("Test.request.mandatory: required parameter has been added") &&
            rejected.text.contains("required property is now optional") &&
            rejected.text.contains("Shared.Data"), "Report an incompatible request and nested response together");
    writeFile(include, sharedSchema);
    writeFile(source, replace(schema, "array of Shared.Data result", "array of Shared.Missing result"));
    const auto unresolved = test.capture(check, gn, true);
    require(unresolved.status != 0 && unresolved.text.contains("Cannot resolve type Shared.Missing"),
            "An unresolved reference inside an array must fail validation");
    writeFile(source, "version\n  major 1\n  minor 3\ninclude shared definition.pdl\ndomain Test\n");
    const auto removed = test.capture(check, gn, true);
    require(removed.status != 0 && removed.text.contains("Test.request: command has been removed") &&
            removed.text.contains("Test.changed: event has been removed"),
            "Removed stable commands and events must fail validation");
    require(readFile(stamp).empty() && fs::last_write_time(stamp) == time &&
            readFile(depfile) == originalDepfile, "Failed or unchanged checks must preserve prior outputs");
    std::cout << "Inspector compatibility, stable API rules, and baseline dependency tracking passed\n";
}

void inspectorClientChecks(const TestRun &test, const fs::path &gn)
{
    const auto commandFor = [&](const std::string &target, std::string_view schema) {
        const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
        require(command.size() == 5 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
                command[1] == "inspector-compat" && command[2] == target &&
                fs::path(command[4]).filename() == schema,
                "The inspector client check must invoke Fil-C directly with its own schema");
        return command[0];
    };
    const auto ui = commandFor("gen/components/ui_devtools/protocol.stamp", "protocol.json");
    require(commandFor("gen/v8/src/inspector/js_protocol.stamp", "js_protocol.pdl") == ui,
            "V8 and UI DevTools must share the Fil-C checker");

    const auto source = test.out / "inspector schema.json";
    const auto baseline = test.out / "inspector schema-1.3.json";
    const auto stamp = test.out / "gen/protocol.stamp";
    const auto depfile = test.out / "gen/protocol.d";
    const Args check{ui, "inspector-compat", stamp, depfile, source};
    const std::string unresolved = R"({
        "version":{"major":"1","minor":"3"},
        "domains":[{"domain":"Ui","types":[{"id":"Payload","type":"object"}],
          "commands":[{"name":"get","returns":[{"name":"result","$ref":"Missing"}]}]}]
    })";
    writeFile(source, unresolved);
    const auto rejected = test.capture(check, gn, true);
    require(rejected.status != 0 && rejected.text.contains("Cannot resolve type Ui.Missing") &&
            !fs::exists(stamp) && !fs::exists(depfile),
            "A standalone JSON schema must reject unresolved references before publishing outputs");
    writeFile(source, replace(unresolved, "\"Missing\"", "\"Payload\""));
    writeFile(baseline, R"({"version":{"major":"1","minor":"3"},"domains":[{"domain":"Legacy"}]})");
    execute(check, gn);
    const auto dependencies = readFile(depfile);
    require(readFile(stamp).empty() && dependencies.contains("inspector\\ schema.json") &&
            !dependencies.contains("inspector\\ schema-1.3.json"),
            "Standalone JSON validation must track the input schema itself");
    std::cout << "V8 and UI DevTools checker dispatch and standalone JSON reference validation passed\n";
}

void browserProtocol(const TestRun &test, const fs::path &gn, std::string_view route)
{
    const std::string blink = "gen/third_party/blink/public/devtools_protocol/protocol.json";
    require(route.empty() || route == "content" || route == "chrome", "Expected a content or chrome route");
    Args outputs;
    if (route != "chrome")
        outputs.emplace_back("gen/content/browser/devtools/protocol.json");
    if (route != "content")
        outputs.emplace_back("gen/chrome/browser/devtools/protocol.json");
    const auto commandFor = [&](const std::string &output) {
        const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", output}, gn));
        require(command.size() >= 5 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
                command[1] == "inspector-protocol" && command[2] == output && command[4] == blink,
                "The browser protocol merge must invoke Fil-C directly with the Blink schema");
        return command;
    };
    std::vector<Args> commands;
    for (const auto &output : outputs)
        commands.push_back(commandFor(output));

    Args planned{"ninja", "-t", "commands"};
    planned.insert(planned.end(), outputs.begin(), outputs.end());
    std::istringstream plan(test.output(planned, gn));
    for (std::string line; std::getline(plan, line);) {
        const auto command = splitCommand(line);
        require(command.size() >= 2 && command[0] == commands.front()[0] &&
                (command[1] == "inspector-protocol" || command[1] == "inspector-compat"),
                "The browser protocol targets must reach Blink through compiled actions");
    }
    Args build{"ninja"};
    build.insert(build.end(), outputs.begin(), outputs.end());
    execute(build, gn);
    const auto base = readFile(gn / blink);
    const auto start = base.find("\"domains\": [");
    const auto end = base.rfind("\n    ]");
    require(start != base.npos && end != base.npos && start < end, "Expected the Blink domain array");
    for (const auto &command : commands) {
        const auto merged = readFile(gn / command[2]);
        const auto deps = readFile(gn / command[3]);
        require(deps.contains(blink), "The merge must track the generated Blink protocol input");
        if (command.size() == 5) {
            require(merged == base, "An unextended browser protocol must preserve the Blink JSON");
            continue;
        }
        const auto prefix = merged.find(base.substr(start, end - start));
        require(prefix != merged.npos && merged.substr(0, prefix).contains("\"minor\": \"0\""),
                "An extended protocol must retain the Blink domains and adopt the final schema version");
        auto previous = prefix + end - start;
        for (size_t i = 5; i < command.size(); ++i) {
            const auto input = fs::path(command[i]).filename();
            const std::string_view domain = input == "viz_debugger.pdl" ? "VisualDebugger" :
                    input == "native_profiling.pdl" ? "NativeProfiling" :
                    input == "cros_protocol.pdl" ? "WindowManager" : "";
            require(!domain.empty() && deps.contains(command[i]), "Expected a tracked protocol extension");
            const auto position = merged.find("\"domain\": \"" + std::string(domain) + "\"", previous);
            require(position != merged.npos, "Missing or out-of-order browser protocol extension");
            previous = position + 1;
        }
    }
    std::cout << "Browser protocol merges, Blink prerequisites, and depfiles passed\n";
}

void devToolsEntrypoints(const TestRun &test, const fs::path &gn)
{
    const std::string frontend = "gen/third_party/devtools-frontend/src/front_end/";
    const auto html = splitCommand(test.output({"ninja", "-t", "commands", "-s", frontend + "devtools_app.html"}, gn));
    const auto workspace = splitCommand(test.output({"ninja", "-t", "commands", "-s",
            frontend + ".well-known/appspecific/com.chrome.devtools.json"}, gn));
    require(html.size() == 12 && workspace.size() == 4 &&
            fs::path(html[0]).filename() == "qt_filc_header_generators" &&
            html[0] == workspace[0] && html[1] == "devtools-html" &&
            workspace[1] == "devtools-workspace", "The DevTools entrypoints must be generated directly by Fil-C");

    const auto input = test.out / "template with spaces.html";
    const auto pages = test.out / "generated pages";
    const std::string fixture = "entry=%ENTRYPOINT_NAME%/%ENTRYPOINT_NAME%.js\r\nkeep=100%\r\n";
    writeFile(input, fixture);
    const auto first = pages / "first.html";
    const Args render{html[0], html[1], input, pages, "first", "north-tools"};
    execute(render, gn);
    require(readFile(first) == "entry=first/first.js\r\nkeep=100%\r\n" &&
            readFile(pages / "north-tools.html") == "entry=north-tools/north-tools.js\r\nkeep=100%\r\n",
            "Entrypoint substitution must preserve the surrounding template bytes");
    const auto before = fs::last_write_time(first) - std::chrono::hours(24);
    fs::last_write_time(first, before);
    execute(render, gn);
    require(fs::last_write_time(first) == before, "An unchanged entrypoint was rewritten");
    writeFile(input, "changed %ENTRYPOINT_NAME%");
    const Args invalid{html[0], html[1], input, pages, "first", "../outside"};
    require(test.capture(invalid, gn, true).status != 0 &&
            fs::last_write_time(first) == before && !fs::exists(test.out / "outside.html"),
            "Invalid entrypoint names must fail before changing any outputs");

    const auto checkout = test.out / "source checkout\"";
    const auto alias = test.out / "checkout alias";
    fs::create_directories(checkout / "front_end");
    fs::create_directory_symlink(checkout, alias);
    const auto output = test.out / ".well-known/appspecific/com.chrome.devtools.json";
    execute({workspace[0], workspace[1], checkout, output}, gn);
    const auto root = (fs::canonical(checkout) / "front_end").string();
    const auto hashInput = test.out / "UUID input";
    const std::string nameSpace("\x2b\xa6\x25\x48\xf4\xe9\x11\xef\x9c\xd2\x02\x42\xac\x12\x00\x02", 16);
    writeFile(hashInput, nameSpace + root);
    auto sha = test.output({test.fil / "bin/sha1sum", hashInput}).substr(0, 32);
    constexpr std::string_view digits = "0123456789abcdef";
    sha[12] = '5';
    sha[16] = digits[(digits.find(sha[16]) & 3) | 8];
    const auto uuid = sha.substr(0, 8) + "-" + sha.substr(8, 4) + "-" + sha.substr(12, 4) +
            "-" + sha.substr(16, 4) + "-" + sha.substr(20);
    const auto expected = "{\n  \"workspace\": {\n    \"root\": \"" + replace(root, "\"", "\\\"") +
            "\",\n    \"uuid\": \"" + uuid + "\"\n  }\n}";
    require(readFile(output) == expected, "Workspace JSON must retain the escaped source path and UUID version 5");
    const auto stamp = fs::last_write_time(output) - std::chrono::hours(24);
    fs::last_write_time(output, stamp);
    execute({workspace[0], workspace[1], alias, output}, gn);
    require(readFile(output) == expected && fs::last_write_time(output) == stamp,
            "A checkout alias must preserve the workspace identity and output timestamp");
    std::cout << "DevTools HTML template bytes, workspace UUID, and incremental outputs passed\n";
}

void devToolsTsconfig(const TestRun &test, const fs::path &gn)
{
    const std::string dir = "gen/third_party/devtools-frontend/src/front_end/core/common/";
    const auto config = splitCommand(test.output({"ninja", "-t", "commands", "-s", dir + "bundle-tsconfig.json"}, gn));
    const auto declaration = splitCommand(test.output({"ninja", "-t", "commands", "-s", dir + "common.d.ts"}, gn));
    require(config.size() >= 4 && declaration.size() == 4 &&
            fs::path(config[0]).filename() == "qt_filc_header_generators" &&
            config[0] == declaration[0] && config[1] == "devtools-tsconfig" &&
            declaration[1] == "devtools-copy" && declaration[2] == dir + "common.prebundle.d.ts" &&
            declaration[3] == dir + "common.d.ts", "The DevTools TypeScript build-support actions must invoke Fil-C directly");
    require(test.output({"ninja", "-t", "query", dir + "common.d.ts"}, gn).contains(dir + "common.prebundle.d.ts"),
            "Ninja must track the declaration copied from the prebundle output");

    const Args generate{config[0], config[1], "gen/bundle-tsconfig.json", "src \"input\"/module.ts",
                        ":sibling", "../imports:explicit", "../mod"};
    execute(generate, test.out);
    const auto output = test.out / "gen/bundle-tsconfig.json";
    const std::string expected =
            R"({"compilerOptions":{"composite":true,"outDir":".","baseUrl":".","rootDir":"../src \"input\""},"files":["../src \"input\"/module.ts"],"references":[{"path":"./sibling-tsconfig.json"},{"path":"../imports/explicit-tsconfig.json"},{"path":"../mod/mod-tsconfig.json"}]})";
    require(readFile(output) == expected, "Entrypoint paths, JSON escaping, and the three reference forms must match");
    execute({config[0], config[1], "gen/local-tsconfig.json", "gen/local.ts"}, test.out);
    require(readFile(test.out / "gen/local-tsconfig.json") ==
            R"({"compilerOptions":{"composite":true,"outDir":".","baseUrl":".","rootDir":"."},"files":["local.ts"],"references":[]})",
            "An entrypoint next to its config must use a dot root and allow no dependencies");
    const auto stamp = fs::last_write_time(output) - std::chrono::hours(24);
    fs::last_write_time(output, stamp);
    execute(generate, test.out);
    require(fs::last_write_time(output) == stamp, "An unchanged TypeScript config was rewritten");

    const auto prebundle = test.out / "gen/common.prebundle.d.ts";
    const auto copied = test.out / "gen/common.d.ts";
    writeFile(prebundle, "declaration fixture\r\n");
    execute({declaration[0], declaration[1], prebundle, copied}, test.out);
    require(readFile(copied) == readFile(prebundle) && !fs::equivalent(copied, prebundle),
            "The declaration must be copied byte for byte to an independent output");
    std::cout << "DevTools TypeScript config paths, declaration copies, and incremental outputs passed\n";
}

void devToolsProjectConfig(const TestRun &test, const fs::path &gn)
{
    const auto command = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s",
             "gen/third_party/devtools-frontend/src/frontend_indexer_tsconfig-tsconfig.json"}, gn));
    require(command.size() >= 3 &&
            fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-project-config", "DevTools project config must invoke Fil-C directly");

    const auto root = test.out / "devtools source";
    const auto base = root / "config/typescript/tsconfig.base.json";
    const auto list = test.out / "files list.txt";
    const auto result = test.out / "gen/project-tsconfig.json";
    fs::create_directories(base.parent_path());
    writeFile(base, R"({"compilerOptions":{"strict":true,"module":"esnext","keep":42}})");
    writeFile(list, "\"" + (root / "first file.ts").string() + "\"\n'" +
                    (root / "second.ts").string() + "'\n");
    const Args generate{command[0], command[1], base, "--tsconfig_output_location", result,
                        "--front_end_directory", root, "--sources-list", list,
                        "--deps", "../dep/project-tsconfig.json", "--additional-type-definitions",
                        root / "types.d.ts", "--test-only", "--runs-in=node",
                        "--is_web_worker", "--no-emit", "--tsconfig-only"};
    execute(generate, gn);
    const auto output = readFile(result);
    const auto first = output.find("../devtools source/first file.ts");
    const auto second = output.find("../devtools source/second.ts");
    const auto global = output.find("../devtools source/front_end/legacy/legacy-defs.d.ts");
    const auto extra = output.find("../devtools source/types.d.ts");
    require(first < second && second < global && global < extra && extra < output.size() &&
            output.contains(R"("path": "../dep/project-tsconfig.json")") &&
            output.contains(R"("rootDir": "../devtools source")") &&
            output.contains(R"("module": "nodenext")") &&
            output.contains(R"("moduleResolution": "nodenext")") &&
            output.contains(R"("emitDeclarationOnly": true)") &&
            output.contains(R"("skipLibCheck": true)") &&
            output.contains(R"("keep": 42)") && output.contains(R"("webworker.iterable")") &&
            output.contains(R"("../devtools source/node_modules/@types")") &&
            !output.contains("karma-chai-sinon"), "DevTools project configuration changed");

    const auto stamp = fs::last_write_time(result) - std::chrono::hours(24);
    fs::last_write_time(result, stamp);
    execute(generate, gn);
    require(fs::last_write_time(result) == stamp, "Unchanged DevTools project config was rewritten");
    writeFile(list, "'unclosed");
    require(test.capture(generate, gn, true).status != 0 &&
            readFile(result) == output && fs::last_write_time(result) == stamp,
            "Invalid DevTools source list must leave the previous project config intact");
    std::cout << "DevTools project paths, options, source-list validation, and incremental output passed\n";
}

void devToolsTypeDeclarations(const TestRun &test, const fs::path &gn)
{
    const std::string platform = "gen/third_party/devtools-frontend/src/front_end/core/platform/";
    const auto command = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", platform + "Brand.js"}, gn));
    const auto constructor = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", platform + "Constructor.js"}, gn));
    require(command.size() >= 3 && constructor == command &&
            fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-type-declarations", "DevTools type declarations must invoke Fil-C directly");

    const auto root = test.out / "devtools source";
    const auto base = root / "config/typescript/tsconfig.base.json";
    const auto source = root / "Types.ts";
    const auto config = test.out / "gen/project-tsconfig.json";
    const auto js = config.parent_path() / "Types.js";
    const auto map = config.parent_path() / "Types.js.map";
    const auto declarations = config.parent_path() / "Types.d.ts";
    fs::create_directories(base.parent_path());
    writeFile(base, R"({"compilerOptions":{"module":"esnext","sourceMap":true,"inlineSources":true}})");
    const std::string original =
            "/* License */\nexport interface Interface<T> { field: T }\n"
            "export type Alias<T> = Interface<T> | null;\n";
    writeFile(source, original);
    const Args generate{command[0], command[1], base, "--tsconfig_output_location", config,
                        "--front_end_directory", root, "--sources", source};
    execute(generate, gn);
    const auto script = readFile(js);
    const auto sourcemap = readFile(map);
    require(script == "export {};\n//# sourceMappingURL=Types.js.map\n" &&
            readFile(declarations) == original && sourcemap.contains("../devtools source/Types.ts") &&
            sourcemap.contains(R"("mappings":"")") && sourcemap.contains("export interface Interface<T>"),
            "Type-only modules must emit declarations and a source-mapped empty ES module");

    const auto stamp = fs::last_write_time(js) - std::chrono::hours(24);
    fs::last_write_time(js, stamp);
    execute(generate, gn);
    require(fs::last_write_time(js) == stamp, "Unchanged DevTools type-only script was rewritten");
    writeFile(source, "export const live = 1;\n");
    require(test.capture(generate, gn, true).status != 0 &&
            readFile(js) == script && readFile(map) == sourcemap && readFile(declarations) == original,
            "A DevTools module with runtime statements must preserve prior type-only outputs");

    const fs::path protocol = "gen/third_party/devtools-frontend/src/front_end/generated/protocol.js";
    const auto protocolCommand = splitCommand(test.output({"ninja", "-t", "commands", "-s", protocol}, gn));
    require(protocolCommand.size() >= 3 && protocolCommand[0] == command[0] &&
            protocolCommand[1] == "devtools-const-enum-namespaces",
            "DevTools protocol const enums must invoke Fil-C directly");
    execute({"ninja", "-C", gn, protocol});
    const auto protocolSource = (gn / protocolCommand.back()).lexically_normal();
    const auto protocolScript = gn / protocol;
    const auto protocolDeclarations = protocolScript.parent_path() / "protocol.d.ts";
    const auto protocolRuntime = readFile(protocolScript);
    const auto devTools = protocolScript.parent_path().parent_path().parent_path();
    require(protocolRuntime.contains("export const Debugger =") &&
            protocolRuntime.contains("DebugSymbolsType[\"ExternalDWARF\"] = 'ExternalDWARF';") &&
            protocolRuntime.contains("export const ServiceWorker =") &&
            protocolRuntime.contains("ServiceWorkerVersionRunningStatus[\"Running\"] = 'running';") &&
            readFile(protocolDeclarations) == readFile(protocolSource) &&
            readFile(protocolScript.string() + ".map").contains("export namespace Accessibility") &&
            readFile(devTools / "input_grd_files.json").contains("front_end/generated/protocol.js"),
            "The protocol must preserve its declarations and package runtime const enums");

    const auto runtimeNamespace = readFile(protocolSource.parent_path().parent_path() /
                                          "panels/elements/ElementsTreeOutline.ts");
    const auto start = runtimeNamespace.find("export namespace ElementsTreeOutline {");
    const auto end = runtimeNamespace.find("\n}\n", start);
    require(start != std::string::npos && end != std::string::npos,
            "Expected the upstream namespace with a runtime enum");
    writeFile(source, runtimeNamespace.substr(start, end + 3 - start));
    const auto rejected = test.capture(generate, gn, true);
    require(rejected.status != 0 && rejected.text.contains("enum_declaration") &&
            readFile(js) == script && readFile(map) == sourcemap && readFile(declarations) == original,
            "A runtime enum in a namespace must preserve prior type-only outputs");

    const auto generated = protocol.parent_path();
    execute({"ninja", "-C", gn, generated / "generated-tsconfig.json"});
    for (const std::string name : {"ARIAProperties", "SupportedCSSProperties", "InspectorBackendCommands"}) {
        const auto target = generated / (name + ".js");
        const auto dataCommand = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
        require(dataCommand.size() >= 3 && dataCommand[1] == "devtools-data-module",
                name + " must invoke the Fil-C data emitter");
        auto expected = readFile(protocolSource.parent_path() / (name + ".js"));
        if (!expected.ends_with('\n'))
            expected += '\n';
        expected += "//# sourceMappingURL=" + name + ".js.map\n";
        require(readFile(gn / target) == expected, name + " runtime source was changed");
    }
    const auto aria = readFile(gn / generated / "ARIAProperties.d.ts");
    const auto css = readFile(gn / generated / "SupportedCSSProperties.d.ts");
    const auto inspector = readFile(gn / generated / "InspectorBackendCommands.d.ts");
    require(aria.contains("\"attributes\": Array<") && aria.contains("\"enum\"?: Array<string>") &&
            aria.contains("\"roles\": Array<") && css.contains("generatedProperties: Array<") &&
            css.contains("generatedAliasesFor: Map<string, string>") &&
            inspector.contains("registerCommand:") && inspector.contains("registerEnum:") &&
            inspector.contains("registerEvent:") && inspector.contains("registerType:") &&
            inspector.contains("\"typeRef\": null | string"),
            "DevTools data declarations must describe the pinned property and inspector exports");

    const auto scratchData = root / "ARIAProperties.js";
    const auto propertySource = readFile(protocolSource.parent_path() / "ARIAProperties.js");
    writeFile(scratchData, propertySource);
    const auto inPlace = test.capture({command[0], "devtools-data-module", base,
                                       "--tsconfig_output_location", root / "in-place-tsconfig.json",
                                       "--front_end_directory", root, "--sources", scratchData}, gn, true);
    require(inPlace.status != 0 && inPlace.text.contains("would overwrite its input") &&
            readFile(scratchData) == propertySource && !fs::exists(root / "in-place-tsconfig.json"),
            "The data emitter must reject an output directory that would overwrite a source module");
    std::cout << "DevTools protocol and property declarations, source maps, and runtime-code rejection passed\n";
}

void devToolsRuntimeTypeScript(const TestRun &test, const fs::path &gn)
{
    const std::string platform = "gen/third_party/devtools-frontend/src/front_end/core/platform/";
    const auto command = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", platform + "DateUtilities.js"}, gn));
    const auto timing = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", platform + "Timing.js"}, gn));
    require(command.size() >= 3 && timing == command &&
            fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-annotated-functions", "DevTools annotated functions must invoke Fil-C directly");

    const auto root = test.out / "devtools source";
    const auto base = root / "config/typescript/tsconfig.base.json";
    const auto source = root / "Demo.ts";
    const auto config = test.out / "gen/project-tsconfig.json";
    const auto js = config.parent_path() / "Demo.js";
    const auto map = config.parent_path() / "Demo.js.map";
    const auto declarations = config.parent_path() / "Demo.d.ts";
    fs::create_directories(base.parent_path());
    writeFile(base, R"({"compilerOptions":{"module":"esnext","sourceMap":true,"inlineSources":true}})");
    writeFile(source, "import type {A} from './A.js';\nexport type Count = number;\n"
                      "export const amount = (value: number): number => { return value; };\n"
                      "export function count(value: number): Count { return (value / 2) as Count; }\n");
    const Args generate{command[0], command[1], base, "--tsconfig_output_location", config,
                        "--front_end_directory", root, "--sources", source};
    execute(generate, gn);
    const auto script = readFile(js);
    const auto sourcemap = readFile(map);
    const auto dts = readFile(declarations);
    require(script.contains("export const amount = (value) => { return value; };") &&
            script.contains("export function count(value) { return (value / 2); }") &&
            !script.contains("import type") && !script.contains("export type") &&
            dts.contains("import type {A} from './A.js';") &&
            dts.contains("export type Count = number;") &&
            dts.contains("export declare const amount: (value: number) => number;") &&
            dts.contains("export declare function count(value: number): Count;") &&
            sourcemap.contains("../devtools source/Demo.ts") &&
            !sourcemap.contains(R"("mappings":"")"), "Annotated TypeScript emit or declaration shapes changed");

    const auto stamp = fs::last_write_time(js) - std::chrono::hours(24);
    fs::last_write_time(js, stamp);
    execute(generate, gn);
    require(fs::last_write_time(js) == stamp, "Unchanged DevTools executable script was rewritten");
    for (const std::string_view unsupported : {"export const inferred = (n: number) => n;\n",
                                               "export enum Value {First = getValue()}\n"}) {
        writeFile(source, unsupported);
        require(test.capture(generate, gn, true).status != 0 &&
                readFile(js) == script && readFile(map) == sourcemap && readFile(declarations) == dts,
                "Unsupported TypeScript must preserve prior native outputs");
    }
    const fs::path lantern = "gen/third_party/devtools-frontend/src/front_end/models/trace/lantern/types";
    const auto lanternCommand = splitCommand(test.output({"ninja", "-t", "commands", "-s", lantern / "Lantern.js"}, gn));
    const auto bundleCommand = splitCommand(test.output({"ninja", "-t", "commands", "-s", lantern / "types.js"}, gn));
    require(lanternCommand.size() >= 3 && lanternCommand[1] == "devtools-annotated-functions" &&
            bundleCommand.size() >= 3 && bundleCommand[1] == "devtools-namespace-bundle",
            "Lantern must use the Fil-C TypeScript emitter and namespace bundler");
    execute({"ninja", "-C", gn, lantern / "types.js"});
    const auto lanternScript = readFile(gn / lantern / "Lantern.js");
    const auto lanternDeclarations = readFile(gn / lantern / "Lantern.d.ts");
    const auto bundle = readFile(gn / lantern / "types.js");
    require(lanternScript.contains("export const NetworkRequestTypes") && lanternScript.contains("FedCM: 'FedCM'") &&
            !lanternScript.contains("import type") && !lanternScript.contains("namespace Simulation") &&
            !lanternScript.contains("as const") && lanternDeclarations.contains("export namespace Simulation") &&
            lanternDeclarations.contains("readonly FedCM: 'FedCM'") &&
            bundle.contains("NetworkRequestTypes") && !bundle.contains("from './Lantern.js'"),
            "Lantern's release bundle must retain the request types and erase the type-only namespace");

    const auto core = lantern.parent_path() / "core";
    const auto coreCommand = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", core / "LanternError.js"}, gn));
    const auto coreBundle = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", core / "core.js"}, gn));
    require(coreCommand.size() >= 3 && coreCommand[0] == lanternCommand[0] &&
            coreCommand[1] == "devtools-annotated-functions" &&
            coreBundle.size() >= 3 && coreBundle[0] == lanternCommand[0] &&
            coreBundle[1] == "devtools-namespace-bundle",
            "Lantern Core must compile and bundle its local exports with Fil-C");
    execute({"ninja", "-C", gn, core / "core.js"});
    const auto errorDeclarations = readFile(gn / core / "LanternError.d.ts");
    const auto analyzerDeclarations = readFile(gn / core / "NetworkAnalyzer.d.ts");
    const auto coreScript = readFile(gn / core / "core.js");
    require(errorDeclarations.contains("declare class LanternError extends Error") &&
            errorDeclarations.contains("export {LanternError};") &&
            analyzerDeclarations.contains("declare class NetworkAnalyzer") &&
            analyzerDeclarations.contains("export {NetworkAnalyzer};") &&
            coreScript.contains(" as LanternError,") && coreScript.contains(" as NetworkAnalyzer,"),
            "Lantern Core must declare and bundle both locally exported classes");

    const auto lanternRoot = lantern.parent_path();
    const auto overviewCommand = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", lanternRoot / "lantern.js"}, gn));
    require(overviewCommand.size() >= 3 && overviewCommand[0] == lanternCommand[0] &&
            overviewCommand[1] == "devtools-module-entrypoint",
            "The Lantern entrypoint must keep the original submodule imports");
    execute({"ninja", "-C", gn, lanternRoot / "lantern.js"});
    const auto graph = readFile(gn / lanternRoot / "graph/BaseNode.d.ts");
    const auto dns = readFile(gn / lanternRoot / "simulation/DNSCache.d.ts");
    const auto metrics = readFile(gn / lanternRoot / "metrics/metrics.js");
    const auto launcher = readFile(gn / lanternRoot / "lantern.js");
    require(graph.contains("readonly NETWORK: 'network';") &&
            dns.contains("static rttMultiplier: number;") &&
            metrics.contains(" as TBTUtils,") &&
            launcher.contains("from './simulation/simulation.js'"),
            "Lantern must emit its graph and simulation declarations and preserve the metrics namespace");
    std::cout << "DevTools annotated functions, type erasure, Lantern declarations and bundle passed\n";
}

void devToolsExtendedSignatures(const TestRun &test, const fs::path &gn)
{
    const std::string platform = "gen/third_party/devtools-frontend/src/front_end/core/platform/";
    const auto action = [&](std::string_view output) {
        return splitCommand(test.output(
                {"ninja", "-t", "commands", "-s", platform + std::string(output)}, gn));
    };
    const auto command = action("NumberUtilities.js");
    require(command.size() >= 3 && command == action("TypescriptUtilities.js") &&
            command == action("DOMUtilities.js") &&
            fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-annotated-functions", "DevTools extended signatures must invoke Fil-C directly");

    const auto root = test.out / "source";
    const auto base = root / "config/typescript/tsconfig.base.json";
    const auto source = root / "Demo.ts";
    const auto config = test.out / "gen/project-tsconfig.json";
    const auto js = config.parent_path() / "Demo.js";
    const auto declarations = config.parent_path() / "Demo.d.ts";
    fs::create_directories(base.parent_path());
    writeFile(base, R"({"compilerOptions":{"sourceMap":true,"inlineSources":true}})");
    writeFile(source, "export const compute = function(value: number, precision = 0,"
                      " extra?: number, ...weights: number[]): number { return value; };\n"
                      "export function guard<T>(value: T, reason?: string): asserts value is NonNullable<T> {"
                      " if (value == null) throw new Error(reason); }\n"
                      "export function ready(value: unknown): value is boolean { return typeof value === 'boolean'; }\n");
    const Args generate{command[0], command[1], base, "--tsconfig_output_location", config,
                        "--front_end_directory", root, "--sources", source};
    execute(generate, gn);
    const auto script = readFile(js);
    const auto dts = readFile(declarations);
    require(script.contains("function(value, precision = 0, extra, ...weights) {") &&
            script.contains("export function guard(value, reason) {") &&
            script.contains("export function ready(value) {") &&
            dts.contains("compute: (value: number, precision?: number, extra?: number, ...weights: number[]) => number;") &&
            dts.contains("guard<T>(value: T, reason?: string): asserts value is NonNullable<T>;") &&
            dts.contains("ready(value: unknown): value is boolean;"),
            "DevTools optional, defaulted, rest, or assertion declarations changed");

    writeFile(source, "export function unsupported(n = createDefault()): number { return n; }\n");
    require(test.capture(generate, gn, true).status != 0 &&
            readFile(js) == script && readFile(declarations) == dts,
            "An uninferable parameter initializer must preserve prior native outputs");
    std::cout << "DevTools optional, defaulted, rest, assertion and predicate signatures passed\n";
}

void devToolsExportedConstants(const TestRun &test, const fs::path &gn)
{
    const std::string platform = "gen/third_party/devtools-frontend/src/front_end/core/platform/";
    const auto action = [&](std::string_view output) {
        return splitCommand(test.output(
                {"ninja", "-t", "commands", "-s", platform + std::string(output)}, gn));
    };
    const auto command = action("StringUtilities.js");
    require(command.size() >= 3 && command == action("DevToolsPath.js") &&
            command == action("UIString.js") &&
            fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-annotated-functions", "DevTools exported constants must invoke Fil-C directly");

    const auto root = test.out / "source";
    const auto base = root / "config/typescript/tsconfig.base.json";
    const auto source = root / "Constants.ts";
    const auto config = test.out / "gen/project-tsconfig.json";
    const auto js = config.parent_path() / "Constants.js";
    const auto declarations = config.parent_path() / "Constants.d.ts";
    fs::create_directories(base.parent_path());
    writeFile(base, R"({"compilerOptions":{"sourceMap":true,"inlineSources":true}})");
    writeFile(source, "export type Count = number;\n"
                      "export const literal = 'text';\n"
                      "export const count = 25 as Count;\n"
                      "export const annotated: number = 31;\n"
                      "export const inferred = 'same' as const;\n");
    const Args generate{command[0], command[1], base, "--tsconfig_output_location", config,
                        "--front_end_directory", root, "--sources", source};
    execute(generate, gn);
    const auto script = readFile(js);
    const auto dts = readFile(declarations);
    require(script.contains("export const literal = 'text';") &&
            script.contains("export const count = 25;") &&
            script.contains("export const annotated = 31;") &&
            script.contains("export const inferred = 'same';") &&
            dts.contains("export declare const literal = 'text';") &&
            dts.contains("export declare const count: Count;") &&
            dts.contains("export declare const annotated: number;") &&
            dts.contains("export declare const inferred = 'same';"),
            "DevTools exported constants changed values or lost declaration types");
    writeFile(source, "export const unsupported = getUnknownType();\n");
    require(test.capture(generate, gn, true).status != 0 &&
            readFile(js) == script && readFile(declarations) == dts,
            "An uninferable DevTools constant must preserve emitted outputs");

    const fs::path textUtils = "gen/third_party/devtools-frontend/src/front_end/models/text_utils";
    const auto textCommand = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", textUtils / "TextUtils.js"}, gn));
    require(textCommand.size() >= 3 && textCommand[0] == command[0] &&
            textCommand[1] == "devtools-annotated-functions",
            "DevTools text utilities must compile with Fil-C");
    execute({"ninja", "-C", gn, textUtils / "text_utils.js"});
    const auto textDeclarations = readFile(gn / textUtils / "TextUtils.d.ts");
    require(textDeclarations.contains("isSpaceChar: (char: string) => boolean;") &&
            textDeclarations.contains("splitStringByRegexes: (text: string, regexes: RegExp[]) =>"),
            "DevTools text utilities must declare both function-valued properties and methods");
    std::cout << "DevTools exported literals, annotations and branded constants passed\n";
}

void devToolsEnumsAndOverloads(const TestRun &test, const fs::path &gn)
{
    const std::string platform = "gen/third_party/devtools-frontend/src/front_end/core/platform/";
    const auto action = [&](std::string_view output) {
        return splitCommand(test.output(
                {"ninja", "-t", "commands", "-s", platform + std::string(output)}, gn));
    };
    const auto command = action("ArrayUtilities.js");
    require(command.size() >= 3 && command == action("KeyboardUtilities.js") &&
            command == action("MimeType.js") &&
            fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-annotated-functions", "DevTools enums and overloads must invoke Fil-C directly");

    const auto root = test.out / "source";
    const auto base = root / "config/typescript/tsconfig.base.json";
    const auto source = root / "Enums.ts";
    const auto config = test.out / "gen/project-tsconfig.json";
    const auto js = config.parent_path() / "Enums.js";
    const auto declarations = config.parent_path() / "Enums.d.ts";
    fs::create_directories(base.parent_path());
    writeFile(base, R"({"compilerOptions":{"sourceMap":true,"inlineSources":true}})");
    writeFile(source, "export const enum Choice { Left = 'left', Right = 'right' }\n"
                      "const enum Index { Zero, One, Ten = 10, Eleven }\n"
                      "export function select(value: string): string;\n"
                      "export function select(value: number): string;\n"
                      "export function select(value: string|number): string {"
                      " return Choice.Left + String(value) + Index.Eleven; }\n"
                      "export const choices = new Set<Choice>([Choice.Left, Choice.Right]);\n");
    const Args generate{command[0], command[1], base, "--tsconfig_output_location", config,
                        "--front_end_directory", root, "--sources", source};
    execute(generate, gn);
    const auto script = readFile(js);
    const auto dts = readFile(declarations);
    require(!script.contains("enum") && !script.contains("Choice.") && !script.contains("Index.") &&
            script.contains("function select(value) { return ('left') + String(value) + (11); }") &&
            script.contains("new Set([('left'), ('right')])") &&
            dts.contains("export declare const enum Choice") && dts.contains("declare const enum Index") &&
            dts.contains("export declare function select(value: string): string;") &&
            dts.contains("export declare function select(value: number): string;") &&
            !dts.contains("select(value: string|number)") &&
            dts.contains("export declare const choices: Set<Choice>;"),
            "DevTools enum inlining, declaration types, or overloads changed");

    for (const std::string_view invalid : {
            "const enum Choice { Left = 'left' }\n"
            "export function select(): string { return Choice.Missing; }\n",
            "export function select(value: string): string;\n"}) {
        writeFile(source, invalid);
        require(test.capture(generate, gn, true).status != 0 &&
                readFile(js) == script && readFile(declarations) == dts,
                "Invalid enum references or incomplete overloads must preserve prior outputs");
    }
    std::cout << "DevTools const-enum inlining, overload declarations, and invalid-input handling passed\n";
}

void devToolsClasses(const TestRun &test, const fs::path &gn)
{
    const std::string platform = "gen/third_party/devtools-frontend/src/front_end/core/platform/";
    const auto action = [&](std::string_view output) {
        return splitCommand(test.output(
                {"ninja", "-t", "commands", "-s", platform + std::string(output)}, gn));
    };
    const auto command = action("MapUtilities.js");
    require(command.size() >= 3 && command == action("TypedArrayUtilities.js") &&
            command == action("UserVisibleError.js") &&
            fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-annotated-functions", "DevTools classes must invoke Fil-C directly");
    const auto aggregate = action("platform-tsconfig.json");
    require(aggregate.size() >= 2 && aggregate[0] == command[0] &&
            aggregate[1] == "devtools-project-config",
            "The platform aggregate must use its native project config");

    const auto root = test.out / "source";
    const auto base = root / "config/typescript/tsconfig.base.json";
    const auto source = root / "Classes.ts";
    const auto config = test.out / "gen/project-tsconfig.json";
    const auto js = config.parent_path() / "Classes.js";
    const auto declarations = config.parent_path() / "Classes.d.ts";
    fs::create_directories(base.parent_path());
    writeFile(base, R"({"compilerOptions":{"sourceMap":true,"inlineSources":true}})");
    writeFile(source, "export interface View<T> { current(): T; }\n"
                      "export class Box<T> extends Error implements View<T> {\n"
                      "  private entry: T;\n  override readonly message: string;\n"
                      "  private delayed!: T;\n"
                      "  constructor(entry: T) { super('box'); this.entry = entry; this.message = 'box'; }\n"
                      "  current(): T { return this.entry; }\n"
                      "}\n"
                      "export class Derived extends Error {\n"
                      "  constructor(private value: number) { super(); }\n"
                      "}\n"
                      "class Hidden implements View<number> {\n"
                      "  #slot: number = 1;\n  current(): number { return this.#slot; }\n"
                      "}\n"
                      "export function makeView(): View<number> { return new Hidden(); }\n");
    const Args generate{command[0], command[1], base, "--tsconfig_output_location", config,
                        "--front_end_directory", root, "--sources", source};
    execute(generate, gn);
    const auto script = readFile(js);
    const auto dts = readFile(declarations);
    require(script.contains("export class Box extends Error") &&
            script.contains("constructor(entry) { super('box');") &&
            script.contains("super(); this.value = value;") &&
            script.contains("#slot = 1;") && script.contains("return this.#slot;") &&
            !script.contains("implements") && !script.contains("override") &&
            dts.contains("export declare class Box<T> extends Error implements View<T>") &&
            dts.contains("private entry;") && dts.contains("readonly message: string;") &&
            dts.contains("private delayed;") && !dts.contains("return this.entry") &&
            dts.contains("constructor(entry: T);") && dts.contains("current(): T;") &&
            dts.contains("private value;") &&
            !dts.contains("class Hidden"),
            "DevTools class declarations or JavaScript fields changed");
    writeFile(source, "export class Unsupported extends Error {"
                      " constructor(private value: number) {"
                      " if (value) { super(); } else { super('missing'); } } }\n");
    require(test.capture(generate, gn, true).status != 0 &&
            readFile(js) == script && readFile(declarations) == dts,
            "A conditional super call must preserve prior native outputs");
    std::cout << "DevTools class fields, interfaces, constructors and private members passed\n";
}

void devToolsColorUtils(const TestRun &test, const fs::path &gn)
{
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s",
            "gen/third_party/devtools-frontend/src/front_end/core/common/ColorUtils.js"}, gn));
    require(command.size() >= 3 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-annotated-functions", "DevTools ColorUtils must invoke Fil-C directly");

    const auto root = test.out / "source";
    const auto base = root / "tsconfig.base.json";
    const auto source = root / "Destructured.ts";
    const auto config = test.out / "gen/project-tsconfig.json";
    const auto js = config.parent_path() / "Destructured.js";
    const auto declarations = config.parent_path() / "Destructured.d.ts";
    fs::create_directories(root);
    writeFile(base, R"({"compilerOptions":{"sourceMap":true,"inlineSources":true}})");
    writeFile(source, "const values: number[] = [2, 5];\n"
                      "values.reverse();\n"
                      "export function select([first, , ...rest]: number[]): {sum: number} {\n"
                      "  return {sum: first + rest.length + values[0]};\n"
                      "}\n");
    const Args generate{command[0], command[1], base, "--tsconfig_output_location", config,
                        "--front_end_directory", root, "--sources", source};
    execute(generate, gn);
    const auto script = readFile(js);
    const auto dts = readFile(declarations);
    require(script.contains("const values = [2, 5];\nvalues.reverse();") &&
            script.contains("export function select([first, , ...rest]) {") &&
            dts == "export declare function select([first, , ...rest]: number[]): {sum: number};\n",
            "ColorUtils parameter bindings, declaration, or module initialization changed");
    writeFile(source, "export function select([first = 1]: number[]): number { return first; }\n");
    require(test.capture(generate, gn, true).status != 0 &&
            readFile(js) == script && readFile(declarations) == dts,
            "Unsupported defaulted array elements must preserve prior native outputs");
    std::cout << "DevTools color utility destructuring and module initialization passed\n";
}

void devToolsCommon(const TestRun &test, const fs::path &gn)
{
    const fs::path common = "gen/third_party/devtools-frontend/src/front_end/core/common";
    const auto colorCommand = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", common / "Color.js"}, gn));
    const auto bundleCommand = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", common / "common.js"}, gn));
    require(colorCommand.size() >= 3 &&
            fs::path(colorCommand[0]).filename() == "qt_filc_header_generators" &&
            colorCommand[1] == "devtools-annotated-functions-with-const-enums" &&
            bundleCommand.size() >= 3 &&
            bundleCommand[0] == colorCommand[0] &&
            bundleCommand[1] == "devtools-namespace-bundle",
            "DevTools core/common must use the Fil-C compiler and namespace bundler");

    execute({"ninja", "-C", gn, common / "common.js"});
    const auto declarations = readFile(gn / common / "Color.d.ts");
    const auto base64 = readFile(gn / common / "Base64.d.ts");
    const auto color = readFile(gn / common / "Color.js");
    const auto bundle = readFile(gn / common / "common.js");
    require(declarations.contains("declare abstract class ShortFormatColorBase implements Color") &&
            !declarations.contains("export declare abstract class ShortFormatColorBase") &&
            declarations.contains("export declare class ShortHex extends ShortFormatColorBase") &&
            declarations.contains("export declare const Nicknames: Map<string, number[]>;") &&
            base64.contains("BASE64_CODES: Uint8Array<ArrayBuffer>"),
            "DevTools common declarations must retain inherited members and constructor types");
    require(color.contains("export const Format") &&
            !color.contains("abstract class ShortFormatColorBase") &&
            bundle.contains(" as Base64,") && bundle.contains(" as Color,") &&
            !bundle.contains("from './Color.js'"),
            "DevTools common must expose its namespaces from the release bundle");
    std::cout << "DevTools common class declarations, enum exports, and release bundle passed\n";
}

void devToolsHost(const TestRun &test, const fs::path &gn)
{
    const fs::path devTools = "gen/third_party/devtools-frontend/src";
    const fs::path host = "front_end/core/host";
    const auto hostCommand = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", devTools / host / "host.js"}, gn));
    const auto moduleCommand = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", devTools / host / "InspectorFrontendHost.js"}, gn));
    require(hostCommand.size() >= 3 && moduleCommand.size() >= 3 &&
            fs::path(hostCommand[0]).filename() == "qt_filc_header_generators" &&
            hostCommand[1] == "devtools-annotated-functions" &&
            moduleCommand[0] == hostCommand[0] &&
            moduleCommand[1] == "devtools-annotated-functions-with-const-enums",
            "DevTools Host must emit the entrypoint and preserve its imported const enums");

    execute({"ninja", "-C", gn, devTools / host / "host.js"});
    execute({hostCommand[0], "devtools-check-grd", gn / devTools / "expected_grd_files.json",
             gn / devTools / "input_grd_files.json", test.out / "host-grd.stamp"}, gn);
    const auto manifest = readFile(gn / devTools / "input_grd_files.json");
    for (const std::string_view module : {"host.js", "AidaClient.js", "InspectorFrontendHost.js",
                                          "InspectorFrontendHostAPI.js", "Platform.js",
                                          "ResourceLoader.js", "UserMetrics.js"}) {
        require(manifest.contains((host / module).generic_string()) &&
                fs::is_regular_file(gn / devTools / host / module),
                "The DevTools resource inventory must include each Host runtime module");
    }

    const auto frontend = readFile(gn / devTools / host / "InspectorFrontendHost.js");
    const auto resourceLoader = readFile(gn / devTools / host / "ResourceLoader.js");
    const auto frontendApi = readFile(gn / devTools / host / "InspectorFrontendHostAPI.d.ts");
    const auto metrics = readFile(gn / devTools / host / "UserMetrics.js");
    require(frontend.contains("from './ResourceLoader.js'") &&
            resourceLoader.contains("from './InspectorFrontendHost.js'") &&
            frontend.contains("export let InspectorFrontendHostInstance") &&
            frontend.contains("function stopEventPropagation(") &&
            !frontend.contains("stopEventPropagation(this,") &&
            frontendApi.contains("readonly [Events.AppendedToURL, 'appendedToURL'") &&
            metrics.contains("'SettingsOpenedFromGear-deprecated'] = 36"),
            "DevTools Host must preserve live imports, typed event tuples and enum names");
    std::cout << "DevTools Host live imports, TypeScript declarations, and resource inventory passed\n";
}

void devToolsVisualLogging(const TestRun &test, const fs::path &gn)
{
    const fs::path devTools = "gen/third_party/devtools-frontend/src";
    const fs::path logging = "front_end/ui/visual_logging";
    const auto entry = devTools / logging / "visual_logging.js";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", entry}, gn));
    require(command.size() >= 3 &&
            fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-annotated-functions",
            "DevTools Visual Logging must emit its ESM entrypoint with Fil-C");

    execute({"ninja", "-C", gn, entry});
    execute({command[0], "devtools-check-grd", gn / devTools / "expected_grd_files.json",
             gn / devTools / "input_grd_files.json", test.out / "visual-logging-grd.stamp"}, gn);
    const auto manifest = readFile(gn / devTools / "input_grd_files.json");
    for (const std::string_view module : {"visual_logging.js", "Debugging.js", "DomState.js",
                                          "KnownContextValues.js", "Loggable.js", "LoggingConfig.js",
                                          "LoggingDriver.js", "LoggingEvents.js", "LoggingState.js",
                                          "NonDomState.js"}) {
        require(manifest.contains((logging / module).generic_string()) &&
                fs::is_regular_file(gn / devTools / logging / module),
                "The DevTools resource inventory must include each Visual Logging module");
    }

    const auto driver = readFile(gn / devTools / logging / "LoggingDriver.js");
    const auto driverTypes = readFile(gn / devTools / logging / "LoggingDriver.d.ts");
    const auto eventTypes = readFile(gn / devTools / logging / "LoggingEvents.d.ts");
    const auto entryTypes = readFile(gn / devTools / logging / "visual_logging.d.ts");
    require(readFile(gn / entry).contains("from './LoggingDriver.js'") &&
            driver.contains("export let clickLogThrottler = noOpThrottler;") &&
            !driver.contains("as unknown as Common.Throttler.Throttler") &&
            driverTypes.contains("export declare let clickLogThrottler: Common.Throttler.Throttler;") &&
            eventTypes.contains("logHover: (throttler: Common.Throttler.Throttler) => (event: Event) => Promise<void>;") &&
            entryTypes.contains("Parameters<typeof LoggingConfig.makeConfigStringBuilder> extends [unknown, ...infer Rest]"),
            "Visual Logging must preserve live exports, callback return types and bound parameters");
    std::cout << "DevTools Visual Logging live exports, declarations, and resource inventory passed\n";
}

void devToolsModuleEntrypoint(const TestRun &test, const fs::path &gn, const std::string &output)
{
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", output}, gn));
    require(command.size() >= 3 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-module-entrypoint", "DevTools module entrypoint must invoke Fil-C directly");

    const auto root = test.out / "source";
    const auto base = root / "tsconfig.base.json";
    const auto source = root / "entry.prebundle.ts";
    const auto config = test.out / "gen/project-tsconfig.json";
    const auto js = config.parent_path() / "entry.prebundle.js";
    const auto declarations = config.parent_path() / "entry.prebundle.d.ts";
    const auto map = config.parent_path() / "entry.prebundle.js.map";
    fs::create_directories(root);
    writeFile(base, R"({"compilerOptions":{"sourceMap":true,"inlineSources":true}})");
    const std::string entry = "// Modules in their original evaluation order\n"
                              "export * from './constants.js';\n"
                              "export * as Values from './values.js';\n"
                              "import Default from './default.js';\n"
                              "import * as Namespace from './namespace.js';\n"
                              "export {Default, Namespace as Module};\n"
                              "export {assert} from './assertion.js';\n";
    writeFile(source, entry);
    const Args generate{command[0], command[1], base, "--tsconfig_output_location", config,
                        "--front_end_directory", root, "--sources", source};
    execute(generate, gn);
    const auto script = readFile(js);
    const auto sourceMap = readFile(map);
    require(script == entry + "//# sourceMappingURL=entry.prebundle.js.map\n" &&
            readFile(declarations) == entry &&
            sourceMap.contains(R"("sources":["../source/entry.prebundle.ts"])") &&
            sourceMap.contains(R"("mappings":"AAAA;)"),
            "Static entrypoint imports, declarations, or source maps changed");
    for (const std::string_view invalid : {
            "import type {OnlyType} from './types.js';\nexport {OnlyType};\n",
            "import * as Namespace from './namespace.js';\nexport {Missing};\n",
            "export {type OnlyType} from './types.js';\n",
            "export type * from './types.js';\n",
            "export * as Duplicate from './one.js';\nexport * as Duplicate from './two.js';\n",
            "export default 1;\n"}) {
        writeFile(source, invalid);
        require(test.capture(generate, gn, true).status != 0 &&
                readFile(js) == script && readFile(declarations) == entry && readFile(map) == sourceMap,
                "Unsupported entrypoints must preserve the native artifacts");
    }
    std::cout << "DevTools static module imports, re-exports, and source mappings passed\n";
}

void devToolsLeafBundle(const TestRun &test, const fs::path &gn, const std::string &target)
{
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 5 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-leaf-bundle" && command.back() == target,
            "DevTools leaf bundle must invoke Fil-C directly");

    const auto root = test.out / "source files";
    const auto source = root / "entry.prebundle.js";
    const auto module = root / "package/leaf module.js";
    const auto output = test.out / "generated files/result file.js";
    auto map = output;
    map += ".map";
    fs::create_directories(module.parent_path());
    writeFile(source, "import Formatter from './package/leaf module.js';\n"
                      "export {Formatter as PublicFormatter};\n");
    const std::string original = "// Copyright fixture\nconst formatter = 42;\n"
                                 "const internal = 17;\n"
                                 "export {formatter as default, internal};\n"
                                 "/*! package licence */\n";
    writeFile(module, original);
    const Args generate{command[0], command[1], source, module, output};
    execute(generate, gn);
    const auto script = readFile(output);
    const auto sourceMap = readFile(map);
    require(script == "// Copyright fixture\nconst formatter = 42;\nconst internal = 17;\n"
                      "export {formatter as PublicFormatter};\n/*! package licence */\n"
                      "//# sourceMappingURL=result%20file.js.map\n" &&
            sourceMap.contains("../source files/package/leaf module.js") &&
            sourceMap.contains("sourcesContent"),
            "Native leaf bundle lost its public binding, source map, or package licence");
    const auto outputTime = fs::last_write_time(output);
    const auto mapTime = fs::last_write_time(map);
    execute(generate, gn);
    require(fs::last_write_time(output) == outputTime && fs::last_write_time(map) == mapTime,
            "Unchanged leaf bundle outputs must keep their timestamps");
    for (const std::string_view invalid : {
            "const formatter = 42; export {formatter};\n",
            "import './another.js'; const formatter = 42; export {formatter as default};\n",
            "const formatter = import('./another.js'); export {formatter as default};\n",
            "const formatter = import.meta.url; export {formatter as default};\n"}) {
        writeFile(module, invalid);
        require(test.capture(generate, gn, true).status != 0 && readFile(output) == script &&
                readFile(map) == sourceMap,
                "An invalid leaf module must preserve both bundle artifacts");
    }
    writeFile(module, original);
    writeFile(source, "import Formatter from './wrong.js'; export {Formatter};\n");
    require(test.capture(generate, gn, true).status != 0 && readFile(output) == script &&
            readFile(map) == sourceMap, "An entrypoint importing another file must fail");
    writeFile(source, "import Formatter from './package/leaf module.js';\n"
                      "export {Formatter as PublicFormatter};\n");
    writeFile(module, "const makeFormatter = () => 42;\n"
                      "const __qtFilcDefault = 'existing';\n"
                      "export default makeFormatter()\n");
    execute(generate, gn);
    const auto callBundle = readFile(output);
    require(callBundle.contains("const __qtFilcDefault = 'existing';") &&
            callBundle.contains("const __qtFilcDefault_ = makeFormatter();") &&
            callBundle.contains("export {__qtFilcDefault_ as PublicFormatter};") &&
            !callBundle.contains("export default"),
            "Default calls must run once and link to a fresh private binding");
    std::cout << "DevTools leaf bundle exports, default calls, maps, and failure handling passed\n";
}

void devToolsPlatformBundle(const TestRun &test, const fs::path &gn)
{
    const std::string target = "gen/third_party/devtools-frontend/src/front_end/core/platform/platform.js";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 20 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-namespace-bundle" && command[3] == target,
            "DevTools platform bundle must invoke Fil-C with all 16 modules");

    const auto root = test.out / "platform sources";
    const auto source = root / "entry.prebundle.js";
    const auto first = root / "first.js";
    const auto second = root / "second.js";
    const auto output = root / "entry.js";
    const auto map = root / "entry.js.map";
    fs::create_directories(root);
    writeFile(source, "import * as First from './first.js';\n"
                      "import * as Second from './second.js';\n"
                      "export {step as advance} from './first.js';\n"
                      "export {First, Second as Empty};\n");
    const std::string module = "let value = 0;\nexport function step() { return ++value; }\n"
                               "export const marker = 42;\n//# sourceMappingURL=first.js.map\n";
    writeFile(first, module);
    writeFile(second, "export {};\n");
    writeFile(root / "first.js.map", R"({"version":3,"sources":["first.ts"],"names":[],"mappings":"AAAA;AACA"})");
    writeFile(root / "second.js.map", R"({"version":3,"sources":["second.ts"],"names":[],"mappings":"AAAA"})");
    const Args generate{command[0], command[1], source, output, second, first};
    execute(generate, gn);
    const auto script = readFile(output);
    const auto sourceMap = readFile(map);
    require(script.contains("       function step()") && script.contains("       const marker") &&
            script.contains(" as First") && script.contains(" as Empty") &&
            script.contains(" as advance") && !script.contains("first.js.map") &&
            script.ends_with("//# sourceMappingURL=entry.js.map\n") &&
            sourceMap.contains(R"("sections":[)") &&
            sourceMap.contains(R"("mappings":"AAAA;AACA")") &&
            sourceMap.find("first.ts") < sourceMap.find("second.ts"),
            "Platform namespace linking, source-map order, or mapped columns changed");
    const auto timestamp = fs::last_write_time(output);
    execute(generate, gn);
    require(fs::last_write_time(output) == timestamp, "A repeat bundle changed its timestamp");
    for (const std::string_view invalid : {
            "let value = 0; export function wrong() { return value; }\n",
            "import './second.js'; export function step() { return 1; }\n",
            "export function step() { return 1; } step = () => 2;\n"}) {
        writeFile(first, invalid);
        require(test.capture(generate, gn, true).status != 0 && readFile(output) == script &&
                readFile(map) == sourceMap,
                "A bad direct export or dependent module must preserve bundle outputs");
    }
    writeFile(first, module);
    writeFile(root / "first.js.map", R"({"version":2})");
    require(test.capture(generate, gn, true).status != 0 && readFile(output) == script &&
            readFile(map) == sourceMap, "An invalid input source map must preserve both bundle artifacts");
    std::cout << "DevTools platform namespaces, aliases, indexed source maps, and failure handling passed\n";
}

void devToolsI18n(const TestRun &test, const fs::path &gn)
{
    const std::string path = "gen/third_party/devtools-frontend/src/front_end/third_party/i18n/";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", path + "i18n-impl.js"}, gn));
    require(command.size() >= 3 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-annotated-functions" &&
            command == splitCommand(test.output({"ninja", "-t", "commands", "-s",
                                                  path + "localized-string-set.js"}, gn)),
            "DevTools i18n sources must invoke Fil-C directly");
    const auto root = test.out / "source";
    const auto base = root / "tsconfig.base.json";
    const auto source = root / "Locale.ts";
    const auto config = test.out / "gen/project-tsconfig.json";
    const auto js = config.parent_path() / "Locale.js";
    const auto declarations = config.parent_path() / "Locale.d.ts";
    fs::create_directories(root);
    writeFile(base, R"({"compilerOptions":{"sourceMap":true,"inlineSources":true}})");
    writeFile(source, "import {mode} from './values.js';\n"
                      "import * as Formatting from './format.js';\n"
                      "export class Locale {\n"
                      "  readonly resolved;\n"
                      "  constructor(private label: string, resolved: string) {\n"
                      "    this.resolved = resolved;\n"
                      "  }\n"
                      "  show(): string { return Formatting.display(mode, this.label); }\n"
                      "}\n");
    const Args generate{command[0], command[1], base, "--tsconfig_output_location", config,
                        "--front_end_directory", root, "--sources", source};
    execute(generate, gn);
    const auto script = readFile(js);
    const auto dts = readFile(declarations);
    require(script.contains("import {mode} from './values.js';") &&
            script.contains("import * as Formatting from './format.js';") &&
            script.contains("class Locale { label;") && script.contains("this.label = label;") &&
            !script.contains("private") && !script.contains("readonly") &&
            dts.contains("import {mode} from './values.js';") && dts.contains("private label;") &&
            dts.contains("readonly resolved: string;") &&
            dts.contains("constructor(label: string, resolved: string);"),
            "The i18n import, parameter property or inferred field declaration changed");
    writeFile(source, "export class Unknown { readonly value; constructor() { this.value = make(); } }\n");
    require(test.capture(generate, gn, true).status != 0 && readFile(js) == script &&
            readFile(declarations) == dts, "An uninferable class field must preserve emitted files");
    std::cout << "DevTools i18n imports, constructor properties and inferred fields passed\n";
}

void devToolsImageBundle(const TestRun &test, const fs::path &gn)
{
    const std::string target = "gen/third_party/devtools-frontend/src/front_end/Images/Images.js";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() > 4 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-image-bundle" && command[3] == target,
            "DevTools image bundle must invoke Fil-C directly");
    const auto root = test.out / "image package";
    const auto prebundle = root / "Images.prebundle.js";
    const auto output = root / "Images.js";
    const auto first = root / "src/arrow.svg";
    const auto second = root / "src/mark image.svg";
    fs::create_directories(first.parent_path());
    const std::string svg = R"(<svg xmlns="http://www.w3.org/2000/svg"><path d="M1 2"/></svg>)";
    const std::string source = "const a = new URL('./src/arrow.svg', import.meta.url);\n"
                               "const b = new URL('./src/mark image.svg', import.meta.url);\n"
                               "const c = new URL('./theme.png', import.meta.url);\n";
    writeFile(first, svg);
    writeFile(second, svg + "\n");
    writeFile(prebundle, source);
    const Args generate{command[0], command[1], prebundle, output, first, second};
    execute(generate, gn);
    const auto script = readFile(output);
    require(script == "const a = new URL('./arrow.svg', import.meta.url);\n"
                      "const b = new URL('./mark image.svg', import.meta.url);\n"
                      "const c = new URL('./theme.png', import.meta.url);\n" &&
            readFile(root / "arrow.svg") == svg && readFile(root / "mark image.svg") == svg + "\n",
            "The image bundle must rewrite staged URLs and preserve the SVG bytes");
    const auto timestamp = fs::last_write_time(output);
    execute(generate, gn);
    require(fs::last_write_time(output) == timestamp, "A repeat image bundle changed its timestamp");
    writeFile(first, svg + "\n");
    writeFile(prebundle, source + "const d = new URL('./src/missing.svg', import.meta.url);\n");
    require(test.capture(generate, gn, true).status != 0 && readFile(output) == script &&
            readFile(root / "arrow.svg") == svg,
            "An unlisted image URL must preserve all previous outputs");
    writeFile(prebundle, source + "const d = new URL('./src/arrow.svg', import.meta.url);\n");
    require(test.capture(generate, gn, true).status != 0 && readFile(output) == script &&
            readFile(root / "arrow.svg") == svg,
            "A duplicate staged reference must preserve all previous outputs");
    std::cout << "DevTools image paths, SVG bytes, incremental output and invalid inventories passed\n";
}

void devToolsLitBundle(const TestRun &test, const fs::path &gn)
{
    const std::string target = "gen/third_party/devtools-frontend/src/front_end/third_party/lit/lit.js";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 9 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-namespace-bundle" && command[3] == target,
            "DevTools Lit bundle must invoke Fil-C with all five modules");
    const auto root = test.out / "source files";
    const auto source = root / "entry.prebundle.js";
    const auto first = root / "lib/first.js";
    const auto second = root / "lib/second.js";
    const auto output = root / "entry.js";
    const auto outputMap = root / "entry.js.map";
    fs::create_directories(first.parent_path());
    writeFile(source, "export * from './lib/first.js';\n"
                      "import * as Second from './lib/second.js';\n"
                      "export {Second};\n");
    writeFile(first, "let outer = 42;\n"
                     "const hidden = 1;\n"
                     "async function shadow() { let outer = 2; outer++; await outer; }\n"
                     "export {outer as Public, hidden as default};\n");
    writeFile(second, "const message = 'lit';\nexport {message as Contents};\n");
    writeFile(root / "lib/first.js.map",
              R"({"version":3,"sourceRoot":"../original","sources":["first.ts","https://example.invalid/s.ts"],"names":[],"mappings":"AAAA"})");
    writeFile(root / "lib/second.js.map",
              R"({"version":3,"sources":["../original/second.ts"],"names":[],"mappings":"AAAA"})");
    const Args generate{command[0], command[1], source, output, second, first};
    execute(generate, gn);
    const auto script = readFile(output);
    const auto map = readFile(outputMap);
    require(script.contains("async function shadow() { let outer = 2; outer++; await outer; }") &&
            script.contains("\"Public\", () => outer") &&
            script.contains("\"Contents\", () => message") &&
            script.contains(" as Public,") && script.contains(" as Second,") &&
            !script.contains(" as default,") &&
            map.contains(R"("sources":["original/first.ts","https://example.invalid/s.ts"])") &&
            map.contains(R"("sources":["original/second.ts"])"),
            "Lit wildcard bindings or source-map paths changed");
    writeFile(first, "let outer = 42;\nfunction step() { outer++; }\nexport {outer as Public};\n");
    require(test.capture(generate, gn, true).status != 0 && readFile(output) == script &&
            readFile(outputMap) == map, "Mutable wildcard bindings must preserve the previous bundle");
    writeFile(first, "await Promise.resolve();\nconst outer = 42;\nexport {outer as Public};\n");
    require(test.capture(generate, gn, true).status != 0 && readFile(output) == script &&
            readFile(outputMap) == map, "A top-level await cannot be moved into the bundle's function");
    std::cout << "DevTools Lit wildcard exports, scoped bindings and rebased maps passed\n";
}

void devToolsStylesheetBundle(const TestRun &test, const fs::path &gn)
{
    const std::string target = "gen/third_party/devtools-frontend/src/front_end/ui/components/input/input.js";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 6 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-stylesheet-bundle" && command[3] == target,
            "DevTools input bundle must invoke Fil-C with both stylesheet modules");
    const auto root = test.out / "source files";
    const auto source = root / "entry.prebundle.js";
    const auto first = root / "checkbox.css.js";
    const auto second = root / "text input.css.js";
    const auto output = root / "entry.js";
    const auto outputMap = root / "entry.js.map";
    fs::create_directories(root);
    writeFile(source, "import checkbox from './checkbox.css.js';\n"
                      "import text from './text input.css.js';\n"
                      "export {checkbox, text as textInput};\n");
    writeFile(first, "/* Input licence */\n"
                     "export default `input{color:blue}\n"
                     "/*# sourceURL=${import.meta.resolve('./checkbox.css')} */`;\n");
    writeFile(second, "export default `input{padding:1px}\n"
                      "/*# sourceURL=${import.meta.resolve('./text input.css')} */`;\n");
    const Args generate{command[0], command[1], source, output, second, first};
    execute(generate, gn);
    const auto script = readFile(output);
    const auto map = readFile(outputMap);
    require(script.contains("/* Input licence */") &&
            script.contains("input{color:blue}") && script.contains("input{padding:1px}") &&
            script.contains("import.meta.resolve('./text input.css')") &&
            script.contains(" as checkbox,") && script.contains(" as textInput,") &&
            !script.contains("export default") &&
            map.contains(R"("sources":["checkbox.css.js"])") &&
            map.contains(R"("sources":["text input.css.js"])") &&
            map.find("checkbox.css.js") < map.find("text input.css.js"),
            "The stylesheet bundle lost a declaration, relative CSS URL or source map");
    for (const std::string_view invalid : {
            "export default `input{} ${import.meta.url}`;\n",
            "export default `input{} ${import.meta.resolve('../unrelated.css')}`;\n"}) {
        writeFile(first, invalid);
        require(test.capture(generate, gn, true).status != 0 && readFile(output) == script &&
                readFile(outputMap) == map, "An unrelated stylesheet expression must preserve both outputs");
    }
    std::cout << "DevTools stylesheet import aliases, CSS URLs and generated maps passed\n";
}

void devToolsI18nBundle(const TestRun &test, const fs::path &gn)
{
    const std::string target = "gen/third_party/devtools-frontend/src/front_end/third_party/i18n/i18n.js";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 6 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-namespace-bundle" && command[3] == target,
            "DevTools i18n release bundle must invoke Fil-C");
    const auto root = test.out / "modules/i18n";
    const auto source = root / "entry.prebundle.js";
    const auto first = root / "first.js";
    const auto second = root / "second.js";
    const auto output = root / "entry.js";
    const auto outputMap = root / "entry.js.map";
    fs::create_directories(root);
    writeFile(source, "import * as First from './first.js';\n"
                      "import * as Second from './second.js';\n"
                      "export {First, Second};\n");
    writeFile(first, "import {lookup as message} from './second.js';\n"
                     "export const translation = message();\n");
    const std::string secondSource = "import * as Intl from '../formatter/formatter.js';\n"
                                     "export function lookup() { return Intl.get(); }\n";
    writeFile(second, secondSource);
    for (const auto &module : {first, second}) {
        auto map = module;
        map += ".map";
        const auto original = module.stem().string() + ".ts";
        writeFile(map, "{\"version\":3,\"sources\":[\"" + original + "\"],\"mappings\":\"AAAA\"}");
    }
    const Args generate{command[0], command[1], source, output, first, second};
    execute(generate, gn);
    const auto script = readFile(output);
    const auto map = readFile(outputMap);
    require(script.starts_with("import * as ") && script.contains("../formatter/formatter.js") &&
            script.contains("const message = ") && script.contains("[\"lookup\"];") &&
            script.contains("const Intl = ") && !script.contains("from './second.js'") &&
            script.find("function lookup(") < script.find("const translation = message()") &&
            map.find("second.ts") < map.find("first.ts"),
            "The i18n bundle lost a link, module evaluation order or matching source-map order");
    for (const std::string_view invalid : {
            "import * as Cycle from './first.js';\nexport function lookup() { return Cycle; }\n",
            "export function lookup() {}\nlookup = () => 3;\n",
            "import * as Missing from './missing.js';\nexport function lookup() { return Missing; }\n"}) {
        writeFile(second, invalid);
        require(test.capture(generate, gn, true).status != 0 && readFile(output) == script &&
                readFile(outputMap) == map, "An invalid i18n dependency must preserve both outputs");
    }
    std::cout << "DevTools i18n local links, external imports, module order and invalid graphs passed\n";
}

void devToolsStandaloneBundle(const TestRun &test, const fs::path &gn)
{
    const std::string target = "gen/third_party/devtools-frontend/src/front_end/"
                               "entrypoints/formatter_worker/FormatterActions.js";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 4 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-standalone-bundle" && command[3] == target,
            "DevTools formatter actions must be packaged directly by Fil-C");
    const auto root = test.out / "source files";
    const auto source = root / "entry.prebundle.js";
    const auto sourceMap = root / "entry.prebundle.js.map";
    const auto output = root / "result file.js";
    const auto outputMap = root / "result file.js.map";
    fs::create_directories(root);
    const std::string code = "// Entry point licence\nexport const value = 42;\n";
    const std::string link = "//# sourceMappingURL=entry.prebundle.js.map\n";
    const std::string map =
            R"({"version":3,"file":"entry.prebundle.js","sources":["entry.ts"],"sourcesContent":["const value: number = 42"],"mappings":"AAAA;AACA"})";
    writeFile(source, code + link);
    writeFile(sourceMap, map);
    const Args generate{command[0], command[1], source, output};
    execute(generate, gn);
    const auto oldScript = readFile(output);
    const auto oldMap = readFile(outputMap);
    require(oldScript == code + "//# sourceMappingURL=result%20file.js.map\n" &&
            oldMap == replace(map, "entry.prebundle.js", "result file.js"),
            "The standalone bundle changed emitted code or source positions");
    for (const std::string_view invalid : {
            "import './relative.js';\nexport const value = 42;\n",
            "export {value} from './relative.js';\n",
            "export const value = import.meta.url;\n"}) {
        writeFile(source, std::string(invalid) + link);
        require(test.capture(generate, gn, true).status != 0 && readFile(output) == oldScript &&
                readFile(outputMap) == oldMap, "A dependent entrypoint must preserve previous outputs");
    }
    writeFile(source, code + link);
    writeFile(sourceMap, R"({"version":2})");
    require(test.capture(generate, gn, true).status != 0 && readFile(output) == oldScript &&
            readFile(outputMap) == oldMap, "An invalid standalone map must preserve previous outputs");
    std::cout << "DevTools standalone module bytes and source-map relocation passed\n";
}

void devToolsRenderCoordinator(const TestRun &test, const fs::path &gn)
{
    const std::string stem = "gen/third_party/devtools-frontend/src/front_end/ui/components/"
                             "render_coordinator/render_coordinator";
    const auto action = [&](std::string_view suffix) {
        return splitCommand(test.output({"ninja", "-t", "commands", "-s", stem + std::string(suffix)}, gn));
    };
    const auto command = action(".prebundle.js");
    const auto bundle = action(".js");
    require(command.size() >= 3 && bundle.size() == 4 && bundle[0] == command[0] &&
            fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-annotated-functions" && bundle[1] == "devtools-standalone-bundle",
            "DevTools render coordinator must compile and package directly with Fil-C");
    const auto root = test.out / "source";
    const auto base = root / "tsconfig.base.json";
    const auto source = root / "Render.ts";
    const auto config = test.out / "gen/project-tsconfig.json";
    const auto js = config.parent_path() / "Render.js";
    const auto declarations = config.parent_path() / "Render.d.ts";
    fs::create_directories(root);
    writeFile(base, R"({"compilerOptions":{"sourceMap":true,"inlineSources":true}})");
    writeFile(source, "let pending: number = 0;\n"
                      "export class Frame extends Event { static readonly eventName = 'frame'; }\n"
                      "export async function schedule(value: string): Promise<string>;\n"
                      "export async function schedule(value: number): Promise<string>;\n"
                      "export async function schedule(value: string | number): Promise<string> {\n"
                      "  pending++;\n  return await Promise.resolve(String(value));\n}\n");
    const Args generate{command[0], command[1], base, "--tsconfig_output_location", config,
                        "--front_end_directory", root, "--sources", source};
    execute(generate, gn);
    const auto script = readFile(js);
    const auto dts = readFile(declarations);
    require(script.contains("let pending = 0;") &&
            script.contains("export async function schedule(value)") &&
            script.contains("await Promise.resolve(String(value))") &&
            script.contains("eventName = 'frame';") && !script.contains("readonly") &&
            dts.contains("static readonly eventName = 'frame';") &&
            dts.contains("export declare function schedule(value: string): Promise<string>;") &&
            dts.contains("export declare function schedule(value: number): Promise<string>;") &&
            !dts.contains("async") && !dts.contains("pending"),
            "Render coordinator fields, local mutable state or async overloads changed");
    writeFile(source, "export class Unknown { static readonly eventName = discover(); }\n");
    require(test.capture(generate, gn, true).status != 0 && readFile(js) == script &&
            readFile(declarations) == dts, "An unsupported field initializer must preserve both outputs");
    std::cout << "DevTools render coordinator static literals, mutable state and async overloads passed\n";
}

void devToolsDomExtension(const TestRun &test, const fs::path &gn)
{
    const std::string directory = "gen/third_party/devtools-frontend/src/front_end/core/dom_extension/";
    const auto action = [&](std::string_view output) {
        return splitCommand(test.output(
                {"ninja", "-t", "commands", "-s", directory + std::string(output)}, gn));
    };
    const auto compile = action("DOMExtension.js");
    const auto prebundle = action("dom_extension.prebundle.js");
    const auto bundle = action("dom_extension.js");
    require(compile.size() >= 3 && prebundle.size() >= 3 && bundle.size() == 5 &&
            fs::path(compile[0]).filename() == "qt_filc_header_generators" &&
            compile[0] == prebundle[0] && compile[0] == bundle[0] &&
            compile[1] == "devtools-annotated-functions" &&
            prebundle[1] == "devtools-module-entrypoint" && bundle[1] == "devtools-namespace-bundle",
            "DevTools DOM extension must compile and package directly with Fil-C");
    const auto root = test.out / "source files";
    const auto base = root / "tsconfig.base.json";
    const auto entry = root / "entry.prebundle.ts";
    const auto entryJs = root / "entry.prebundle.js";
    const auto module = root / "extend.js";
    const auto output = root / "entry.js";
    const auto outputMap = root / "entry.js.map";
    fs::create_directories(root);
    const std::string wrapper = "import './extend.js';\nimport * as Extension from './extend.js';\n"
                                "export {Extension};\n";
    writeFile(base, R"({"compilerOptions":{"sourceMap":true,"inlineSources":true}})");
    writeFile(entry, wrapper);
    execute({prebundle[0], prebundle[1], base, "--tsconfig_output_location", root / "config.json",
             "--front_end_directory", root, "--sources", entry}, gn);
    require(readFile(root / "entry.prebundle.d.ts") == wrapper && readFile(entryJs).starts_with(wrapper),
            "The static emitter changed the bare import or its namespace alias");
    const std::string initialization = "globalThis.fixtureBoot += 1;";
    writeFile(module, initialization + "\nexport {};\n");
    writeFile(root / "extend.js.map", R"({"version":3,"sources":["extend.ts"],"mappings":"AAAA"})");
    const Args generate{bundle[0], bundle[1], entryJs, output, module};
    execute(generate, gn);
    const auto script = readFile(output);
    const auto map = readFile(outputMap);
    const auto occurrence = script.find(initialization);
    require(occurrence != std::string::npos && occurrence == script.rfind(initialization) &&
            script.contains(" as Extension,") && !script.contains("import './extend.js'") &&
            map.contains("\"extend.ts\""), "The DOM extension must initialize once and retain its namespace");
    writeFile(entryJs, "import './missing.js';\n" + wrapper);
    require(test.capture(generate, gn, true).status != 0 && readFile(output) == script &&
            readFile(outputMap) == map, "A missing side-effect import must preserve previous outputs");
    std::cout << "DevTools DOM extension side-effect imports evaluate once with their namespace\n";
}

void devToolsPrebuiltPackage(const TestRun &test, const fs::path &gn, const std::string &target)
{
    const auto name = fs::path(target).filename();
    const bool generateMap = name == "legacy-javascript.js" || name == "client-variations.js";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    const std::size_t outputArgument = generateMap ? 4 : 3;
    require(command.size() == outputArgument + 2 &&
            fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-namespace-bundle" && command[outputArgument] == target &&
            (!generateMap || command[2] == "--generate-source-maps"),
            "The DevTools package must invoke the native namespace bundler");
    const auto root = test.out / "package source";
    const auto entry = root / "entry.prebundle.js";
    const auto module = root / "lib/package.js";
    const auto inputMap = root / "lib/package.js.map";
    const auto output = root / "entry.js";
    const auto outputMap = root / "entry.js.map";
    fs::create_directories(module.parent_path());
    writeFile(entry, "import * as Package from './lib/package.js';\nexport {Package};\n");
    writeFile(module, "/* Package licence */\nconst item = 42;\nexport {item as value};\n");
    if (!generateMap) {
        writeFile(inputMap, R"({"version":3,"file":"package.js","sources":["../package.ts"],"sourcesContent":["original input"],"mappings":"AAAA"})");
    }
    Args produce{command[0], command[1]};
    if (generateMap)
        produce.emplace_back("--generate-source-maps");
    produce.insert(produce.end(), {entry, output, module});
    execute(produce, gn);
    const auto script = readFile(output);
    const auto map = readFile(outputMap);
    require(script.contains("/* Package licence */") && script.contains("\"value\", () => item") &&
            script.contains(" as Package,") &&
            map.contains(generateMap ? R"("sources":["lib/package.js"])" : R"("sources":["package.ts"])") &&
            map.contains(generateMap ? "Package licence" : "original input"),
            "The packaged namespace or its mapped source was lost");
    writeFile(module, "import './missing.js';\nexport {};\n");
    require(test.capture(produce, gn, true).status != 0 && readFile(output) == script &&
            readFile(outputMap) == map, "An unresolved prebuilt package must preserve its previous outputs");
    std::cout << "DevTools prebuilt namespace and source map passed\n";
}

void devToolsRuntimeEnums(const TestRun &test, const fs::path &gn, const std::string &target)
{
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() >= 3 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-annotated-functions", "The DevTools library must compile with Fil-C");
    const auto root = test.out / "source";
    const auto base = root / "tsconfig.base.json";
    const auto input = root / "State.ts";
    const auto config = test.out / "gen/project-tsconfig.json";
    const auto js = config.parent_path() / "State.js";
    const auto declarations = config.parent_path() / "State.d.ts";
    fs::create_directories(root);
    writeFile(base, R"({"compilerOptions":{"sourceMap":true,"inlineSources":true}})");
    writeFile(input, "export enum Count { Zero, Four = 4, Five }\n"
                     "export enum Mode { On = 'on', Off = 'off' }\n"
                     "export const enum CompileTime { Action = 'build' }\n"
                     "export class State {}\n"
                     "export const instance = new State();\n"
                     "export const config = { name: 'original', enabled: () => Boolean(instance) };\n"
                     "export const table = { title: 'read only' } as const;\n"
                     "export function action(): string { return CompileTime.Action; }\n");
    const Args generate{command[0], command[1], base, "--tsconfig_output_location", config,
                        "--front_end_directory", root, "--sources", input};
    execute(generate, gn);
    const auto script = readFile(js);
    const auto dts = readFile(declarations);
    require(script.contains("export var Count;") &&
            script.contains("Count[Count[\"Zero\"] = 0] = \"Zero\";") &&
            script.contains("Count[Count[\"Five\"] = 5] = \"Five\";") &&
            script.contains("Mode[\"On\"] = 'on';") &&
            !script.contains("Mode[Mode[") && !script.contains("CompileTime") &&
            script.contains("return ('build');") &&
            dts.contains("export declare enum Count") &&
            dts.contains("export declare const enum CompileTime") &&
            dts.contains("instance: State;") && dts.contains("name: string;") &&
            dts.contains("readonly title: 'read only';") &&
            dts.contains("enabled: () => boolean;"),
            "Runtime enum mappings, const enum erasure, or inferred declarations changed");
    writeFile(input, "export enum Count { Value = compute() }\n");
    require(test.capture(generate, gn, true).status != 0 && readFile(js) == script &&
            readFile(declarations) == dts, "An unsupported enum value must preserve the previous outputs");
    std::cout << "DevTools numeric and string enums, constructor types, and object declarations passed\n";
}

void devToolsRuntimeBundle(const TestRun &test, const fs::path &gn)
{
    const std::string target = "gen/third_party/devtools-frontend/src/front_end/core/root/root.js";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 5 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-namespace-bundle" && command[3] == target,
            "The DevTools root release bundle must invoke Fil-C directly");

    const auto root = test.out / "front_end/core/root";
    const auto entry = root / "entry.prebundle.js";
    const auto module = root / "runtime.js";
    const auto nested = root / "lib/runtime.js";
    const auto output = root / "entry.js";
    const auto outputMap = root / "entry.js.map";
    fs::create_directories(nested.parent_path());
    const std::string source = "export var Mode;\n"
                               "(function (Mode) { Mode[Mode['On'] = 1] = 'On'; })(Mode || (Mode = {}));\n"
                               "export function load(path) { return import(path); }\n";
    const std::string sourceMap = R"({"version":3,"sources":["runtime.ts"],"mappings":"AAAA;AACA;AACA"})";
    const std::string wrapper = "import * as Runtime from './runtime.js';\nexport {Runtime};\n";
    writeFile(entry, wrapper);
    writeFile(module, source);
    writeFile(root / "runtime.js.map", sourceMap);
    const Args generate{command[0], command[1], entry, output, module};
    execute(generate, gn);
    const auto script = readFile(output);
    const auto map = readFile(outputMap);
    require(script.contains("       var Mode;") && script.contains(R"(["Mode", () => Mode])") &&
            script.contains("return import(path);") && script.contains(" as Runtime,") &&
            map.contains(R"("mappings":"AAAA;AACA;AACA")"),
            "The namespace must expose the runtime enum and keep the mapped import expression");
    const auto unchanged = [&] { return readFile(output) == script && readFile(outputMap) == map; };
    for (const std::string_view invalid : {
            "export function load() { return import('./fixed.js'); }\n",
            "export const url = import.meta.url;\n"}) {
        writeFile(module, invalid);
        require(test.capture(generate, gn, true).status != 0 && unchanged(),
                "A statically specified import or module URL must preserve both bundle outputs");
    }
    writeFile(entry, "import * as Runtime from './lib/runtime.js';\nexport {Runtime};\n");
    writeFile(nested, source);
    writeFile(nested.parent_path() / "runtime.js.map", sourceMap);
    require(test.capture({command[0], command[1], entry, output, nested}, gn, true).status != 0 && unchanged(),
            "Moving a computed import to a different directory must fail");
    const auto nestedEntry = nested.parent_path() / entry.filename();
    writeFile(nestedEntry, wrapper);
    require(test.capture({command[0], command[1], nestedEntry, output, nested}, gn, true).status != 0 && unchanged(),
            "A nested entrypoint must use the output directory to check module relocation");
    writeFile(entry, "export {Mode} from './runtime.js';\n");
    writeFile(module, source);
    require(test.capture(generate, gn, true).status != 0 && unchanged(),
            "A reassigned variable must fail as a direct snapshot re-export");
    std::cout << "DevTools runtime bundle exports, computed imports and source maps passed\n";
}

void devToolsWebVitalsBundle(const TestRun &test, const fs::path &gn)
{
    const std::string target =
            "gen/third_party/devtools-frontend/src/front_end/third_party/web-vitals/web-vitals.js";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() > 10 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-namespace-bundle" && command[2] == "--generate-source-maps" &&
            command[4] == target, "The Web Vitals release bundle must invoke Fil-C directly");

    const auto root = test.out / "vitals source";
    const auto entry = root / "entry.prebundle.js";
    const auto output = root / "entry.js";
    const auto outputMap = root / "entry.js.map";
    const auto dir = root / "lib";
    const auto index = dir / "index.js";
    const auto barrel = dir / "barrel.js";
    const auto left = dir / "left.js";
    const auto right = dir / "right.js";
    const auto sample = dir / "sample.js";
    fs::create_directories(dir);
    writeFile(entry, "export * from './lib/index.js';\n"
                     "export * as Attribution from './lib/left.js';\n"
                     "export {mean as direct} from './lib/sample.js';\n");
    writeFile(index, "export * from './barrel.js';\nexport * from './left.js';\n"
                     "export {selected} from './right.js';\n");
    writeFile(barrel, "export * from './left.js';\nexport * from './right.js';\n");
    writeFile(left, "export {mean as shared} from './sample.js';\n"
                    "export const conflict = 1, selected = 3, exclusive = 5;\n");
    writeFile(right, "export {alsoMean as shared} from './sample.js';\n"
                     "export const conflict = 2, selected = 4;\n");
    writeFile(sample, "const average = () => 42; export {average as mean, average as alsoMean};\n");
    const Args generate{command[0], command[1], command[2], entry, output, index, barrel, left, right, sample};
    execute(generate, gn);
    const auto script = readFile(output);
    const auto map = readFile(outputMap);
    require(script.contains(" as shared,") && script.contains(" as selected,") &&
            script.contains(" as exclusive,") && !script.contains(" as conflict,") &&
            script.contains(" as Attribution,") && script.contains(" as direct,") &&
            map.find("lib/sample.js") < map.find("lib/left.js") &&
            map.find("lib/right.js") < map.find("lib/index.js"),
            "The bundle lost a stable re-export, exported an ambiguous name, or changed evaluation order");
    const auto unchanged = [&] { return readFile(output) == script && readFile(outputMap) == map; };
    for (const std::string_view invalid : {
            "export * from './index.js';\n",
            "export {missing} from './sample.js';\n",
            "export * from './missing.js';\n"}) {
        writeFile(right, invalid);
        require(test.capture(generate, gn, true).status != 0 && unchanged(),
                "A cyclic or unresolved re-export must preserve both output files");
    }
    std::cout << "DevTools Web Vitals re-export resolution, ordering and source maps passed\n";
}

void devToolsAcornDeclarations(const TestRun &test, const fs::path &gn, const std::string &target)
{
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() >= 3 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-annotated-functions",
            "The Acorn entrypoint must compile with the native declaration emitter");

    const auto root = test.out / "source";
    const auto input = root / "Adapter.ts";
    const auto base = root / "tsconfig.base.json";
    const auto config = test.out / "gen/project-tsconfig.json";
    const auto js = config.parent_path() / "Adapter.js";
    const auto dts = config.parent_path() / "Adapter.d.ts";
    fs::create_directories(root);
    writeFile(base, R"({"compilerOptions":{"sourceMap":true,"inlineSources":true}})");
    const std::string source =
            "import * as Library from './lib.mjs';\n"
            "import type * as Types from './types.js';\n"
            "export {Types as API};\n"
            "export {type Input, Token as RuntimeToken, type Position, Parser} from './lib.mjs';\n"
            "export {type Entry} from './types.js';\n"
            "export const Imported = Library.Parser;\n"
            "export const parse = Library.Parser.parse.bind(Library.Parser);\n";
    writeFile(input, source);
    const Args generate{command[0], command[1], base, "--tsconfig_output_location", config,
                        "--front_end_directory", root, "--sources", input};
    execute(generate, gn);
    const auto script = readFile(js);
    const auto declarations = readFile(dts);
    require(script.contains("import * as Library from './lib.mjs';") &&
            script.contains("export {Token as RuntimeToken, Parser} from './lib.mjs';") &&
            script.contains("Library.Parser.parse.bind(Library.Parser)") &&
            !script.contains("./types.js") && !script.contains("type Input") && !script.contains("type Position") &&
            declarations.contains("import type * as Types from './types.js';") &&
            declarations.contains("export {Types as API};") &&
            declarations.contains("type Input, Token as RuntimeToken, type Position, Parser") &&
            declarations.contains("export {type Entry} from './types.js';") &&
            declarations.contains("Imported: typeof Library.Parser;") &&
            declarations.contains("parse: OmitThisParameter<typeof Library.Parser.parse>;"),
            "The declaration emitter changed the runtime exports or lost an Acorn type");
    writeFile(input, source + "export const invalid = Library.Parser.parse.bind(Library.Other);\n");
    require(test.capture(generate, gn, true).status != 0 && readFile(js) == script &&
            readFile(dts) == declarations, "An unrecognized bound receiver must preserve both outputs");
    std::cout << "DevTools Acorn type and runtime re-exports, namespace types and bound methods passed\n";
}

void devToolsAcornBundle(const TestRun &test, const fs::path &gn)
{
    const std::string target =
            "gen/third_party/devtools-frontend/src/front_end/third_party/acorn/acorn.js";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 6 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-namespace-bundle" && command[3] == target &&
            command[2] == command[5] && fs::path(command[4]).extension() == ".mjs",
            "The Acorn release must bundle its implementation entrypoint and staged ESM");

    const auto root = test.out / "acorn source";
    const auto entry = root / "entry.prebundle.js";
    const auto module = root / "lib/vendor.mjs";
    const auto output = root / "entry.js";
    const auto outputMap = root / "entry.js.map";
    fs::create_directories(module.parent_path());
    const std::string source = "import * as Vendor from './lib/vendor.mjs';\n"
                               "export {Parser as VendorParser} from './lib/vendor.mjs';\n"
                               "export const Parser = Vendor.Parser;\n";
    writeFile(entry, source);
    writeFile(module, "export class Parser {}\n");
    writeFile(root / "entry.prebundle.js.map",
              R"({"version":3,"sources":["entry.ts"],"mappings":"AAAA;AACA;AACA"})");
    writeFile(module.parent_path() / "vendor.mjs.map",
              R"({"version":3,"sources":["../upstream/parser.js"],"mappings":"AAAA"})");
    const Args generate{command[0], command[1], entry, output, module, entry};
    execute(generate, gn);
    const auto script = readFile(output);
    const auto map = readFile(outputMap);
    require(script.contains("       class Parser") && script.contains("const Parser = Vendor.Parser;") &&
            script.contains(" as Parser,") && script.contains(" as VendorParser,") &&
            !script.contains("from './lib/vendor.mjs'") &&
            map.find("upstream/parser.js") < map.find("entry.ts"),
            "The release must include both mapped modules and expose both parser bindings");
    const auto unchanged = [&] { return readFile(output) == script && readFile(outputMap) == map; };
    require(test.capture({command[0], command[1], entry, output, module, entry, entry}, gn, true).status != 0 &&
            unchanged(), "A duplicate implementation entrypoint must preserve both bundle outputs");
    writeFile(entry, source + "export {Missing} from './lib/vendor.mjs';\n");
    require(test.capture(generate, gn, true).status != 0 && unchanged(),
            "An unresolved re-export must preserve both release outputs");
    std::cout << "DevTools Acorn implementation entrypoint and indexed source maps passed\n";
}

void devToolsSourceMapScopes(const TestRun &test, const fs::path &gn)
{
    const fs::path base = "gen/third_party/devtools-frontend/src/front_end/third_party/"
                          "source-map-scopes-codec";
    const auto package = base / "package/src";
    const auto output = package / "mod.js";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", output}, gn));
    require(command.size() >= 3 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-annotated-functions-with-const-enums",
            "The source-map scopes package must compile with Fil-C and preserve imported const enums");
    const auto codec = readFile(gn / package / "codec.js");
    const auto decode = readFile(gn / package / "decode/decode.js");
    const auto builder = readFile(gn / package / "builder/builder.js");
    const auto vlq = readFile(gn / package / "vlq.js");
    require(codec.contains(R"(Tag["ORIGINAL_SCOPE_START"] = 1)") &&
            codec.contains(R"(EncodedTag["ORIGINAL_SCOPE_START"] = "B")") &&
            decode.contains("export const DecodeMode") && decode.contains("Tag.ORIGINAL_SCOPE_START") &&
            builder.contains("this.#scopeStack.at(-1).children.push(scope)") &&
            vlq.contains("for (let index = 0; index < BASE64_CHARS.length; ++index)"),
            "The compiled scopes modules must retain enum exports and erase non-null operators");
    require(readFile(gn / package / "decode/decode.d.ts").contains("export declare const enum DecodeMode") &&
            readFile(gn / package / "builder/builder.js.map").contains("builder.ts") &&
            readFile(gn / package / "scopes.d.ts").contains("interface ScopeInfo"),
            "The compiled scopes modules must provide public declarations and nested source maps");
    std::cout << "DevTools source-map scopes compilation, enum imports, and declarations passed\n";
}

void devToolsCodeHighlighter(const TestRun &test, const fs::path &gn)
{
    const fs::path base = "gen/third_party/devtools-frontend/src/front_end/ui/components/code_highlighter";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s",
                                                    base / "CodeHighlighter.js"}, gn));
    require(command.size() >= 3 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-annotated-functions",
            "The DevTools code highlighter must compile with the Fil-C TypeScript emitter");
    const auto highlighter = readFile(gn / base / "CodeHighlighter.js");
    const auto declarations = readFile(gn / base / "CodeHighlighter.d.ts");
    require(highlighter.contains("this.code = code; this.tree = tree;") &&
            !highlighter.contains("readonly code") && !highlighter.contains("readonly tree") &&
            declarations.contains("readonly code: string;") &&
            declarations.contains("readonly tree: CodeMirror.Tree;") &&
            declarations.contains("constructor(code: string, tree: CodeMirror.Tree);"),
            "The highlighter must initialize public readonly fields and declare their types");

    const auto source = test.out / "Properties.ts";
    const auto baseConfig = test.out / "tsconfig.base.json";
    const auto config = test.out / "gen/props-tsconfig.json";
    writeFile(baseConfig, R"({"compilerOptions":{"sourceMap":true,"inlineSources":true}})");
    writeFile(source, "export class Properties {\n"
                      "  constructor(readonly publicValue: number, protected readonly count: number,\n"
                      "              private secret: string) {}\n"
                      "}\n");
    execute({command[0], command[1], baseConfig, "--tsconfig_output_location", config,
             "--front_end_directory", source.parent_path(), "--sources", source}, gn);
    const auto fixture = readFile(config.parent_path() / "Properties.d.ts");
    require(fixture.contains("readonly publicValue: number;") &&
            fixture.contains("protected readonly count: number;") &&
            fixture.contains("private secret;") &&
            fixture.contains("constructor(publicValue: number, count: number, secret: string);"),
            "Constructor properties must preserve their public, protected, and private declarations");
    std::cout << "DevTools code highlighter and readonly constructor properties passed\n";
}

void devToolsCodeHighlighterBundle(const TestRun &test, const fs::path &gn)
{
    const fs::path base = "gen/third_party/devtools-frontend/src/front_end/ui/components/code_highlighter";
    const auto target = base / "code_highlighter.js";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 6 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-namespace-bundle" &&
            fs::path(command[4]).filename() == "CodeHighlighter.js" &&
            fs::path(command[5]).filename() == "codeHighlighter.css.js",
            "The DevTools highlighter release must link its code and stylesheet with Fil-C");
    const auto code = readFile(gn / target);
    const auto map = readFile(gn / base / "code_highlighter.js.map");
    require(code.contains(R"(from "../../../third_party/codemirror.next/codemirror.next.js")") &&
            code.contains("import.meta.resolve('./codeHighlighter.css')") &&
            code.contains(" as codeHighlighterStyles") && code.contains(" as CodeHighlighter") &&
            map.contains("CodeHighlighter.ts") && map.contains("codeHighlighter.css.js"),
            "The release must retain the external parser and preserve both bundle source maps");
    std::cout << "DevTools CodeHighlighter release code, stylesheet, and source maps passed\n";
}

void devToolsUiLit(const TestRun &test, const fs::path &gn)
{
    const fs::path base = "gen/third_party/devtools-frontend/src/front_end/ui/lit";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s",
                                                    base / "i18n-template.js"}, gn));
    require(command.size() >= 3 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-annotated-functions" &&
            command == splitCommand(test.output({"ninja", "-t", "commands", "-s",
                                                  base / "strip-whitespace.js"}, gn)),
            "The DevTools Lit UI helpers must compile with the Fil-C TypeScript emitter");
    const auto prebundle = base / "lit.prebundle.js";
    const auto entry = fs::exists(gn / prebundle) ? prebundle : base / "lit.js";
    const auto entryCommand = splitCommand(test.output({"ninja", "-t", "commands", "-s", entry}, gn));
    require(entryCommand.size() >= 3 && entryCommand[0] == command[0] && entryCommand[1] == command[1],
            "The Lit UI entrypoint must use the Fil-C emitter for mixed runtime and type exports");
    const auto exports = readFile(gn / entry);
    const auto declarations = readFile(gn / entry.parent_path() / (entry.stem().string() + ".d.ts"));
    const auto strip = readFile(gn / base / "strip-whitespace.js");
    require(exports.contains("from '../../third_party/lit/lit.js'") && exports.contains("i18nTemplate,") &&
            !exports.contains("type PropertyValues") && !strip.contains(" as string[]") &&
            declarations.contains("type PropertyValues") && declarations.contains("type LitTemplate") &&
            strip.contains("const templates = new WeakMap();") &&
            readFile(gn / base / "i18n-template.js.map").contains("i18n-template.ts"),
            "Lit type exports must remain in declarations and both helpers must emit runtime code");
    std::cout << "DevTools Lit UI helpers, mixed exports, and source maps passed\n";
}

void devToolsUiLitBundle(const TestRun &test, const fs::path &gn)
{
    const fs::path base = "gen/third_party/devtools-frontend/src/front_end/ui/lit";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", base / "lit.js"}, gn));
    require(command.size() == 6 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-namespace-bundle",
            "The DevTools Lit UI release must link with Fil-C");
    const auto actual = readFile(gn / base / "lit.js");
    const auto actualMap = readFile(gn / base / "lit.js.map");
    require(actual.contains(R"(export {LitElement} from "../../third_party/lit/lit.js";)") &&
            actual.contains(" as i18nTemplate") && actual.contains(" as html") &&
            actualMap.contains("i18n-template.ts") && actualMap.contains("strip-whitespace.ts"),
            "The Lit release must re-export the public library and map both local helpers");

    const auto root = test.out / "ui";
    const auto entry = root / "entry.js";
    const auto output = root / "release.js";
    const auto outputMap = root / "release.js.map";
    const auto local = root / "local.js";
    fs::create_directories(root);
    writeFile(local, "import * as second from '../external/second/second.js';\n"
                     "export const local = second.other;\n"
                     "export const liveEpoch = 99;\n");
    writeFile(root / "local.js.map", R"({"version":3,"sources":["local.ts"],"mappings":"AAAA"})");
    writeFile(entry, "export {epoch as liveEpoch, advance} from '../external/first/first.js';\n"
                     "export * from './local.js';\n"
                     "export {other} from '../external/second/second.js';\n");
    const Args link{command[0], command[1], entry, output, local};
    execute(link, gn);
    const auto code = readFile(output);
    const auto map = readFile(outputMap);
    const auto first = code.find(R"(from "../external/first/first.js")");
    const auto second = code.find(R"(from "../external/second/second.js")");
    require(first < second && second != code.npos &&
            code.contains(R"(export {epoch as liveEpoch} from "../external/first/first.js";)") &&
            code.find(" as liveEpoch") == code.rfind(" as liveEpoch") && map.contains("local.ts"),
            "External aliases must preserve live ESM exports and take precedence over local wildcards");
    writeFile(entry, "export {unsafe} from './missing.js';\nexport * from './local.js';\n");
    require(test.capture(link, gn, true).status != 0 && readFile(output) == code && readFile(outputMap) == map,
            "An unresolved local re-export must preserve the previous bundle and source map");
    std::cout << "DevTools Lit UI package, live re-exports, and helper source maps passed\n";
}

void devToolsCoreI18nDeclarations(const TestRun &test, const fs::path &gn)
{
    const std::string directory = "gen/third_party/devtools-frontend/src/front_end/core/i18n/";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s",
                                                    directory + "i18nImpl.js"}, gn));
    require(command.size() >= 3 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-annotated-functions" &&
            command == splitCommand(test.output({"ninja", "-t", "commands", "-s",
                                                  directory + "time-utilities.js"}, gn)),
            "The core i18n library must compile with the native declaration emitter");

    const auto root = test.out / "locale sources";
    const auto input = root / "Locale.ts";
    const auto base = root / "tsconfig.base.json";
    const auto config = test.out / "gen/project-tsconfig.json";
    const auto js = config.parent_path() / "Locale.js";
    const auto dts = config.parent_path() / "Locale.d.ts";
    fs::create_directories(root);
    writeFile(base, R"({"compilerOptions":{"sourceMap":true,"inlineSources":true}})");
    const std::string source =
            "import {type Options, format as render, type Locale as Config} from './format.js';\n"
            "import {type Only} from './types.js';\n"
            "import type * as Platform from './platform.js';\n"
            "export function get(location = self.location.toString()): string { return location; }\n"
            "export function show(location = self.location.toString(), options: Options): string {\n"
            "  return render(location, options);\n"
            "}\n"
            "export function label(raw: string): Platform.UIString.LocalizedString {\n"
            "  return raw as\n"
            "      Platform.UIString.LocalizedString;\n"
            "}\n"
            "export function flag(value: Options): boolean {\n"
            "  return (value as Platform.UIString.Proof.Nested).flag;\n"
            "}\n";
    writeFile(input, source);
    const Args generate{command[0], command[1], base, "--tsconfig_output_location", config,
                        "--front_end_directory", root, "--sources", input};
    execute(generate, gn);
    const auto script = readFile(js);
    const auto declarations = readFile(dts);
    require(script.contains("import {format as render} from './format.js';") &&
            !script.contains("type Options") && !script.contains("./types.js") &&
            script.contains("get(location = self.location.toString())") &&
            script.contains("show(location = self.location.toString(), options)") &&
            declarations.contains("type Options, format as render, type Locale as Config") &&
            declarations.contains("import {type Only} from './types.js';") &&
            declarations.contains("get(location?: string): string;") &&
            declarations.contains("show(location: (string) | undefined, options: Options): string;"),
            "The core i18n emitter changed the mixed import or inferred location default");
    require(script.contains("return raw;") && script.contains("return (value).flag;") &&
            !script.contains(".LocalizedString") &&
            declarations.contains("label(raw: string): Platform.UIString.LocalizedString;"),
            "Qualified assertions must erase the type while preserving parenthesized property access");
    writeFile(input, source +
            "export function unknown(location = custom.location.toString()): string { return location; }\n");
    require(test.capture(generate, gn, true).status != 0 && readFile(js) == script &&
            readFile(dts) == declarations, "An unknown default must preserve both emitted files");
    std::cout << "DevTools core i18n mixed imports and location defaults passed\n";
}

void devToolsCoreI18nBundle(const TestRun &test, const fs::path &gn)
{
    const std::string directory = "gen/third_party/devtools-frontend/src/front_end/core/i18n/";
    const auto target = directory + "i18n.js";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 10 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-namespace-bundle" && command[3] == target &&
            std::ranges::find(command, directory + "locales.js") != command.end(),
            "The core i18n release must bundle its generated locale data with Fil-C");
    const auto generator = splitCommand(test.output({"ninja", "-t", "commands", "-s",
                                                      directory + "locales.js.map"}, gn));
    require(generator.size() > 8 && generator[0] == command[0] &&
            generator[1] == "devtools-locales" && generator[2] == "--source-map",
            "The native locale generator must supply the source map used by the release");

    const auto root = test.out / "locale release";
    const auto entry = root / "entry.prebundle.js";
    const auto module = root / "impl space.js";
    const auto data = root / "locales.js";
    const auto output = root / "entry.js";
    const auto outputMap = root / "entry.js.map";
    fs::create_directories(root);
    writeFile(entry, "import * as Localized from './impl space.js';\nexport {Localized};\n");
    const std::string source = "import {pattern} from './locales.js';\n"
                               "export const fetchUrl = new URL(pattern, import.meta.url).href;\n";
    writeFile(module, source);
    writeFile(data, "export const pattern = '?lang=en';\n");
    writeFile(root / "impl space.js.map", R"({"version":3,"sources":["impl.ts"],"mappings":"AAAA;AACA"})");
    writeFile(root / "locales.js.map", R"({"version":3,"sources":["locales.js"],"mappings":"AAAA"})");
    const Args generate{command[0], command[1], entry, output, module, data};
    execute(generate, gn);
    const auto script = readFile(output);
    const auto map = readFile(outputMap);
    require(script.contains(R"(new globalThis.URL("./impl%20space.js", import.meta.url).href)") &&
            script.contains("new URL(pattern, __") && script.contains(" as Localized,") &&
            !script.contains("new URL(pattern, import.meta.url)") &&
            map.find("locales.js") < map.find("impl.ts") &&
            map.contains(R"("mappings":"AAAA;AACA")"),
            "The release must preserve the original module URL and both indexed source maps");
    const auto unchanged = [&] { return readFile(output) == script && readFile(outputMap) == map; };
    writeFile(module, source + "export const bad = import.meta.resolve('sample');\n");
    require(test.capture(generate, gn, true).status != 0 && unchanged(),
            "Unsupported module metadata must preserve both release outputs");
    std::cout << "DevTools core i18n release links, module URLs and source maps passed\n";
}

void devToolsCollectStrings(const TestRun &test, const fs::path &gn)
{
    const std::string target =
            "gen/third_party/devtools-frontend/src/front_end/core/i18n/locales/generated/en-US.json";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() >= 6 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-collect-strings",
            "The DevTools English catalogue must be collected with Fil-C");

    const auto root = test.out / "front end";
    const auto input = root / "core/Inspector.ts";
    const auto buildFile = input.parent_path() / "BUILD.gn";
    const auto out = test.out / "locales";
    const auto english = out / "en-US.json";
    const auto pseudo = out / "en-XL.json";
    const auto depfile = out / "collected-ui-strings.d";
    fs::create_directories(input.parent_path());
    fs::create_directories(root / "third_party");
    const std::string source = R"TS(const UIStrings = {
  /**
   * @description Message with a runtime count
   * @example{2} count
   */
  open: 'Open ' + '`file` {count}',
  /** @description Link to the guide */
  guide: 'Read [guide](https://example.test/)',
  /** @description List count */
  items: `{items, plural,
    =1 {One item} other {# items}
  }`,
  /** @description Decoded string escape */
  escaped: 'Caf\u00e9',
} as const;
)TS";
    writeFile(input, source);
    writeFile(buildFile, "# changes to this inventory trigger recollection\n");
    writeFile(root / "third_party/ignored.ts", source);
    writeFile(input.parent_path() / "skip.test.ts", source);
    const Args collect{command[0], command[1], "--input-directories", root,
                       "--output-directory", out, "--include-en-xl"};
    execute(collect, gn);
    const auto original = readFile(english);
    const auto accented = readFile(pseudo);
    const auto dependencies = readFile(depfile);
    require(original.contains("\"core/Inspector.ts | open\"") &&
            original.contains(R"("message": "Open file {count}")") &&
            original.contains("Read [guide](https://example.test/)") &&
            original.contains("Café") &&
            original.contains(R"({items, plural,\n    =1 {One item} other {# items}\n  })") &&
            !original.contains("ignored.ts") && !original.contains("skip.test.ts"),
            "Collection must decode strings, bake placeholders, and skip excluded sources");
    require(accented.contains("O\xcc\x82p\xcc\x81" "e\xcc\x82n\xcc\x81 file {count}") &&
            accented.contains("](https://example.test/)") &&
            accented.contains(R"({items, plural,\n    =1 {Ôńê)") &&
            accented.contains("other {# "),
            "Pseudo-localization must accent visible letters and retain message syntax");
    require(dependencies.contains("/core/Inspector.ts") && dependencies.contains("/core/BUILD.gn") &&
            !dependencies.contains("ignored.ts") && !dependencies.contains("skip.test.ts"),
            "The catalogue depfile must track source and GN changes");
    const auto stamp = fs::last_write_time(english) - std::chrono::hours(24);
    fs::last_write_time(english, stamp);
    execute(collect, gn);
    require(fs::last_write_time(english) == stamp, "An unchanged catalogue was rewritten");
    auto invalid = source;
    invalid.replace(invalid.find("{2} count"), std::string_view("{2} count").size(), "{2} other");
    writeFile(input, invalid);
    require(test.capture(collect, gn, true).status != 0 && readFile(english) == original &&
            readFile(pseudo) == accented && readFile(depfile) == dependencies,
            "A bad ICU example must preserve both catalogues and the depfile");
    std::cout << "DevTools English collection, pseudo-localization and dependencies passed\n";
}

void devToolsMinifyJson(const TestRun &test, const fs::path &gn)
{
    const std::string frontend = "gen/third_party/devtools-frontend/src/front_end/";
    const std::string locales = frontend + "core/i18n/locales";
    const std::string css = frontend + "third_party/vscode.web-custom-data";
    const auto localize = splitCommand(test.output({"ninja", "-t", "commands", "-s", locales + "/fr.json"}, gn));
    const auto styles = splitCommand(test.output({"ninja", "-t", "commands", "-s", css + "/browsers.css-data.json"}, gn));
    require(localize.size() > 4 && styles.size() == 4 &&
            fs::path(localize[0]).filename() == "qt_filc_header_generators" &&
            localize[0] == styles[0] && localize[1] == "devtools-minify-json" &&
            styles[1] == localize[1] && localize[2] == locales && styles[2] == css,
            "The DevTools locale and CSS JSON rules must invoke Fil-C directly");
    require(std::ranges::find(localize, locales + "/generated/en-US.json") != localize.end(),
            "The locale action must receive the generated English catalogue");

    const auto input = test.out / "input files/café.json";
    const auto second = test.out / "stylesheet.json";
    const auto dest = test.out / "generated files";
    const auto output = dest / input.filename();
    const Args minify{styles[0], styles[1], dest, input, second};
    fs::create_directory(input.parent_path());
    writeFile(input, R"({ "message": "c\u0061fé / \"x\"", "parts": [true, null, {"value": "\u0007"}] })");
    writeFile(second, " [ {\"version\": 1.1}, false ]\r\n");
    execute(minify, gn);
    const std::string expected = R"({"message":"café / \"x\"","parts":[true,null,{"value":"\u0007"}]})";
    require(readFile(output) == expected &&
            readFile(dest / second.filename()) == R"([{"version":1.1},false])",
            "Minification must preserve JSON values and use each input's basename");
    const auto stamp = fs::last_write_time(output) - std::chrono::hours(24);
    fs::last_write_time(output, stamp);
    execute(minify, gn);
    require(fs::last_write_time(output) == stamp, "Unchanged JSON was rewritten");
    writeFile(input, "null");
    writeFile(second, std::string("[]\0bad", 6));
    const auto failure = test.capture(minify, gn, true);
    require(failure.status != 0 && failure.text.contains(second.filename().string()) &&
            readFile(output) == expected && fs::last_write_time(output) == stamp,
            "An invalid input must be diagnosed without replacing an existing output");
    std::cout << "DevTools locale and CSS JSON dispatch, compact output, and incremental writes passed\n";
}

void devToolsAssets(const TestRun &test, const fs::path &gn)
{
    const std::string frontend = "gen/third_party/devtools-frontend/src/front_end/";
    const auto action = [&](std::string_view file, std::string_view verb) {
        const auto command = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", frontend + std::string(file)}, gn));
        require(command.size() >= 3 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
                command[1] == verb, "DevTools asset metadata must be generated directly by Fil-C");
        return command;
    };
    const auto images = action("Images/Images.prebundle.js", "devtools-image-css");
    const auto locales = action("core/i18n/locales.js", "devtools-locales");
    const auto timeline = action("panels/timeline/EasterEgg.js", "devtools-easter-egg");

    const auto output = test.out / "asset metadata";
    const Args imageArgs{images[0], images[1], "1735689599", output, "image-metadata",
                         "badge.dark.png", "src/3d-center.svg"};
    execute(imageArgs, gn);
    const auto imageModule = output / "Images.prebundle.js";
    const auto imageData = readFile(imageModule);
    const auto png = imageData.find(R"(style.setProperty('--image-file-badge.dark', 'url(\"' + new URL('./badge.dark.png', import.meta.url).toString() + '\")');)");
    const auto svg = imageData.find(R"(style.setProperty('--image-file-3d-center', 'url(\"' + new URL('./src/3d-center.svg', import.meta.url).toString() + '\")');)");
    require(imageData.starts_with("\n// Copyright 2024. ") && png != imageData.npos && svg > png &&
            svg != imageData.npos && imageData.ends_with("document.adoptedStyleSheets, sheet];\n"),
            "Image CSS variables must retain order, URLs and the UTC copyright year");
    require(readFile(output / "image-metadata-tsconfig.json") ==
            "{\n  \"compilerOptions\": {\n      \"composite\": true\n  },\n  \"files\": [\n      \"Images.js\"\n  ]\n}\n",
            "Image TypeScript configuration must reference the bundle");
    const auto stamp = fs::last_write_time(imageModule) - std::chrono::hours(24);
    fs::last_write_time(imageModule, stamp);
    execute(imageArgs, gn);
    require(fs::last_write_time(imageModule) == stamp, "Unchanged image metadata was rewritten");
    const auto invalid = test.capture({images[0], images[1], "bad-date", output, "image-metadata"}, gn, true);
    require(invalid.status != 0 && readFile(imageModule) == imageData &&
            fs::last_write_time(imageModule) == stamp, "An invalid build timestamp must leave image metadata intact");

    const Args localeArgs{locales[0], locales[1], "--target-gen-dir", output, "--remote-locales",
                          "fr", "pt-PT", "--bundled-locales", "en-US", "en-XL", "--default-locale",
                          "en-US", "--remote-fetch-pattern", "@HOST@/@VERSION@/@LOCALE@.json",
                          "--local-fetch-pattern", "./locales/@LOCALE@.json"};
    execute(localeArgs, gn);
    require(readFile(output / "locales.js") ==
            "\nexport const LOCALES = [\n  'fr',\n  'pt-PT',\n  'en-US',\n  'en-XL',\n];\n\n"
            "export const BUNDLED_LOCALES = [\n  'en-US',\n  'en-XL',\n];\n\n"
            "export const DEFAULT_LOCALE = 'en-US';\n\n"
            "export const REMOTE_FETCH_PATTERN = '@HOST@/@VERSION@/@LOCALE@.json';\n\n"
            "export const LOCAL_FETCH_PATTERN = './locales/@LOCALE@.json';\n",
            "Remote and bundled locales must retain their order, default and fetch patterns");

    const auto egg = output / "EasterEgg.js";
    execute({timeline[0], timeline[1], output}, gn);
    require(readFile(egg) == "export const SHOULD_SHOW_EASTER_EGG = false;",
            "Unbranded DevTools must disable the timeline Easter egg");
    execute({timeline[0], timeline[1], output, "--should-enable"}, gn);
    require(readFile(egg) == "export const SHOULD_SHOW_EASTER_EGG = true;",
            "Branded DevTools must enable the timeline Easter egg");
    std::cout << "DevTools image, locale and timeline metadata and incremental writes passed\n";
}

void devToolsCss(const TestRun &test, const fs::path &gn)
{
    const std::string frontend = "gen/third_party/devtools-frontend/src/front_end/";
    const auto module = frontend + "entrypoints/inspector_main/nodeIcon.css.js";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", module}, gn));
    require(command.size() == 8 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "devtools-css", "DevTools CSS wrappers must use the Fil-C generator");
    const auto config = frontend + "entrypoints/inspector_main/css_files-tsconfig.json";
    const auto rule = test.output({"ninja", "-t", "query", config}, gn);
    require(rule.contains("nodeIcon.css") && !rule.contains("cssnano"),
            "Ninja must track the stylesheet inputs and generated TypeScript config");

    const auto source = test.out / "style inputs";
    const auto output = test.out / "style outputs";
    const auto debug = test.out / "debug outputs";
    fs::create_directories(source / "nested");
    const auto css = source / "nested/icon.css";
    const std::string fixture = R"css(/* formatting comment */
/*! keep license */
.host    .icon {
  --empty:  ;
  width: calc(10px + 1px);
  background: u\72 l(icons/a/*path/asset.svg);
  content: "/* quoted */ ${tag} \31 0";
}
.a/**/.b { opacity: 0; }
)css";
    writeFile(css, fixture);
    writeFile(source / "extra.css", ".extra { color: red; }\n");
    const auto wrapped = output / "nested/icon.css.js";
    const Args generate{command[0], command[1], "1735689600", "false",
                        "styles", source, output, "nested/icon.css,extra.css"};
    execute(generate, gn);
    const auto compact = readFile(wrapped);
    require(compact.starts_with("// Copyright 2025.") && !compact.contains("formatting comment") &&
            compact.contains("/*! keep license */") && compact.contains(".host .icon") &&
            compact.contains("--empty: ;") && compact.contains("calc(10px + 1px)") &&
            compact.contains(R"(u\\72 l(icons/a/*path/asset.svg))") &&
            compact.contains(R"("/* quoted */ \${tag} \\31 0")") && compact.contains(".a/**/.b") &&
            compact.ends_with("/*# sourceURL=${import.meta.resolve('./nested/icon.css')} */`;"),
            "Release CSS must compact formatting and preserve CSS and module boundaries");
    require(readFile(output / "styles-tsconfig.json") ==
            "{\n    \"compilerOptions\": {\n        \"composite\": true,\n        \"outDir\": \".\"\n"
            "    },\n    \"files\": [\n        \"nested/icon.css.js\",\n        \"extra.css.js\"\n    ]\n}\n",
            "The TypeScript config must reference each output in build order");
    execute({command[0], command[1], "1735689600", "true", "styles", source, debug, "nested/icon.css"}, gn);
    require(readFile(debug / "nested/icon.css.js").contains("/* formatting comment */\n"
            "/*! keep license */\n.host    .icon {\n  --empty:  ;"), "Debug CSS must retain the original layout");

    const auto stamp = fs::last_write_time(wrapped) - std::chrono::hours(24);
    fs::last_write_time(wrapped, stamp);
    execute(generate, gn);
    require(fs::last_write_time(wrapped) == stamp, "An unchanged CSS module was rewritten");
    writeFile(css, ".different { color: blue; }\n");
    fs::remove(source / "extra.css");
    const auto failure = test.capture(generate, gn, true);
    require(failure.status != 0 && failure.text.contains("extra.css") &&
            readFile(wrapped) == compact && fs::last_write_time(wrapped) == stamp,
            "A missing stylesheet must be reported before replacing generated modules");
    std::cout << "DevTools CSS wrapping, minification, TypeScript inputs and incremental writes passed\n";
}

void webUiCss(const TestRun &test, const fs::path &gn)
{
    const std::string target = "gen/chrome/browser/resources/app_settings/preprocessed/app.css.ts";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() >= 8 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "webui-css-wrapper", "WebUI stylesheets must use the Fil-C wrapper generator");

    const auto input = test.out / "source CSS";
    const auto output = test.out / "wrapped CSS";
    fs::create_directories(input / "nested");
    writeFile(input / "nested/foo_style.css", "/* #css_wrapper_metadata_start\r\n"
            " * #type=style\r\n * #scheme=relative\r\n * #import=./some_vars.css.js\r\n"
            " * #include=shared-style\r\n * #css_wrapper_metadata_end */\r\n.old { color: red; }\r\n");
    writeFile(input / "nested/foo_style_lit.css", "/* #css_wrapper_metadata_start\n"
            " * #type=style-lit\n * #import=./shared_style.css.js\n * #import=./some_vars.css.js\n"
            " * #include=shared-style\n * #css_wrapper_metadata_end */\n"
            "\n/* formatting comment */\n.new  .child { color: blue; }\n");
    writeFile(input / "vars.css", "/* #css_wrapper_metadata_start\n"
            " * #type=vars-lit\n * #css_wrapper_metadata_end */\n:root { --value: 2; }\n");
    const Args wrap{command[0], command[1], "--in_folder", input, "--out_folder", output,
                    "--in_files", "nested/foo_style.css", "nested/foo_style_lit.css", "vars.css"};
    execute(wrap, gn);
    const auto file = output / "nested/foo_style.css.ts";
    const auto polymer = readFile(file);
    const auto lit = readFile(output / "nested/foo_style_lit.css.ts");
    const auto vars = readFile(output / "vars.css.ts");
    require(polymer == R"web(import {html} from '//resources/polymer/v3_0/polymer/polymer_bundled.min.js';
import './some_vars.css.js';

const styleMod = document.createElement('dom-module');
styleMod.appendChild(html`
  <template>
    <style include="shared-style">

/* formatting comment */
.new  .child { color: blue; }
    </style>
  </template>
`.content);
styleMod.register('foo-style');)web", "The Polymer wrapper must reuse the paired Lit CSS but keep its own metadata");
    require(lit.starts_with("import {css, CSSResultGroup} from 'chrome://resources/lit/v3_0/lit.rollup.js';\n"
                            "import {getCss as getSharedStyle} from './shared_style.css.js';\n"
                            "import './some_vars.css.js';\n") &&
            lit.contains("[...[getSharedStyle()], css`") &&
            vars.contains("sheet.replaceSync(`:root { --value: 2; }`);"),
            "Lit styles and variable sheets must preserve imports, dependency order and CSS");
    const auto stamp = fs::last_write_time(file) - std::chrono::hours(24);
    fs::last_write_time(file, stamp);
    execute(wrap, gn);
    require(fs::last_write_time(file) == stamp, "An unchanged WebUI stylesheet wrapper was rewritten");

    auto minify = wrap;
    minify.insert(minify.end(), {"--minify", "--use_js", "--is_ios"});
    execute(minify, gn);
    require(readFile(output / "nested/foo_style_lit.css.js").contains("css`.new .child { color: blue; }`") &&
            readFile(output / "vars.css.js").contains("document.head.appendChild(style);"),
            "The minified JavaScript mode must preserve the iOS CSSStyleSheet fallback");
    writeFile(input / "nested/foo_style.css", "missing CSS wrapper metadata");
    const auto rejected = test.capture(wrap, gn, true);
    require(rejected.status != 0 && rejected.text.contains("foo_style.css") &&
            readFile(file) == polymer && fs::last_write_time(file) == stamp,
            "Malformed metadata must be diagnosed without replacing existing outputs");
    std::cout << "WebUI Polymer and Lit stylesheet wrapping, minification and incremental outputs passed\n";
}

void permissionsPolicyFeatures(const TestRun &test, const fs::path &gn)
{
    const std::string target =
            "gen/services/network/public/cpp/permissions_policy/permissions_policy_features_generated.cc";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 4 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "permissions-policy-features" && command[3] == target,
            "The permissions policy table must be generated with Fil-C");
    const auto source = test.out / "policy features.json5";
    const auto output = test.out / "generated/policy.cc";
    const Args generate{command[0], command[1], source, output};
    const std::string fixture = R"JSON5({
      parameters: {
        feature_default: {default: 'EnableForSelf', valid_values: ['EnableForSelf', 'EnableForAll']},
        default_value_behind_flag: {default: []},
      },
      data: [
        {name: 'Alpha', default_value_behind_flag: [
          ['First', 'EnableForAll'], ['Second', 'EnableForNone'],
        ]},
        {name: 'Unload', feature_default: 'EnableForAll'},
        'Beta',
      ],
    })JSON5";
    writeFile(source, fixture);
    execute(generate, gn);
    const auto generated = readFile(output);
    const auto first = generated.find("IsEnabled(network::features::kFirst)");
    const auto second = generated.find("} else if (base::FeatureList::IsEnabled(network::features::kSecond)");
    require(first < second && second != generated.npos &&
            generated.contains("kAlpha,\n       PermissionsPolicyFeatureDefault::EnableForSelf") &&
            generated.contains("kBeta,\n       PermissionsPolicyFeatureDefault::EnableForSelf") &&
            generated.contains("kUnload,\n       PermissionsPolicyFeatureDefault::EnableForAll") &&
            generated.contains("GetPermissionsPolicyFeatureListUnloadNone()") &&
            generated.contains("GetPermissionsPolicyFeatureListUnloadAll()"),
            "The native table must preserve base defaults, first-enabled flag order, and unload variants");
    const auto stamp = fs::last_write_time(output) - std::chrono::hours(24);
    fs::last_write_time(output, stamp);
    execute(generate, gn);
    require(fs::last_write_time(output) == stamp, "The unchanged permission table was rewritten");
    auto invalid = fixture;
    invalid.replace(invalid.find("EnableForNone"), std::string_view("EnableForNone").size(), "UnknownDefault");
    writeFile(source, invalid);
    require(test.capture(generate, gn, true).status != 0 && readFile(output) == generated,
            "An unknown policy default must preserve the existing generated source");
    writeFile(source, "{parameters: {feature_default: {default: 'EnableForSelf'}},"
                      "data: {Zebra: {}, Alpha: {}}}");
    execute(generate, gn);
    const auto named = readFile(output);
    require(named.find("kAlpha,") < named.find("kZebra,") && !named.contains("kUnload"),
            "Named policy entries must sort by name and omit the unload override when absent");
    std::cout << "Permissions policy defaults, flag priority, and unload variants passed\n";
}

void publicPermissionsPolicyNames(const TestRun &test, const fs::path &gn)
{
    const std::string target =
            "gen/third_party/blink/public/common/permissions_policy/policy_helper_public.cc";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 4 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "permissions-policy-public-names" && command[3] == target,
            "Blink's public permissions policy names must be generated with Fil-C");
    const auto source = test.out / "policy names.json5";
    const auto output = test.out / "generated/policy_names.cc";
    const Args generate{command[0], command[1], source, output};
    const std::string fixture = R"JSON5({
      parameters: {permissions_policy_name: {default: 'default-token'}},
      data: [
        {name: 'Guarded', permissions_policy_name: 'guarded-feature', depends_on: ['RuntimeFlag']},
        {name: 'Hidden', permissions_policy_name: null},
        {name: 'Unnamed', permissions_policy_name: ''},
        'Fallback',
      ],
    })JSON5";
    writeFile(source, fixture);
    execute(generate, gn);
    const auto generated = readFile(output);
    require(generated.contains(R"({"guarded-feature", network::mojom::PermissionsPolicyFeature::kGuarded})") &&
            generated.contains(R"({network::mojom::PermissionsPolicyFeature::kGuarded, "guarded-feature"})") &&
            generated.contains(R"({"default-token", network::mojom::PermissionsPolicyFeature::kFallback})") &&
            !generated.contains("kHidden") && !generated.contains("kUnnamed") &&
            !generated.contains("RuntimeFlag"),
            "Both public maps must include named features regardless of runtime flags and omit blank names");
    const auto stamp = fs::last_write_time(output) - std::chrono::hours(24);
    fs::last_write_time(output, stamp);
    execute(generate, gn);
    require(fs::last_write_time(output) == stamp, "The unchanged public policy maps were rewritten");
    auto invalid = fixture;
    invalid.replace(invalid.find("'guarded-feature'"), std::string_view("'guarded-feature'").size(), "true");
    writeFile(source, invalid);
    require(test.capture(generate, gn, true).status != 0 && readFile(output) == generated,
            "Invalid public policy names must preserve the existing source");
    std::cout << "Blink public policy lookup maps and unconditional names passed\n";
}

void chromiumFlatMap(const TestRun &test, const fs::path &source, const fs::path &gn)
{
    const fs::path allocator = "base/allocator/partition_allocator/src";
    const auto generated = gn / "gen";
    const auto input = test.out / "flat-map.cpp";
    const auto output = test.out / "flat-map";
    writeFile(input, R"CPP(#include "base/containers/flat_map.h"

#include <iostream>
#include <string_view>

int main()
{
    const base::flat_map<std::string_view, int> values{{"example", 42}, {"other", 7}};
    const auto found = values.find(std::string_view("example"));
    if (found == values.end() || found->second != 42 ||
        values.find(std::string_view("missing")) != values.end())
        return 1;
    std::cout << "Chromium flat_map lookups passed with Fil-C\n";
}
)CPP");
    execute({test.fil / "bin/fil++", "-std=c++23", "-O0", "-DNDEBUG", "-Wall", "-Wextra", "-Werror",
             "-I", generated, "-I", generated / allocator, "-I", source,
             "-I", source / allocator, "-I", source / "third_party/abseil-cpp", input, "-o", output}, gn);
    test.expect({output}, 0, "Chromium flat_map lookups passed with Fil-C");
    std::cout << "Chromium flat_map hit and miss lookups passed without OFFICIAL_BUILD\n";
}

void angleCommitId(const TestRun &test, const fs::path &gn)
{
    const std::string target = "gen/angle/angle_commit.h";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 5 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "angle-commit-id" && command[3] == target,
            "The ANGLE commit header must be generated with Fil-C");

    const auto root = test.out / "source archive";
    const auto repo = test.out / "ANGLE checkout";
    const auto linked = test.out / "ANGLE worktree";
    const auto output = test.out / "generated version/angle_commit.h";
    const auto dep = output.string() + ".d";
    fs::create_directory(root);
    const auto generate = [&](const fs::path &source) {
        execute({"env", "-u", "ANGLE_UPSTREAM_HASH", command[0], command[1], source, output, dep}, gn);
    };
    generate(root);
    constexpr std::string_view archive =
            "#define ANGLE_COMMIT_HASH \"unknown hash\"\n"
            "#define ANGLE_COMMIT_HASH_SIZE 12\n"
            "#define ANGLE_COMMIT_DATE \"unknown date\"\n"
            "#define ANGLE_COMMIT_POSITION 0\n";
    require(readFile(output) == archive && readFile(dep).ends_with("angle_commit.h: \n"),
            "The native generator must preserve the release-archive defaults");
    const auto stamp = fs::last_write_time(output) - std::chrono::hours(24);
    fs::last_write_time(output, stamp);
    generate(root);
    require(fs::last_write_time(output) == stamp, "The unchanged ANGLE header was rewritten");
    execute({"env", "ANGLE_UPSTREAM_HASH=abcdef123456", command[0], command[1], root, output, dep}, gn);
    require(readFile(output).contains("\"abcdef123456\"") &&
            readFile(output).contains("ANGLE_COMMIT_POSITION 0"),
            "The explicit ANGLE upstream hash must work for release archives");

    execute({"git", "-c", "init.defaultRefFormat=files", "init", "-q", "-b", "source", repo});
    const Args commit{"git", "-C", repo, "-c", "user.name=Fil-C Port Test",
                      "-c", "user.email=filc@example.test", "-c", "commit.gpgsign=false",
                      "-c", "core.hooksPath=/dev/null",
                      "commit", "-q", "--allow-empty", "-m", "Test ANGLE history"};
    execute(commit);
    const auto hash = test.output({"git", "-C", repo, "rev-parse", "--short=12", "HEAD"});
    const auto date = test.output({"git", "-C", repo, "show", "-s", "--format=%ci", "HEAD"});
    generate(repo);
    const auto first = readFile(output);
    require(first.contains("\"" + hash + "\"") && first.contains("\"" + date + "\"") &&
            first.ends_with("ANGLE_COMMIT_POSITION 1\n") &&
            readFile(dep).contains("ANGLE\\ checkout/.git/refs/heads/source"),
            "A Git checkout must contribute its commit, date, history count, and loose branch dependency");
    execute({"git", "-C", repo, "worktree", "add", "-q", "--detach", linked});
    generate(linked);
    require(readFile(output) == first && readFile(dep).contains("/.git/worktrees/") &&
            readFile(dep).contains("ANGLE\\ worktree/.git"),
            "A linked worktree must track its own detached HEAD and gitdir marker");

    execute({"git", "-C", repo, "pack-refs", "--all"});
    generate(repo);
    require(readFile(output) == first && readFile(dep).contains("/.git/packed-refs") &&
            readFile(dep).contains("/.git/refs/heads") &&
            !fs::exists(repo / ".git/refs/heads/source"),
            "Packed references must be tracked without modifying the checkout");
    execute(commit);
    generate(repo);
    require(readFile(output) != first && readFile(output).ends_with("ANGLE_COMMIT_POSITION 2\n") &&
            readFile(dep).contains("/.git/refs/heads/source"),
            "A new commit after packing must refresh the header and restore the loose dependency");
    std::cout << "ANGLE revision header, Git worktree, packed references, and archive defaults passed\n";
}

void webRtcFieldTrials(const TestRun &test, const fs::path &gn)
{
    const std::string target = "gen/third_party/webrtc/experiments/registered_field_trials.h";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 4 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "webrtc-field-trials" && command[3] == target,
            "The WebRTC field trial registry must invoke Fil-C directly");

    const auto input = test.out / "field trial input.data";
    const auto output = test.out / "generated/registered_field_trials.h";
    const std::string fixture = R"TRIALS(
ACTIVE_FIELD_TRIALS: FrozenSet[FieldTrial] = frozenset([
    FieldTrial('WebRTC-Zed', 4321, date(2028, 2, 29)),
    FieldTrial(
        'WebRTC-Alpha', 1234, date(2029, 1, 1)),  # First in generated order.
])
POLICY_EXEMPT_FIELD_TRIALS: FrozenSet[FieldTrial] = frozenset([
    FieldTrial('Legacy', NO_BUG, INDEFINITE),
    FieldTrial('Legacy', NO_BUG, INDEFINITE),
    FieldTrial('LegacyString', 'webrtc:8415', INDEFINITE),
])
POLICY_EXEMPT_FIELD_TRIALS_DIGEST: str = \
    'f61c16c2fcc9b4aacb7366821e87cdbe48954d32'
REGISTERED_FIELD_TRIALS: FrozenSet[FieldTrial] = ACTIVE_FIELD_TRIALS.union(
    POLICY_EXEMPT_FIELD_TRIALS)
)TRIALS";
    writeFile(input, fixture);
    const Args generate{command[0], command[1], input, output};
    execute(generate, gn);
    const auto header = readFile(output);
    require(header.starts_with("// This file was automatically generated. Do not edit.\n") &&
            header.contains("kRegisteredFieldTrials[] = {\n"
                            "    \"Legacy\",\n    \"LegacyString\",\n"
                            "    \"WebRTC-Alpha\",\n    \"WebRTC-Zed\",\n};") &&
            header.ends_with("#endif  // GEN_REGISTERED_FIELD_TRIALS_H_\n"),
            "The registry must preserve the header format and sort unique trial keys");
    const auto stamp = fs::last_write_time(output) - std::chrono::hours(24);
    fs::last_write_time(output, stamp);
    execute(generate, gn);
    require(fs::last_write_time(output) == stamp, "Unchanged WebRTC field trials were rewritten");
    for (const auto &[original, invalid] :
         std::vector<std::pair<std::string_view, std::string_view>>{
             {"'Legacy'", "'Unapproved'"},
             {"'WebRTC-Zed'", "'Zed'"},
             {"4321", "NO_BUG"},
             {"4321", "'webrtc:4321'"},
             {"date(2028, 2, 29)", "date(2027, 2, 29)"},
             {"date(2028, 2, 29)", "INDEFINITE"}}) {
        auto changed = fixture;
        changed.replace(changed.find(original), original.size(), invalid);
        writeFile(input, changed);
        require(test.capture(generate, gn, true).status != 0 &&
                readFile(output) == header && fs::last_write_time(output) == stamp,
                "Invalid registry data must leave the previous header intact");
    }
    std::cout << "WebRTC field trial formatting, validation and incremental outputs passed\n";
}

uint32_t readDataPackInteger(std::string_view data, size_t offset, size_t bytes)
{
    require(offset <= data.size() && bytes <= data.size() - offset, "Truncated data pack index");
    uint32_t value = 0;
    for (size_t i = 0; i < bytes; ++i)
        value |= uint32_t(static_cast<unsigned char>(data[offset + i])) << (i * 8);
    return value;
}

std::optional<std::string_view> readDataPackResource(std::string_view data, uint16_t id)
{
    require(readDataPackInteger(data, 0, 4) == 5 && readDataPackInteger(data, 4, 1) == 1,
            "Expected a UTF-8 version-5 data pack");
    const auto resources = readDataPackInteger(data, 8, 2);
    const auto aliases = readDataPackInteger(data, 10, 2);
    const auto contents = [&](size_t index) {
        require(index < resources, "Data pack alias points past the resource table");
        const auto start = readDataPackInteger(data, 14 + index * 6, 4);
        const auto end = readDataPackInteger(data, 20 + index * 6, 4);
        require(start <= end && end <= data.size(), "Data pack payload is out of range");
        return data.substr(start, end - start);
    };
    for (size_t index = 0; index < resources; ++index)
        if (readDataPackInteger(data, 12 + index * 6, 2) == id)
            return contents(index);
    const auto alias_start = 12 + (resources + 1) * 6;
    for (size_t index = 0; index < aliases; ++index) {
        const auto offset = alias_start + index * 4;
        if (readDataPackInteger(data, offset, 2) == id)
            return contents(readDataPackInteger(data, offset + 2, 2));
    }
    return std::nullopt;
}

void gritBinaryDataPack(const TestRun &test, const fs::path &gn)
{
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s",
                                                    "gen/net/net_resources.pak"}, gn));
    require(command.size() >= 7 &&
            fs::path(command[0]).filename() == "qt_filc_grit_resource_ids" &&
            command[1] == "--build-data-pack" && command[3] == "gen/net",
            "The network GRIT data pack must be generated with Fil-C");
    const auto grd = test.out / "fixture.grd";
    const auto ids = test.out / "resource_ids";
    const auto output = test.out / "gen pack";
    const auto pak = output / "fixture.pak";
    const auto header = output / "grit/fixture.h";
    const auto info = output / "fixture.pak.info";
    const auto expected = test.out / "outputs.txt";
    const auto dep = test.out / "fixture.d";
    const auto stamp = test.out / "fixture.d.stamp";
    const auto html = test.out / "page html.html";
    const auto raw = test.out / "raw.bin";
    const auto gzip = test.out / "page.gz";
    const std::string fixture = R"GRD(<grit latest_public_release="0" current_release="1">
      <outputs>
        <output filename="grit/fixture.h" type="rc_header"><emit emit_type="prepend"/></output>
        <output filename="fixture.pak" type="data_package"/>
      </outputs>
      <translations/>
      <release seq="1"><includes>
        <include name="IDR_PAGE" file="page html.html" type="BINDATA"/>
        <include name="IDR_RAW" file="raw.bin" type="BINDATA"/>
        <include name="IDR_ALIAS" file="raw.bin" type="BINDATA"/>
      </includes></release>
    </grit>)GRD";
    const std::string page = "<p>Keep the original HTML bytes</p>\r\n";
    const std::string binary("\0\x01\x02", 3);
    writeFile(grd, fixture);
    writeFile(ids, R"({"SRCDIR": ".", "fixture.grd": {"includes": [120]}})");
    writeFile(expected, header.string() + '\n' + pak.string() + '\n');
    writeFile(html, page);
    writeFile(raw, binary);
    const Args build{command[0], command[1], grd, output, ids, expected, dep};
    execute(build, gn);
    const auto data = readFile(pak);
    const auto listing = readFile(info);
    const auto headerText = readFile(header);
    const auto dependencies = readFile(dep);
    const auto number = [&](size_t offset, size_t bytes) {
        return readDataPackInteger(data, offset, bytes);
    };
    require(number(0, 4) == 5 && number(4, 1) == 1 && number(8, 2) == 2 &&
            number(10, 2) == 1 && number(12, 2) == 120 && number(18, 2) == 121 &&
            number(24, 2) == 0 && number(26, 4) == data.size() &&
            number(30, 2) == 122 && number(32, 2) == 1 && data.substr(number(20, 4)) == binary,
            "The version-5 pack must preserve encoding, sorted IDs, payload offsets, and aliases");
    const auto start = number(14, 4);
    const auto end = number(20, 4);
    require(start == 34 && end > start + 10 && number(start, 2) == 0x8b1f &&
            number(start + 4, 4) == 0 && number(start + 9, 1) == 255,
            "The HTML must use a deterministic gzip header");
    writeFile(gzip, data.substr(start, end - start));
    require(test.capture({"gzip", "-dc", gzip}).text == page,
            "The gzip payload must preserve the original HTML bytes");
    require(headerText.contains("#define IDR_PAGE 120") && headerText.contains("#define IDR_ALIAS 122") &&
            listing.contains("IDR_ALIAS,122,") && dependencies.contains("page\\ html.html") &&
            dependencies.contains("raw.bin") && fs::exists(stamp),
            "The resource IDs, inventory, dependencies, and output stamp must match the pack");
    auto invalid = fixture;
    invalid.replace(invalid.find("type=\"BINDATA\""), std::string_view("type=\"BINDATA\"").size(), "type=\"UNKNOWN\"");
    writeFile(grd, invalid);
    require(test.capture(build, gn, true).status != 0 && readFile(pak) == data &&
            readFile(header) == headerText && readFile(info) == listing && readFile(dep) == dependencies,
            "Unsupported resources must preserve the existing pack outputs");
    std::cout << "GRIT network data pack compression, aliases, and dependencies passed\n";
}

void gritPlainMessagePack(const TestRun &test, const fs::path &gn)
{
    const fs::path directory = "gen/components/metrics";
    const auto target = directory / "metrics_server_urls.pak";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() >= 7 &&
            fs::path(command[0]).filename() == "qt_filc_grit_resource_ids" &&
            command[1] == "--build-data-pack" && fs::path(command[3]) == directory,
            "The untranslated GRIT metrics pack must be generated with Fil-C");
    const auto data = readFile(gn / target);
    const auto header = readFile(gn / directory / "grit/metrics_server_urls.h");
    const auto listing = readFile(gn / directory / "metrics_server_urls.pak.info");
    require(readDataPackInteger(data, 0, 4) == 5 && readDataPackInteger(data, 4, 1) == 1 &&
            readDataPackInteger(data, 8, 2) == 1 && readDataPackInteger(data, 10, 2) == 5 &&
            readDataPackInteger(data, 12, 2) == 42270 && readDataPackInteger(data, 14, 4) == 44 &&
            data.substr(44) == "-" && header.contains("IDS_METRICS_SERVER_URL") &&
            listing.contains("IDS_PRIVATE_METRICS_SERVER_URL,42275,"),
            "The metrics pack must contain six references to the original dash placeholder");
    for (size_t index = 0; index < 5; ++index)
        require(readDataPackInteger(data, 24 + index * 4, 2) == 42271 + index &&
                readDataPackInteger(data, 26 + index * 4, 2) == 0,
                "Each additional metrics resource must alias the single placeholder payload");

    const auto source = test.out / "plain-message.grd";
    const auto ids = test.out / "resource_ids";
    const auto out = test.out / "generated";
    const auto pak = out / "fixture.pak";
    const auto asserted = test.out / "outputs";
    const auto dep = test.out / "fixture.d";
    const Args build{command[0], command[1], source, out, ids, asserted, dep};
    const std::string fixture = R"GRD(<grit current_release="1">
      <outputs>
        <output filename="fixture.h" type="rc_header"><emit emit_type="prepend"/></output>
        <output filename="fixture.pak" type="data_package"/>
      </outputs>
      <release seq="1"><messages fallback_to_english="true">
        <message name="IDS_FIRST" translateable="false">'''  Example &amp; [GRITLANGCODE]&#xFEFF;...  '''</message>
        <message name="IDS_SECOND" translateable="false"> Keep .... in place. End...&#xFEFF; </message>
      </messages></release>
    </grit>)GRD";
    writeFile(source, fixture);
    writeFile(ids, R"({"SRCDIR":".","plain-message.grd":{"messages":[500]}})");
    writeFile(asserted, (out / "fixture.h").string() + '\n' + pak.string() + '\n');
    execute(build, gn);
    const auto bytes = readFile(pak);
    const auto start = readDataPackInteger(bytes, 14, 4);
    const auto next = readDataPackInteger(bytes, 20, 4);
    require(readDataPackInteger(bytes, 12, 2) == 500 && readDataPackInteger(bytes, 18, 2) == 501 &&
            bytes.substr(start, next - start) == "  Example & en…  " &&
            bytes.substr(next) == "Keep .... in place. End...",
            "Plain GRIT messages must preserve explicit whitespace and normalize source text");
    auto invalid = fixture;
    invalid.replace(invalid.find("translateable=\"false\""),
                    std::string_view("translateable=\"false\"").size(), "translateable=\"true\"");
    writeFile(source, invalid);
    require(test.capture(build, gn, true).status != 0 && readFile(pak) == bytes,
            "A translated message request must preserve the existing plain pack");
    std::cout << "GRIT untranslated metrics messages, text normalization, and aliases passed\n";
}

void gritGeneratedDataPack(const TestRun &test, const fs::path &gn)
{
    const fs::path directory = "gen/base/tracing/protos";
    const auto target = directory / "tracing_proto_resources.pak";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() >= 9 && fs::path(command[0]).filename() == "qt_filc_grit_resource_ids" &&
            command[1] == "--build-data-pack" && fs::path(command[3]) == directory &&
            command[7] == "--generated-root" && command[8] == "gen",
            "The generated tracing descriptor must be packed with Fil-C");
    const auto data = readFile(gn / target);
    const auto header = readFile(gn / directory / "grit/tracing_proto_resources.h");
    const auto info = readFile(gn / directory / "tracing_proto_resources.pak.info");
    require(readDataPackInteger(data, 0, 4) == 5 && readDataPackInteger(data, 4, 1) == 1 &&
            readDataPackInteger(data, 8, 2) == 1 && readDataPackInteger(data, 10, 2) == 0 &&
            readDataPackInteger(data, 12, 2) == 44500 && readDataPackInteger(data, 14, 4) == 24 &&
            readDataPackInteger(data, 20, 4) == data.size() &&
            header.contains("chrome_track_event_descriptor 44500") &&
            info.starts_with("chrome_track_event_descriptor,44500,"),
            "The tracing pack must use the assigned descriptor resource ID");
    const auto compressed = test.out / "descriptor.gz";
    writeFile(compressed, data.substr(24));
    const auto unpacked = test.capture({"gzip", "-dc", compressed});
    const auto descriptor = readFile(gn / directory / "chrome_track_event.descriptor");
    require(unpacked.status == 0 && unpacked.text == descriptor && descriptor.size() > 1000,
            "The tracing pack must preserve the full Protobuf descriptor");

    const auto root = test.out / "generated inputs";
    const auto source = test.out / "source/fixture.grd";
    const auto ids = test.out / "resource_ids";
    const auto out = test.out / "generated pack";
    const auto pak = out / "fixture.pak";
    const auto expected = test.out / "outputs";
    const auto dep = test.out / "fixture.d";
    const std::string fixture = R"GRD(<grit current_release="1">
      <outputs>
        <output filename="fixture.h" type="rc_header"><emit emit_type="prepend"/></output>
        <output filename="fixture.pak" type="data_package"/>
      </outputs>
      <release seq="1"><includes>
        <include name="IDR_GENERATED" file="${root_gen_dir}/folder/tracing.descriptor"
                 type="BINDATA" use_base_dir="false" compress="gzip"/>
      </includes></release>
    </grit>)GRD";
    const auto payload = std::string("\0\x01\x02\r\n", 5);
    fs::create_directories(root / "folder");
    fs::create_directories(source.parent_path());
    writeFile(root / "folder/tracing.descriptor", payload);
    writeFile(source, fixture);
    writeFile(ids, R"({"SRCDIR":"source","fixture.grd":{"includes":[700]}})");
    writeFile(expected, (out / "fixture.h").string() + '\n' + pak.string() + '\n');
    Args build{command[0], command[1], source, out, ids, expected, dep, "--generated-root", root};
    execute(build, gn);
    const auto generated = readFile(pak);
    const auto dependencies = readFile(dep);
    writeFile(compressed, generated.substr(24));
    const auto decoded = test.capture({"gzip", "-dc", compressed});
    require(readDataPackInteger(generated, 12, 2) == 700 && decoded.status == 0 &&
            decoded.text == payload && dependencies.contains("generated\\ inputs/folder/tracing.descriptor"),
            "Generated files must resolve beside the declared build root and appear in the depfile");
    build.resize(7);
    require(test.capture(build, gn, true).status != 0 && readFile(pak) == generated &&
            readFile(dep) == dependencies, "A generated path without a build root must preserve existing outputs");
    std::cout << "GRIT generated tracing descriptor, gzip payload, and dependencies passed\n";
}

void gritLottieDataPack(const TestRun &test, const fs::path &gn)
{
    const fs::path directory = "gen/ui/resources";
    const auto target = directory / "ui_lottie_resources.pak";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() >= 10 && fs::path(command[0]).filename() == "qt_filc_grit_resource_ids" &&
            command[1] == "--build-data-pack" && fs::path(command[3]) == directory &&
            (command[9] == "--use-aura=true" || command[9] == "--use-aura=false"),
            "The Lottie data pack must use Fil-C with the configured Aura value");
    const bool aura = command[9] == "--use-aura=true";
    const auto data = readFile(gn / target);
    const auto header = readFile(gn / directory / "grit/ui_lottie_resources.h");
    const auto info = readFile(gn / directory / "ui_lottie_resources.pak.info");
    const std::pair<std::string_view, std::string_view> cursors[]{
        {"PTR", "left_ptr.json"}, {"ALIAS", "alias.json"}, {"CELL", "cell.json"},
        {"COPY", "copy.json"}, {"NO_DROP", "nodrop.json"}, {"IBEAM", "xterm.json"},
        {"THROBBER", "throbber.json"}
    };
    const size_t count = aura ? std::size(cursors) : 0;
    require(readDataPackInteger(data, 0, 4) == 5 && readDataPackInteger(data, 4, 1) == 1 &&
            readDataPackInteger(data, 8, 2) == count && readDataPackInteger(data, 10, 2) == 0 &&
            readDataPackInteger(data, 12 + count * 6, 2) == 0 &&
            readDataPackInteger(data, 14 + count * 6, 4) == data.size(),
            "The Lottie pack must contain exactly the active cursor resources");
    const auto original = (gn / command[2]).parent_path() / "vector/common/pointers";
    const auto compressed = test.out / "animation.gz";
    for (size_t index = 0; index < count; ++index) {
        const auto [cursor, path] = cursors[index];
        const auto symbol = "IDR_AURA_CURSOR_" + std::string(cursor) + "_LOTTIE";
        const auto id = 47560 + index;
        const auto offset = readDataPackInteger(data, 14 + index * 6, 4);
        const auto next = readDataPackInteger(data, 20 + index * 6, 4);
        require(readDataPackInteger(data, 12 + index * 6, 2) == id &&
                header.contains("#define " + symbol + ' ' + std::to_string(id)) &&
                info.contains(symbol + ',' + std::to_string(id) + ',') &&
                data.substr(offset, 6) == "LOTTIE" && next > offset + 16 &&
                readDataPackInteger(data, offset + 6, 2) == 0x8b1f &&
                readDataPackInteger(data, offset + 10, 4) == 0,
                "The cursor ID, inventory, and deterministic Lottie prefix must match");
        writeFile(compressed, data.substr(offset + 6, next - offset - 6));
        const auto decoded = test.capture({"gzip", "-dc", compressed});
        require(decoded.status == 0 && decoded.text == readFile(original / path),
                "Decompressing a cursor entry must recover its original animation");
    }
    if (!aura)
        require(data.size() == 18 && info.empty() && !header.contains("IDR_AURA_CURSOR_"),
                "Disabling Aura must produce an empty pack and no cursor defines");

    const auto source = test.out / "fixture.grd";
    const auto ids = test.out / "resource_ids";
    const auto out = test.out / "generated";
    const auto pack = out / "fixture.pak";
    const auto expected = test.out / "outputs";
    const auto dep = test.out / "fixture.d";
    const auto hidden = test.out / "aura only.json";
    const std::string fixture = R"GRD(<grit current_release="1">
      <outputs>
        <output filename="fixture.h" type="rc_header"><emit emit_type="prepend"/></output>
        <output filename="fixture.pak" type="data_package"/>
      </outputs>
      <release seq="1"><structures>
        <if expr="use_aura">
          <structure name="IDR_HIDDEN" type="lottie" file="aura only.json" compress="gzip"/>
        </if>
        <structure name="IDR_ALWAYS" type="lottie" file="always.json" compress="gzip"/>
      </structures></release>
    </grit>)GRD";
    writeFile(source, fixture);
    writeFile(ids, R"({"SRCDIR":".","fixture.grd":{"structures":[900]}})");
    writeFile(expected, (out / "fixture.h").string() + '\n' + pack.string() + '\n');
    writeFile(test.out / "always.json", "{\r\n\"v\":\"5\"\r}\n");
    Args build{command[0], command[1], source, out, ids, expected, dep, "--use-aura=false"};
    execute(build, gn);
    const auto inactive = readFile(pack);
    const auto dependencies = readFile(dep);
    require(readDataPackInteger(inactive, 8, 2) == 1 &&
            readDataPackInteger(inactive, 12, 2) == 901 &&
            inactive.substr(24, 6) == "LOTTIE" && !dependencies.contains("aura\\ only.json") &&
            dependencies.contains("always.json"),
            "Inactive structures reserve IDs without depending on their input files");
    writeFile(compressed, inactive.substr(30));
    const auto decoded = test.capture({"gzip", "-dc", compressed});
    require(decoded.status == 0 && decoded.text == "{\n\"v\":\"5\"\n}\n",
            "Lottie assets must use GRIT newline conversion");
    build.back() = "--use-aura=true";
    require(test.capture(build, gn, true).status != 0 && readFile(pack) == inactive &&
            readFile(dep) == dependencies, "A missing active animation must preserve existing outputs");
    writeFile(hidden, "{\"v\":\"6\"}\n");
    execute(build, gn);
    const auto active = readFile(pack);
    require(readDataPackInteger(active, 8, 2) == 2 &&
            readDataPackInteger(active, 12, 2) == 900 && readDataPackInteger(active, 18, 2) == 901 &&
            readFile(dep).contains("aura\\ only.json"),
            "Enabling Aura must restore its cursor payloads, IDs, and dependencies");
    build.pop_back();
    require(test.capture(build, gn, true).status != 0 && readFile(pack) == active,
            "An omitted condition value must preserve the current Lottie pack");
    std::cout << "GRIT Lottie cursor payloads, conditional IDs, and dependencies passed\n";
}

void gritLocalizedDataPack(const TestRun &test, const fs::path &gn)
{
    const fs::path directory = "gen/ui/strings";
    const auto command = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", directory / "app_locale_settings_ja.pak"}, gn));
    require(command.size() >= 7 && fs::path(command[0]).filename() == "qt_filc_grit_resource_ids" &&
            command[1] == "--build-localized-data-pack" && fs::path(command[3]) == directory,
            "The locale-settings data packs must be generated with Fil-C");
    const bool genders = std::ranges::find(command, "--translate-genders") != command.end();
    const auto verify = [](const std::string &bytes, uint16_t first, uint16_t second,
                           std::string_view family, std::string_view size) {
        require(readDataPackInteger(bytes, 0, 4) == 5 && readDataPackInteger(bytes, 4, 1) == 1 &&
                readDataPackInteger(bytes, 8, 2) == 2 && readDataPackInteger(bytes, 10, 2) == 0 &&
                readDataPackInteger(bytes, 12, 2) == first && readDataPackInteger(bytes, 18, 2) == second &&
                readDataPackInteger(bytes, 14, 4) == 30 &&
                readDataPackInteger(bytes, 20, 4) == 30 + family.size() &&
                readDataPackInteger(bytes, 26, 4) == bytes.size() &&
                bytes.substr(30, family.size()) == family && bytes.substr(30 + family.size()) == size,
                "The locale pack must preserve the two assigned values");
    };
    const std::pair<std::string_view, std::string_view> expected_families[]{
        {"ja", "VL PGothic,Sazanami Gothic,Kochi Gothic,sans-serif"},
        {"bn", "Lohit Bengali"},
        {"zh-TW", "Noto Sans CJK TC, WenQuanYi Zen Hei, sans-serif"},
        {"en-US", "Arial, sans-serif"}, {"de", "Arial, sans-serif"}, {"nb", "Arial, sans-serif"},
        {"he", "Arial, sans-serif"}, {"en-XA", "Arial, sans-serif"}, {"ar-XB", "Arial, sans-serif"},
    };
    const auto header = readFile(gn / directory / "grit/app_locale_settings.h");
    require(header.contains("#define IDS_WEB_FONT_FAMILY 47603") &&
            header.contains("#define IDS_WEB_FONT_SIZE 47604") &&
            !header.contains("IDS_UI_FONT_FAMILY"), "Only the Linux font defines may be emitted");
    for (const auto &[locale, family] : expected_families) {
        const auto name = "app_locale_settings_" + std::string(locale);
        const auto output = gn / directory / (name + ".pak");
        verify(readFile(output), 47603, 47604, family, "75%");
        const auto info = readFile(output.string() + ".info");
        require(info.starts_with("IDS_WEB_FONT_FAMILY,47603,") &&
                info.contains("\nIDS_WEB_FONT_SIZE,47604,"),
                "The locale inventory must include both Linux font IDs");
        for (const auto *suffix : {"_MASCULINE", "_FEMININE", "_NEUTER"}) {
            const auto variant = gn / directory / (name + suffix + ".pak");
            if (genders) {
                const auto data = readFile(variant);
                require(data.size() == 18 && readDataPackInteger(data, 0, 4) == 5 &&
                        readDataPackInteger(data, 4, 1) == 1 && readDataPackInteger(data, 8, 4) == 0 &&
                        readDataPackInteger(data, 14, 4) == 18 &&
                        readFile(variant.string() + ".info").empty(),
                        "A variant with no gender-specific translations must contain no entries");
            } else {
                require(!fs::exists(variant), "Gender files must be omitted when the option is disabled");
            }
        }
    }
    size_t pack_count = 0;
    for (const auto &entry : fs::directory_iterator(gn / directory))
        if (entry.path().filename().string().starts_with("app_locale_settings_") &&
            entry.path().extension() == ".pak")
            ++pack_count;
    require(pack_count == (genders ? 336 : 84), "GN must produce every declared locale pack");

    const auto source = test.out / "locale.grd";
    const auto xtb = test.out / "source bundle.xtb";
    const auto ids = test.out / "resource_ids";
    const auto out = test.out / "generated";
    const auto expected = test.out / "outputs";
    const auto dep = test.out / "fixture.d";
    const std::string fixture = R"GRD(<grit current_release="1">
      <outputs>
        <output filename="fixture.h" type="rc_header"><emit emit_type="prepend"/></output>
        <if expr="not is_ios"><output filename="fixture.pak" type="data_package" lang="he"/></if>
      </outputs>
      <translations><file path="source bundle.xtb" lang="he"/></translations>
      <release seq="1" allow_pseudo="false"><messages fallback_to_english="true">
        <if expr="is_win">
          <message use_name_for_id="true" name="IDS_INACTIVE">hidden</message>
          <message use_name_for_id="true" name="IDS_FIRST">Windows version</message>
        </if>
        <if expr="is_linux or is_bsd">
          <message use_name_for_id="true" name="IDS_FIRST">''' English '''</message>
        </if>
        <message use_name_for_id="true" name="IDS_SECOND">Fall back [GRITLANGCODE]</message>
      </messages></release>
    </grit>)GRD";
    const std::string translation = R"XTB(<!DOCTYPE translationbundle>
      <translationbundle lang="iw">
        <translation id="OLD_ID">skip this</translation>
        <if expr="is_win"><translation id="IDS_FIRST">wrong platform</translation></if>
        <if expr="is_linux"><translation id="IDS_FIRST">שלום &amp; [GRITLANGCODE]...</translation></if>
      </translationbundle>)XTB";
    writeFile(source, fixture);
    writeFile(xtb, translation);
    writeFile(ids, R"({"SRCDIR":".","locale.grd":{"messages":[900]}})");
    writeFile(expected, (out / "fixture.h").string() + '\n' + (out / "fixture.pak").string() + '\n');
    const Args build{command[0], command[1], source, out, ids, expected, dep};
    execute(build, gn);
    const auto result = readFile(out / "fixture.pak");
    verify(result, 901, 902, " שלום & he… ", "Fall back he");
    const auto dependencies = readFile(dep);
    require(dependencies.contains("source\\ bundle.xtb") &&
            test.output({command[0], "--analyze-localized-data-pack", source}, gn) == xtb.string(),
            "The translated source must appear in build and analysis dependencies");
    writeFile(xtb, replace(translation, "lang=\"iw\"", "lang=\"de\""));
    require(test.capture(build, gn, true).status != 0 &&
            readFile(out / "fixture.pak") == result && readFile(dep) == dependencies,
            "A mismatched translation language must preserve the existing pack and depfile");
    std::cout << "GRIT localized font settings, platform IDs, fallback, and gender outputs passed\n";
}

void gritChromeLocalePacks(const TestRun &test, const fs::path &gn)
{
    const fs::path directory = "gen/chrome";
    const auto nativeCommand = [&](std::string_view stem) {
        const auto path = directory / (std::string(stem) + "_ja.pak");
        const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", path}, gn));
        require(command.size() >= 7 && fs::path(command[0]).filename() == "qt_filc_grit_resource_ids" &&
                command[1] == "--build-localized-data-pack" && fs::path(command[3]) == directory,
                "Both Chromium locale settings actions must run Fil-C");
        return command;
    };
    const auto browser = nativeCommand("locale_settings");
    nativeCommand("platform_locale_settings");
    const auto verify = [&](std::string_view name, uint16_t id, std::string_view value) {
        const auto bytes = readFile(gn / directory / name);
        require(readDataPackResource(bytes, id) == value,
                std::string(name) + " did not preserve resource " + std::to_string(id));
    };
    verify("locale_settings_de.pak", 17000, "de");
    verify("locale_settings_en-US.pak", 17000, "en-US");
    verify("locale_settings_de.pak", 17003, "https://chrome.google.com/webstore?hl=de");
    verify("locale_settings_en-XA.pak", 17003, "https://chrome.google.com/webstore?hl=en-XA");
    verify("platform_locale_settings_en-US.pak", 17100, "Times New Roman");
    verify("platform_locale_settings_en-US.pak", 17102, "Times New Roman");
    verify("platform_locale_settings_ja.pak", 17100, ",Noto Sans JP,Noto Sans CJK JP,VL PGothic");
    verify("platform_locale_settings_ja.pak", 17121, "10");
    const auto english = readFile(gn / directory / "platform_locale_settings_en-US.pak");
    require(readDataPackInteger(english, 10, 2) > 0, "Equal font values must alias in the English pack");
    const auto header = readFile(gn / directory / "grit/locale_settings.h");
    require(header.contains("#define IDS_WEBSTORE_URL 17003") &&
            header.contains("#define IDS_SETTINGS_CLEAR_DATA_MYACTIVITY_URL_IN_DIALOG 17007") &&
            !header.contains("IDS_FACTORY_RESET_HELP_URL"),
            "Inactive ChromeOS strings must keep their ID positions without appearing in the header");
    const bool genders = std::ranges::find(browser, "--translate-genders") != browser.end();
    size_t browser_count = 0;
    size_t platform_count = 0;
    for (const auto &entry : fs::directory_iterator(gn / directory)) {
        const auto name = entry.path().filename().string();
        if (entry.path().extension() != ".pak")
            continue;
        if (name.starts_with("locale_settings_"))
            ++browser_count;
        if (name.starts_with("platform_locale_settings_"))
            ++platform_count;
    }
    require(browser_count == (genders ? 336 : 84) && platform_count == (genders ? 228 : 57),
            "Both actions must produce the exact Chromium locale inventories");
    if (genders) {
        for (const auto *name : {"locale_settings_de_MASCULINE.pak", "platform_locale_settings_ja_FEMININE.pak"}) {
            const auto data = readFile(gn / directory / name);
            require(data.size() == 18 && !readDataPackResource(data, 17000) &&
                    readFile((gn / directory / name).string() + ".info").empty(),
                    "Gender packs must omit values identical to the default pack");
        }
    }

    const auto source = test.out / "locale.grd";
    const auto xtb = test.out / "de.xtb";
    const auto ids = test.out / "resource_ids";
    const auto out = test.out / "generated";
    const auto expected = test.out / "outputs";
    const auto dep = test.out / "fixture.d";
    writeFile(source, R"GRD(<grit current_release="1">
      <outputs>
        <output filename="fixture.h" type="rc_header"><emit emit_type="prepend"/></output>
        <output filename="fixture.pak" type="data_package" lang="de"/>
      </outputs>
      <translations><file path="de.xtb" lang="de"/></translations>
      <release seq="1" allow_pseudo="false"><messages fallback_to_english="true">
        <message name="IDS_LITERAL" translateable="false">lang=[GRITLANGCODE]</message>
        <message name="IDS_NORMAL" use_name_for_id="true">Open</message>
      </messages></release>
    </grit>)GRD");
    writeFile(xtb, R"XTB(<translationbundle lang="de">
      <translation id="IDS_LITERAL">Attempt to translate a fixed string</translation>
      <translation id="IDS_NORMAL">Öffnen</translation>
    </translationbundle>)XTB");
    writeFile(ids, R"({"SRCDIR":".","locale.grd":{"messages":[900]}})");
    writeFile(expected, (out / "fixture.h").string() + '\n' + (out / "fixture.pak").string() + '\n');
    execute({browser[0], browser[1], source, out, ids, expected, dep}, gn);
    const auto data = readFile(out / "fixture.pak");
    require(readDataPackResource(data, 900) == "lang=de" &&
            readDataPackResource(data, 901) == "Öffnen",
            "An untranslated entry uses the locale token and ignores any stale XTB entry");
    std::cout << "GRIT Chromium locale inventories, font aliases, and untranslated settings passed\n";
}

void gritComponentsLocalePack(const TestRun &test, const fs::path &gn)
{
    const fs::path directory = "gen/components/strings";
    const std::string_view stem = "components_locale_settings_";
    const auto command = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", directory / "components_locale_settings_de.pak"}, gn));
    require(command.size() >= 7 && fs::path(command[0]).filename() == "qt_filc_grit_resource_ids" &&
            command[1] == "--build-localized-data-pack" && fs::path(command[3]) == directory,
            "The components locale data pack must use the Fil-C action");
    const auto header = readFile(gn / directory / "grit/components_locale_settings.h");
    require(header.contains("#define IDS_TERMS_HTML 36120") &&
            header.contains("#define IDS_ACCEPT_LANGUAGES 36130") &&
            header.contains("#define IDS_DEFAULT_ENCODING 36131"),
            "The terms file and messages must keep their independently assigned IDs");
    const auto pack = [&](std::string_view locale) {
        return readFile(gn / directory / (std::string(stem) + std::string(locale) + ".pak"));
    };
    const auto german = pack("de");
    const auto japanese = pack("ja");
    const auto english = pack("en-US");
    const auto bidi = pack("ar-XB");
    require(readDataPackResource(german, 36130) == "de-DE,de,en-US,en" &&
            readDataPackResource(japanese, 36130) == "ja,en-US,en" &&
            readDataPackResource(japanese, 36131) == "Shift_JIS" &&
            readDataPackResource(english, 36131) == "windows-1252" &&
            readDataPackResource(bidi, 36130) == "en-US,en",
            "The Chromium locale settings must preserve translated and source values");
    const auto terms = readDataPackResource(german, 36120);
    require(terms && readDataPackInteger(*terms, 0, 2) == 0x8b1f &&
            readDataPackInteger(*terms, 4, 4) == 0 &&
            readDataPackInteger(*terms, 9, 1) == 255,
            "The open-source HTML must use deterministic gzip");
    const auto compressed = test.out / "terms.gz";
    writeFile(compressed, *terms);
    const auto source_path = (gn / command[2]).parent_path() / "resources/terms/terms_chromium.html";
    const auto unpacked = test.capture({"gzip", "-dc", compressed});
    require(unpacked.status == 0 && unpacked.text == readFile(source_path),
            "The terms resource must recover the original Chromium HTML");
    const auto info = readFile(gn / directory / "components_locale_settings_de.pak.info");
    require(info.starts_with("IDS_TERMS_HTML,36120,") &&
            info.contains("\nIDS_ACCEPT_LANGUAGES,36130,") &&
            info.contains("\nIDS_DEFAULT_ENCODING,36131,"),
            "The pack inventory must include both resource groups");

    size_t locales = 0;
    size_t variants = 0;
    const bool genders = std::ranges::find(command, "--translate-genders") != command.end();
    for (const auto &entry : fs::directory_iterator(gn / directory)) {
        const auto name = entry.path().filename().string();
        if (!name.starts_with(stem) || entry.path().extension() != ".pak")
            continue;
        const auto bytes = readFile(entry.path());
        if (std::string_view(name).substr(stem.size()).contains('_')) {
            require(bytes.size() == 18 && !readDataPackResource(bytes, 36120) &&
                    readFile(entry.path().string() + ".info").empty(),
                    "Identical HTML and translations must be absent from every gender variant");
            ++variants;
        } else {
            require(readDataPackResource(bytes, 36120) == terms,
                    "Every default locale must include the same Chromium terms");
            ++locales;
        }
    }
    require(locales == 84 && variants == (genders ? 252 : 0),
            "The components action must write all configured locale outputs");

    const auto source = test.out / "components.grd";
    const auto active = test.out / "linux asset.txt";
    const auto ids = test.out / "resource_ids";
    const auto out = test.out / "generated";
    const auto expected = test.out / "outputs";
    const auto dep = test.out / "fixture.d";
    writeFile(source, R"GRD(<grit current_release="1">
      <outputs>
        <output filename="fixture.h" type="rc_header"><emit emit_type="prepend"/></output>
        <output filename="fixture.pak" type="data_package" lang="en"/>
      </outputs>
      <release seq="1" allow_pseudo="false">
        <includes>
          <if expr="not is_android and not is_ios">
            <if expr="_google_chrome or _is_chrome_for_testing_branded">
              <then>
                <if expr="'de' == lang"><include name="IDR_INACTIVE" file="missing.html" type="BINDATA"/></if>
              </then>
              <else><include name="IDR_ACTIVE" file="linux asset.txt" type="BINDATA"/></else>
            </if>
          </if>
        </includes>
        <messages fallback_to_english="true">
          <message name="IDS_SETTING" use_name_for_id="true">setting</message>
        </messages>
      </release>
    </grit>)GRD");
    writeFile(active, "terms");
    writeFile(ids, R"({"SRCDIR":".","components.grd":{"includes":[300],"messages":[310]}})");
    writeFile(expected, (out / "fixture.h").string() + '\n' + (out / "fixture.pak").string() + '\n');
    const Args build{command[0], command[1], source, out, ids, expected, dep};
    execute(build, gn);
    const auto data = readFile(out / "fixture.pak");
    const auto dependencies = readFile(dep);
    require(!readDataPackResource(data, 300) && readDataPackResource(data, 301) == "terms" &&
            readDataPackResource(data, 310) == "setting" &&
            dependencies.contains("linux\\ asset.txt") && !dependencies.contains("missing.html") &&
            test.output({command[0], "--analyze-localized-data-pack", source}, gn) == active.string(),
            "An inactive include reserves its ID without adding an input dependency");
    writeFile(ids, R"({"SRCDIR":".","components.grd":{"includes":[309],"messages":[310]}})");
    require(test.capture(build, gn, true).status != 0 && readFile(out / "fixture.pak") == data &&
            readFile(dep) == dependencies, "Overlapping resource IDs must preserve existing output");
    std::cout << "GRIT Chromium components translations, terms payload, and conditional inputs passed\n";
}

void gritQtBrowserPack(const TestRun &test, const fs::path &gn)
{
    const fs::path directory = "gen/qtwebengine";
    const auto command = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", directory / "qt_webengine_resources.pak"}, gn));
    require(command.size() >= 11 && fs::path(command[0]).filename() == "qt_filc_grit_resource_ids" &&
            command[1] == "--build-data-pack" && fs::path(command[3]) == directory &&
            std::ranges::find(command, "--source-root") != command.end(),
            "The Qt WebEngine browser data pack must use Fil-C");
    const bool pdf = std::ranges::find(command, "enable_pdf=true") != command.end();
    const bool hangouts = std::ranges::find(command, "enable_hangout_services_extension=true") != command.end();
    const auto source_dir = (gn / command[2]).parent_path();
    const auto data = readFile(gn / directory / "qt_webengine_resources.pak");
    const auto header = readFile(gn / directory / "grit/qt_webengine_resources.h");
    const auto info = readFile(gn / directory / "qt_webengine_resources.pak.info");
    require(header.contains("#define IDR_VERSION_UI_QT_HTML 50174") &&
            header.contains("#define IDR_QT_LOGO 50180") &&
            info.contains("IDR_QTWEBENGINE_LOGO,50181,") &&
            header.contains("#define IDR_PDF_MANIFEST 50171") == pdf &&
            header.contains("#define IDR_HANGOUT_SERVICES_MANIFEST_V2 50172") == hangouts &&
            bool(readDataPackResource(data, 50171)) == pdf &&
            bool(readDataPackResource(data, 50173)) == hangouts,
            "Qt browser resource flags must select payloads and preserve IDs");
    const auto compressed = test.out / "browser.gz";
    const auto decode = [&](std::string_view bytes, uint16_t id) {
        const auto payload = readDataPackResource(bytes, id);
        require(payload && readDataPackInteger(*payload, 0, 2) == 0x8b1f &&
                readDataPackInteger(*payload, 4, 4) == 0, "Expected deterministic browser resource gzip");
        writeFile(compressed, *payload);
        const auto unpacked = test.capture({"gzip", "-dc", compressed});
        require(unpacked.status == 0, "The browser resource gzip must decode");
        return unpacked.text;
    };
    require(decode(data, 50170) == readFile(source_dir / "devtools_discovery_page.html") &&
            decode(data, 50174) == readFile(source_dir / "version_ui/qt_version.html") &&
            decode(data, 50175) == readFile(source_dir / "version_ui/qt_version.css"),
            "The discovery and version pages must recover their original HTML and CSS");
    const auto manifests = source_dir / "../../chrome/browser/resources";
    if (pdf)
        require(decode(data, 50171) == readFile(manifests / "pdf/manifest.json"),
                "The PDF viewer manifest must recover its original JSON");
    if (hangouts)
        require(decode(data, 50172) == readFile(manifests / "hangout_services/manifest_v2.json") &&
                decode(data, 50173) == readFile(manifests / "hangout_services/manifest_v3.json"),
                "Both Hangouts manifests must recover their original JSON");

    const auto logo = readDataPackResource(data, 50180);
    const auto engine_logo = readDataPackResource(data, 50181);
    const auto engine_source = readFile(source_dir / "default_100_percent/qtwebengine.png");
    require(logo == readFile(source_dir / "default_100_percent/qt.png") &&
            engine_logo && engine_logo->starts_with("\x89PNG\r\n\x1a\n") &&
            engine_logo->contains("IDAT") && engine_logo->contains("IEND") &&
            engine_source.contains("iTXt") && !engine_logo->contains("iTXt") &&
            engine_source.contains("tEXt") && !engine_logo->contains("tEXt"),
            "The Qt logos must keep their image data and discard unused PNG metadata");

    const auto root = test.out / "chromium root";
    const auto source = root / "browser/fixture.grd";
    const auto html = root / "shared/browser.html";
    const auto ids = test.out / "resource_ids";
    const auto out = test.out / "generated";
    const auto expected = test.out / "outputs";
    const auto dep = test.out / "fixture.d";
    fs::create_directories(source.parent_path());
    fs::create_directories(html.parent_path());
    const std::string fixture = R"GRD(<grit current_release="1">
      <outputs>
        <output filename="fixture.h" type="rc_header"><emit emit_type="prepend"/></output>
        <output filename="fixture.pak" type="data_package"/>
      </outputs>
      <release seq="1"><includes>
        <if expr="enable_pdf">
          <include name="IDR_HTML" file="../shared/browser.html" type="BINDATA" preprocess="true"/>
        </if>
      </includes></release>
    </grit>)GRD";
    writeFile(source, fixture);
    writeFile(html, "<if expr=\"enable_pdf\">visible</if>\r\n<if expr=\"not enable_pdf\">hidden</if>");
    writeFile(ids, R"({"SRCDIR":"chromium root","browser/fixture.grd":{"includes":[900]}})");
    writeFile(expected, (out / "fixture.h").string() + '\n' + (out / "fixture.pak").string() + '\n');
    Args build{command[0], command[1], source, out, ids, expected, dep,
               "--source-root", root, "--define", "enable_pdf=true"};
    execute(build, gn);
    const auto real_pack = readFile(out / "fixture.pak");
    const auto dependencies = readFile(dep);
    require(decode(real_pack, 900) == "visible\n" && dependencies.contains("shared/browser.html"),
            "The GRIT pack must preprocess enabled HTML and track sibling Chromium inputs");
    writeFile(test.out / "outside.html", "outside the root");
    writeFile(source, replace(fixture, "../shared/browser.html", "../../outside.html"));
    require(test.capture(build, gn, true).status != 0 &&
            readFile(out / "fixture.pak") == real_pack && readFile(dep) == dependencies,
            "A source outside Chromium must be rejected before replacing the pack");
    std::cout << "Qt WebEngine browser HTML, manifests, PNGs, and source dependencies passed\n";
}

constexpr std::string_view attributionMojomEnums[]{
    "debug_types", "os_registration_error", "registration_eligibility", "source_registration_error",
    "source_registration_time_config", "source_type", "trigger_data_matching", "trigger_registration_error",
};

void mojomEnumModules(const TestRun &test, const fs::path &gn)
{
    constexpr std::string_view relative = "components/attribution_reporting";
    const auto generated = gn / "gen" / relative;
    const auto command = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", fs::path("gen") / relative / "source_type.mojom-module"}, gn));
    const auto group = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", fs::path("gen") / relative / "debug_types.mojom-module"}, gn));
    require(command.size() >= 12 && group.size() == command.size() &&
            fs::path(command[0]).filename() == "qt_filc_mojo_files" && group[0] == command[0] &&
            command[1] == "parse-enum-mojom" && group[1] == command[1] && command[2] == "--input-root",
            "The attribution enum module actions must use the Fil-C parser");
    const auto source_dir = gn / command[3] / relative;
    const auto verifier = test.out / "verify-mojom-enums";
    execute({test.fil / "bin/fil++", "-std=c++23", "-O0", "-Wall", "-Wextra",
             test.root / "tests/webengine/mojom-enum-module.cpp", "-o", verifier});
    for (const auto name : attributionMojomEnums) {
        const auto filename = std::string(name) + ".mojom";
        execute({verifier, source_dir / filename, generated / (filename + "-module"),
                 fs::path(relative) / filename, "/"});
    }

    const auto source_root = test.out / "source directory";
    const auto nested_root = source_root / "nested";
    fs::create_directories(nested_root);
    const auto first = nested_root / "first.mojom";
    const auto second = nested_root / "second.mojom";
    const auto list = test.out / "files.rsp";
    const auto output = test.out / "generated";
    const auto first_output = output / "first.mojom-module";
    const auto second_output = output / "second.mojom-module";
    const std::string fixture = R"MOJOM(module fixture.mojom;
      enum Values {
        kNegative = -0x2,
        kNext,
        kHex = 0x20,
        kAfterHex,
        kDuplicateNumber = 0x20
      };
      enum Empty {
      };
    )MOJOM";
    writeFile(first, fixture);
    writeFile(second, fixture);
    writeFile(list, first.string() + '\n' + second.string() + '\n');
    const Args build{command[0], command[1], "--input-root", source_root, "--input-root", nested_root,
                    "--output-root", output, "--mojom-file-list", list, "--add-module-metadata",
                    "webui_module_path=/test"};
    execute(build, gn);
    execute({verifier, first, first_output, "first.mojom", "/test"});
    execute({verifier, second, second_output, "second.mojom", "/test"});
    const auto original = readFile(first_output);
    const auto other = readFile(second_output);
    const auto timestamp = fs::last_write_time(first_output);
    execute(build, gn);
    require(fs::last_write_time(first_output) == timestamp,
            "An identical Mojo module must preserve its timestamp");
    writeFile(first, replace(fixture, "0x20", "0x30"));
    writeFile(second, "module fixture.mojom; import \"outside.mojom\";");
    require(test.capture(build, gn, true).status != 0 && readFile(first_output) == original &&
            readFile(second_output) == other && fs::last_write_time(first_output) == timestamp,
            "Unsupported Mojom inputs must preserve all previous modules");
    writeFile(second, replace(fixture, "-0x2", "-128"));
    require(test.capture(build, gn, true).status != 0 && readFile(first_output) == original &&
            readFile(second_output) == other, "A reserved enum value must fail before changing outputs");
    std::cout << "Fil-C Mojom enums, serialized references, and incremental outputs passed\n";
}

void mojomGeometryModule(const TestRun &test, const fs::path &gn)
{
    const fs::path geometry = "gen/ui/gfx/geometry/mojom/geometry.mojom-module";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", geometry}, gn));
    require(command.size() >= 10 && fs::path(command[0]).filename() == "qt_filc_mojo_files" &&
            command[1] == "parse-struct-mojom", "Geometry must use the Fil-C Mojom parser");

    const auto verifier = test.out / "verify-mojom-structs";
    execute({test.fil / "bin/fil++", "-std=c++23", "-O0", "-Wall", "-Wextra",
             test.root / "tests/webengine/mojom-struct-module.cpp", "-o", verifier});
    const auto source = test.out / "packing.mojom";
    const auto list = test.out / "structures.rsp";
    const auto output = test.out / "gen";
    const auto module = output / "packing.mojom-module";
    writeFile(source, R"MOJOM(module fixture.mojom;
struct WideAndFlags {
  bool first;
  int64 payload;
  bool later;
  int16 middle;
  int8 last;
};
)MOJOM");
    writeFile(list, source.string() + '\n');
    const Args build{command[0], command[1], "--input-root", test.out, "--output-root", output,
                    "--mojom-file-list", list};
    execute(build, gn);
    execute({verifier, gn / geometry, module});

    const auto saved = readFile(module);
    const auto timestamp = fs::last_write_time(module);
    execute(build, gn);
    require(fs::last_write_time(module) == timestamp, "An identical Mojom struct preserves its timestamp");
    writeFile(source, "module fixture.mojom; struct Broken { Missing field; };");
    require(test.capture(build, gn, true).status != 0 && readFile(module) == saved,
            "An unsupported field type must preserve the previous module");
}

Args mojomBindingsCompiler(const TestRun &test, const fs::path &chromium, const fs::path &flags,
                           std::initializer_list<fs::path> generated)
{
    const auto support = flags / "gen";
    require(fs::is_regular_file(support / "base/debug/debugging_buildflags.h") &&
            fs::is_regular_file(support / "third_party/perfetto/build_config/perfetto_build_flags.h"),
            "Expected generated Chromium and Perfetto build flags");
    Args compile{test.fil / "bin/fil++", "-std=c++23", "-DNDEBUG", "-O0", "-Wall", "-Wextra",
                 "-Wno-unused-parameter", "-ffunction-sections", "-Wl,--gc-sections"};
    for (const auto &include : generated)
        compile.push_back("-I" + include.string());
    const fs::path partition = "base/allocator/partition_allocator/src";
    for (const auto &include : {chromium, support, chromium / partition, support / partition,
                                chromium / "third_party/abseil-cpp", chromium / "third_party/perfetto/include",
                                support / "third_party/perfetto/build_config", support / "third_party/perfetto"})
        compile.push_back("-I" + include.string());
    return compile;
}

void mojomGeometryVariants(const TestRun &test, const fs::path &gn, const fs::path &flags)
{
    const fs::path stem = "gen/ui/gfx/geometry/mojom/geometry.mojom";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", stem.string() + ".h"}, gn));
    require(command.size() > 3 && command[1] == "generate-variant-geometry-mojom" &&
            command[2] == "--input-root",
            "Expected the direct Fil-C geometry variant generator");
    const auto chromium = (gn / command[3]).lexically_normal();
    execute({"ninja", "-C", gn, stem.string() + ".cc", stem.string() + "-blink.cc",
             stem.string() + "-shared.cc", stem.string() + "-shared-message-ids.h",
             "gen/mojo/public/cpp/bindings/mojo_buildflags.h"});
    auto compile = mojomBindingsCompiler(test, chromium, flags, {gn / "gen"});
    std::erase(compile, "-Wl,--gc-sections");
    compile.insert(compile.end(), {"-fsyntax-only", "-DBLINK_MOJO_IMPL=1",
                                   "-I" + (chromium / "third_party/icu/source/common").string()});
    compile.insert(compile.end(), {test.root / "tests/webengine/mojom-geometry-variants.cpp",
                                   gn / (stem.string() + ".cc"),
                                   gn / (stem.string() + "-blink.cc"),
                                   gn / (stem.string() + "-shared.cc")});
    execute(compile);
    std::cout << "Mojom geometry ordinary and Blink wrapper compile checks passed\n";
}

void mojomEnumBindings(const TestRun &test, const fs::path &gn, const fs::path &flags)
{
    const fs::path relative = "components/attribution_reporting";
    const auto output_root = gn / "gen";
    const auto directory = output_root / relative;
    const auto command = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", fs::path("gen") / relative / "source_type.mojom-shared.h"}, gn));
    require(command.size() == 10 && fs::path(command[0]).filename() == "qt_filc_mojo_files" &&
            command[1] == "generate-shared-enum-mojom" && command[2] == "--input-root",
            "The attribution shared C++ bindings must use the Fil-C generator");
    const auto chromium = (gn / command[3]).lexically_normal();

    const auto fixture = test.out / "alias.mojom";
    const auto fixture_output = test.out / "gen";
    const auto list = test.out / "files.rsp";
    const std::string source = R"MOJOM(module fixture.mojom;
      enum Alias {
        kFirst = -1,
        kSame = -1,
        kZero,
        kLast = 8,
      };
    )MOJOM";
    writeFile(fixture, source);
    writeFile(list, fixture.string() + '\n');
    const Args generate{command[0], command[1], "--input-root", test.out,
                        "--output-root", fixture_output, "--mojom-file-list", list};
    execute(generate, gn);
    const auto header = fixture_output / "alias.mojom-data-view.h";
    const auto previous = readFile(header);
    const auto timestamp = fs::last_write_time(header);
    execute(generate, gn);
    require(fs::last_write_time(header) == timestamp, "Identical enum headers must keep their timestamps");
    writeFile(fixture, replace(source, "kLast", "kMaxValue"));
    require(test.capture(generate, gn, true).status != 0 && readFile(header) == previous,
            "A conflicting generated enum member must preserve the existing bindings");

    const auto runtime = test.out / "mojo-enum-runtime";
    auto compile = mojomBindingsCompiler(test, chromium, flags, {output_root, fixture_output});
    for (const auto name : attributionMojomEnums) {
        const auto prefix = std::string(name) + ".mojom";
        for (const auto *ext : {"-data-view.h", "-features.h", "-params-data.h", "-send-validation.h",
                                "-shared-internal.h", "-shared.h", "-shared.cc"}) {
            require(fs::is_regular_file(directory / (prefix + ext)), "Missing generated enum binding");
        }
        compile.push_back(directory / (prefix + "-shared.cc"));
    }
    compile.insert(compile.end(), {fixture_output / "alias.mojom-shared.cc",
                   test.root / "tests/webengine/mojom-enum-bindings.cpp", "-o", runtime});
    execute(compile);
    execute({runtime});
}

void mojomEnumVariants(const TestRun &test, const fs::path &gn, const fs::path &flags)
{
    const fs::path output = "gen/components/attribution_reporting";
    const auto commandFor = [&](std::string_view suffix, std::string_view mode) {
        const auto target = output / ("source_type.mojom" + std::string(suffix));
        const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
        require(command.size() >= 10 && fs::path(command[0]).filename() == "qt_filc_mojo_files" &&
                command[1] == mode && command[2] == "--input-root",
                "The C++ enum variant and message-ID bindings must use Fil-C");
        return command;
    };
    const auto ordinary = commandFor(".h", "generate-variant-enum-mojom");
    const auto blink = commandFor("-blink.h", "generate-variant-enum-mojom");
    const auto messages = commandFor("-shared-message-ids.h", "generate-enum-message-ids");
    require(ordinary.size() == 10 && messages.size() == 10 && blink.size() == 12 &&
            blink[10] == "--variant" && blink[11] == "blink",
            "Only the Blink variant should receive the Blink option");
    const auto chromium = (gn / ordinary[3]).lexically_normal();
    auto compile = mojomBindingsCompiler(test, chromium, flags, {gn / "gen"});
    for (const auto name : attributionMojomEnums) {
        const auto prefix = std::string(name) + ".mojom";
        for (const auto *variant : {"", "-blink"}) {
            for (const auto *ext : {".h", ".cc", "-forward.h", "-test-utils.h", "-import-headers.h"}) {
                require(fs::is_regular_file(gn / output / (prefix + variant + ext)),
                        "Missing ordinary or Blink enum wrapper");
            }
            compile.push_back(gn / output / (prefix + variant + ".cc"));
        }
        const auto ids = readFile(gn / output / (prefix + "-shared-message-ids.h"));
        require(ids.contains("namespace attribution_reporting::mojom::messages {\n}") &&
                !ids.contains("enum class"),
                "The message-ID namespace for an import-free enum module must be empty");
    }
    const auto runtime = test.out / "mojom-variants";
    compile.insert(compile.end(), {test.root / "tests/webengine/mojom-enum-variants.cpp",
                   "-o", runtime});
    execute(compile);
    execute({runtime});
}

void mojomPlatformEnums(const TestRun &test, const fs::path &gn, const fs::path &flags)
{
    const std::string integrity = "gen/services/network/public/mojom/integrity_algorithm.mojom";
    const auto command = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", integrity + "-blink.h"}, gn));
    require(command.size() >= 10 && fs::path(command[0]).filename() == "qt_filc_mojo_files" &&
            command[1] == "generate-variant-enum-mojom" && command[2] == "--input-root",
            "The network Blink bindings must use the Fil-C enum generator");
    const std::string storage = "gen/services/network/public/mojom/storage_access_api.mojom";
    const auto mapped = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", storage + "-blink.h"}, gn));
    require(mapped.size() >= 12 && mapped[0] == command[0] && mapped[1] == command[1] &&
            std::ranges::find(mapped, "--typemap") != mapped.end(),
            "The mapped storage-access enum must use the Fil-C generator and its typemap");
    execute({"ninja", "-C", gn, integrity + ".h", integrity + "-blink.h",
             storage + ".h", storage + "-blink.h",
             "gen/content/public/common/media_playback_renderer_type.mojom.h",
             "gen/ui/color/scheme_variant.mojom.h",
             "gen/mojo/public/cpp/bindings/mojo_buildflags.h"});
    const auto chromium = (gn / command[3]).lexically_normal();
    const auto runtime = test.out / "mojom-platform-enums";
    auto compile = mojomBindingsCompiler(test, chromium, flags, {gn / "gen"});
    compile.insert(compile.end(), {test.root / "tests/webengine/mojom-platform-enums.cpp", "-o", runtime});
    execute(compile);
    execute({runtime});
}

void mojomUiEnums(const TestRun &test, const fs::path &gn, const fs::path &flags)
{
    const fs::path relative = "ui/base/mojom";
    const auto output = gn / "gen" / relative;
    const auto command = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", fs::path("gen") / relative / "window_show_state.mojom-module"}, gn));
    require(command.size() == 10 && fs::path(command[0]).filename() == "qt_filc_mojo_files" &&
            command[1] == "parse-enum-mojom" && command[2] == "--input-root",
            "The UI enum module action must use the Fil-C parser");
    const auto chromium = (gn / command[3]).lexically_normal();
    const auto verifier = test.out / "verify-mojom-ui-enums";
    execute({test.fil / "bin/fil++", "-std=c++23", "-O0", "-Wall", "-Wextra",
             test.root / "tests/webengine/mojom-enum-module.cpp", "-o", verifier});
    const std::string_view sources[]{"dialog_button", "menu_source_type", "window_show_state"};
    for (const auto name : sources) {
        const auto filename = std::string(name) + ".mojom";
        execute({verifier, chromium / relative / filename, output / (filename + "-module"),
                 relative / filename, ""});
    }

    const auto fixture = test.out / "versioned.mojom";
    const auto list = test.out / "files.rsp";
    const auto generated = test.out / "generated";
    const auto output_file = generated / "versioned.mojom-module";
    const std::string valid = R"MOJOM(module fixture.mojom;
      [Stable, Extensible]
      enum Versioned {
        kZero = 0,
        [Default] kFallback = 5,
        [MinVersion=2] kLater = 9,
      };
    )MOJOM";
    writeFile(fixture, valid);
    writeFile(list, fixture.string() + '\n');
    const Args build{command[0], command[1], "--input-root", test.out,
                     "--output-root", generated, "--mojom-file-list", list};
    execute(build, gn);
    execute({verifier, fixture, output_file, "versioned.mojom", ""});
    const auto original = readFile(output_file);
    const std::pair<std::string_view, std::string_view> invalid[]{
        {"Stable, Extensible", "Stable"},
        {"[Default] kFallback", "kFallback"},
        {"[MinVersion=2] kLater", "[Default] kLater"},
        {"MinVersion=2", "MinVersion=-1"},
    };
    for (const auto &[from, to] : invalid) {
        writeFile(fixture, replace(valid, from, to));
        require(test.capture(build, gn, true).status != 0 && readFile(output_file) == original,
                "Invalid enum attributes must preserve the existing module");
    }

    auto compile = mojomBindingsCompiler(test, chromium, flags, {gn / "gen"});
    auto compile_objects = compile;
    std::erase(compile_objects, std::string("-Wl,--gc-sections"));
    compile_objects.push_back("-c");
    for (const auto name : sources) {
        const auto stem = std::string(name) + ".mojom";
        for (const auto *suffix : {".cc", "-blink.cc", "-shared.cc"}) {
            auto arguments = compile_objects;
            arguments.insert(arguments.end(), {output / (stem + suffix), "-o",
                             test.out / (stem + suffix + ".o")});
            execute(arguments);
        }
    }
    const auto runtime = test.out / "mojom-ui-enum-runtime";
    compile.insert(compile.end(), {test.root / "tests/webengine/mojom-ui-enums.cpp", "-o", runtime});
    execute(compile);
    execute({runtime});
}

void mojomAxEnums(const TestRun &test, const fs::path &gn)
{
    const std::string relative = "ui/accessibility/ax_enums.mojom";
    const auto output = "gen/" + relative;
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", output + "-module"}, gn));
    require(command.size() == 10 && fs::path(command[0]).filename() == "qt_filc_mojo_files" &&
            command[1] == "parse-enum-mojom" && command[2] == "--input-root",
            "Accessibility Mojom enums must invoke the Fil-C parser");
    const auto ids = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", output + "-shared-message-ids.h"}, gn));
    require(ids.size() == 10 && ids[0] == command[0] && ids[1] == "generate-enum-message-ids" &&
            readFile(gn / (output + "-shared-message-ids.h")).contains(
                "namespace ax::mojom::messages {\n}  // namespace ax::mojom::messages"),
            "Accessibility enum message IDs must be generated by Fil-C");
    const auto verifier = test.out / "verify-ax-enums";
    execute({test.fil / "bin/fil++", "-std=c++23", "-O0", "-Wall", "-Wextra",
             test.root / "tests/webengine/mojom-enum-module.cpp", "-o", verifier});
    execute({verifier, gn / command[3] / relative, gn / (output + "-module"), relative, ""});

    const auto fixture = test.out / "aliases.mojom";
    const auto sourceList = test.out / "files.rsp";
    const auto generated = test.out / "generated";
    const auto module = generated / "aliases.mojom-module";
    const std::string correct = R"MOJOM(module fixture.mojom;
      [Stable, Extensible, Uuid="d258eb73-e0cc-490c-b881-80ee11d3fec2"]
      enum Accessibility {
        [Default]kBase = 10,
        [MinVersion=2] kAlias = kBase,
        kNext,
        kAliasAgain = kAlias,
      };
    )MOJOM";
    writeFile(fixture, correct);
    writeFile(sourceList, fixture.string() + '\n');
    const Args generate{command[0], command[1], "--input-root", test.out,
                        "--output-root", generated, "--mojom-file-list", sourceList};
    execute(generate, gn);
    execute({verifier, fixture, module, "aliases.mojom", ""});
    const auto previous = readFile(module);
    const std::pair<std::string_view, std::string_view> invalid[]{
        {"kAlias = kBase", "kAlias = kNext"},
        {"kAlias = kBase", "kAlias = kAlias"},
        {"kAlias = kBase", "kAlias = kUnknown"},
        {"d258eb73-e0cc-490c-b881-80ee11d3fec2", "d258eb73-e0cc-490c-b881-80ee11d3feg2"},
        {"Stable, Extensible,", "Stable, Uuid=\"d258eb73-e0cc-490c-b881-80ee11d3fec2\", Extensible,"},
    };
    for (const auto &[from, to] : invalid) {
        writeFile(fixture, replace(correct, from, to));
        require(test.capture(generate, gn, true).status != 0 && readFile(module) == previous,
                "Invalid accessibility enum aliases or UUIDs must preserve the module");
    }
    std::cout << "Accessibility enum UUIDs, alias identity, implicit values, and message IDs passed\n";
}

void mojomAxBindings(const TestRun &test, const fs::path &sharedGn, const fs::path &ordinaryGn,
                     const fs::path &blinkGn, const fs::path &flags)
{
    const fs::path relative = "ui/accessibility/ax_enums.mojom";
    const auto action = [&](const fs::path &gn, std::string_view suffix, std::string_view mode,
                            std::string_view exportAttribute) {
        const auto target = fs::path("gen") / (relative.string() + std::string(suffix));
        const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
        require(command.size() >= 14 && fs::path(command[0]).filename() == "qt_filc_mojo_files" &&
                command[1] == mode && command[2] == "--input-root" &&
                std::ranges::search(command, std::array<std::string_view, 4>{
                    "--export_attribute", exportAttribute, "--export_header", "base/component_export.h"
                }).begin() != command.end(),
                "Accessibility C++ bindings must use Fil-C and retain the component export options");
        return command;
    };
    const auto shared = action(sharedGn, "-shared.h", "generate-shared-enum-mojom",
                               "COMPONENT_EXPORT(UI_ACCESSIBILITY_AX_MOJOM_SHARED)");
    action(ordinaryGn, ".h", "generate-variant-enum-mojom",
           "COMPONENT_EXPORT(UI_ACCESSIBILITY_AX_MOJOM)");
    action(blinkGn, "-blink.h", "generate-variant-enum-mojom",
           "COMPONENT_EXPORT(UI_ACCESSIBILITY_AX_MOJOM_BLINK)");
    const auto chromium = (sharedGn / shared[3]).lexically_normal();
    const auto compile = mojomBindingsCompiler(
            test, chromium, flags, {sharedGn / "gen", ordinaryGn / "gen", blinkGn / "gen"});
    const auto fixture = test.root / "tests/webengine/mojom-ax-bindings.cpp";
    const auto library = test.out / "libaccessibility-enums.so";
    const auto source = sharedGn / "gen" / (relative.string() + "-shared.cc");
    auto component = compile;
    component.insert(component.end(), {"-fPIC", "-fvisibility=hidden", "-shared",
            "-DCOMPONENT_BUILD", "-DIS_UI_ACCESSIBILITY_AX_MOJOM_SHARED_IMPL=1",
            "-DQT_FILC_AX_TRACE_FIXTURE", source, fixture, "-o", library});
    execute(component);

    const auto exports = test.output({"nm", "-D", "--defined-only", library});
    size_t streamOperators = 0;
    size_t traceAdapters = 0;
    std::istringstream symbols(exports);
    for (std::string symbol; std::getline(symbols, symbol);) {
        // The pizlonated_ entries are the Fil-C dynamic call entry points.
        if (symbol.contains(" pizlonated__ZN2ax5mojomlsE"))
            ++streamOperators;
        if (symbol.contains(" pizlonated__ZN8perfetto17TraceFormatTraitsIN2ax5mojom") &&
            symbol.contains("14WriteIntoTrace"))
            ++traceAdapters;
    }
    require(streamOperators == 45 && traceAdapters == 45,
            "All 45 accessibility enums must export both streaming and tracing");
    require(!exports.contains(" pizlonated__ZN2ax5mojom12RoleToString"),
            "Internal accessibility string helpers must have no public call entry point");

    auto variantCompile = compile;
    std::erase(variantCompile, std::string("-Wl,--gc-sections"));
    variantCompile.insert(variantCompile.end(), {"-DCOMPONENT_BUILD", "-c"});
    auto blinkCompile = variantCompile;
    variantCompile.insert(variantCompile.end(), {ordinaryGn / "gen" / (relative.string() + ".cc"),
                                                "-o", test.out / "ordinary.o"});
    blinkCompile.insert(blinkCompile.end(), {blinkGn / "gen" / (relative.string() + "-blink.cc"),
                                            "-o", test.out / "blink.o"});
    execute(variantCompile);
    execute(blinkCompile);
    auto consumer = compile;
    const auto runtime = test.out / "accessibility-enum-component";
    consumer.insert(consumer.end(), {"-DCOMPONENT_BUILD", fixture, library,
                                     test.out / "ordinary.o", test.out / "blink.o", "-o", runtime});
    execute(consumer);
    execute({runtime});
}

void gritResourceIds(const TestRun &test, const fs::path &gn)
{
    const std::string target = "gen/tools/gritsettings/default_resource_ids";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 4 && fs::path(command[0]).filename() == "qt_filc_grit_resource_ids" &&
            command[2] == target, "GRIT resource ID assignment must invoke Fil-C directly");

    const auto root = test.out / "GRIT fixture";
    const auto resources = root / "resources";
    const auto input = root / "settings/resource_ids.spec";
    const auto extra = resources / "details/extra.grdp";
    const auto nested = extra.parent_path() / "nested/other.grdp";
    const auto grd = resources / "a.grd";
    const auto output = root / "generated/ids";
    const auto depfile = root / "generated/ids.d";
    fs::create_directories(input.parent_path());
    fs::create_directories(nested.parent_path());
    fs::create_directories(output.parent_path());
    const std::string spec = R"({
  "SRCDIR": "../resources",
  # The first group owns two resource types.
  "a.grd": {"includes": [100], "messages": [110]},
  "b.grd": {"META": {"sizes": {"messages": [12, 6]}}, "messages": [200]},
  "missing.grd": {"messages": [100]},
  "<(SHARED_INTERMEDIATE_DIR)/joined.grd": {
    "META": {"join": 2, "sizes": {"messages": [1]}}, "messages": [400],
  },
  "aligned.grd": {"META": {"align": 100}, "messages": [500]},
}
)";
    writeFile(input, spec);
    writeFile(grd, "<grit><release><includes><include name='A'/>"
                   "<part file='details/extra.grdp'/></includes><messages><if expr='False'>"
                   "<message name='M1'>first</message></if></messages></release></grit>");
    std::string contents = "<grit-part><include name='B'/><part file='nested/other.grdp'/>";
    for (int i = 0; i < 9; ++i)
        contents += "<include name='A'/>";
    writeFile(extra, contents + "</grit-part>");
    writeFile(nested, "<grit-part><include name='C'/></grit-part>");
    const Args generate{command[0], input, output, depfile};
    execute(generate, output.parent_path());
    const auto ids = readFile(output);
    const auto dependencies = readFile(depfile);
    require(ids.starts_with("# GENERATED FILE.\n# Edit $SRCDIR/../settings/resource_ids.spec instead.\n") &&
            ids.contains("\"SRCDIR\": '../resources'") &&
            ids.contains("# The first group owns two resource types.") &&
            ids.contains("\"a.grd\": {\"includes\": [100], \"messages\": [110]}") &&
            ids.contains("\"messages\": [120]}") && ids.contains("\"missing.grd\": {\"messages\": [100]}") &&
            ids.contains("\"messages\": [150],") &&
            ids.contains("\"aligned.grd\": {\"META\": {\"align\": 100}, \"messages\": [200]}"),
            "GRIT changed a group start, branch join, quota, source path, or original comment");
    require(dependencies.contains("/a.grd") && dependencies.contains("/details/extra.grdp") &&
            dependencies.contains("/details/nested/other.grdp") && !dependencies.contains("missing.grd"),
            "The GRIT depfile must include the XML fragments actually read");
    const auto analyze = test.output({command[0], "--analyze-inputs", input}, gn);
    require(analyze == grd.string() + "\n" + extra.string() + "\n" + nested.string(),
            "GN analysis must see the same sorted XML inputs");
    const auto stamp = fs::last_write_time(output) - std::chrono::hours(24);
    fs::last_write_time(output, stamp);
    execute(generate, output.parent_path());
    require(fs::last_write_time(output) == stamp, "Unchanged GRIT resource IDs were rewritten");
    writeFile(nested, "<grit-part><include name='broken'></grit-part>");
    require(test.capture(generate, output.parent_path(), true).status != 0 && readFile(output) == ids &&
            readFile(depfile) == dependencies && fs::last_write_time(output) == stamp,
            "Malformed XML must preserve both generated files");
    std::string grown = "<grit-part><include name='C'/>";
    for (int i = 0; i < 10; ++i)
        grown += "<include name='Extra" + std::to_string(i) + "'/>";
    writeFile(nested, grown + "</grit-part>");
    execute(generate, output.parent_path());
    require(readFile(output).contains("\"a.grd\": {\"includes\": [100], \"messages\": [120]}") &&
            readFile(output).contains("\"b.grd\": {\"META\": {\"sizes\": {\"messages\": [12, 6]}}, \"messages\": [130]}") &&
            readFile(depfile) == dependencies, "Growing a nested part must update following resource groups");
    std::cout << "GRIT resource ID quotas, joins, XML dependencies, and incremental outputs passed\n";
}

void gritPreprocess(const TestRun &test, const fs::path &gn)
{
    const std::string target = "gen/chrome/browser/resources/app_settings/preprocessed/app.css";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() > 8 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "grit-preprocess", "Grit conditional preprocessing must invoke Fil-C directly");

    const auto input = test.out / "Grit source";
    const auto output = test.out / "Grit output";
    const auto manifest = test.out / "manifests/result.json";
    fs::create_directories(input / "nested");
    fs::create_directories(output / "nested");
    const auto css = input / "nested/conditional.css";
    writeFile(css,
            "before\r\n"
            "<if expr=\"is_linux and (pp_if('feature') or qualified == 'yes')\">"
            "kept<if expr='not is_posix'>skip</if>"
            "<if expr=\"'feature' in defs and pp_ifdef('feature')\">!</if></if>\r\n"
            "<if expr='False'><if expr='not_defined'>skip</if></if>\r\n"
            "/* <if \"legacy\">unchanged</if> */\r\n"
            "<if expr=\"defs['qualified'] == 'yes' and os != 'win32'\">equal</if>\r\n");
    writeFile(input / "clean.css", "unchanged\n");
    fs::create_hard_link(input / "clean.css", output / "clean.css");
    const auto generated = output / "nested/conditional.css";
    const Args run{command[0], command[1], "--in-folder", input, "--out-folder", output,
                   "--in-files", "nested/conditional.css", "clean.css",
                   "-D", "feature=true", "--defines", "qualified = yes",
                   "-E", "root_gen_dir=unused", "-E", "EXTRA=unused",
                   "--target", "linux", "--out-manifest", manifest};
    execute(run, gn);
    const std::string expected = "before\nkept!\n\n/* <if \"legacy\">unchanged</if> */\nequal\n";
    require(readFile(generated) == expected &&
            readFile(output / "clean.css") == "unchanged\n" &&
            !fs::equivalent(input / "clean.css", output / "clean.css"),
            "Grit must preserve selected content, normalize newlines and detach hardlinked output");
    require(readFile(manifest) == "{\"base_dir\": \"" + output.string() +
            "\", \"files\": [\"nested/conditional.css\", \"clean.css\"]}",
            "The preprocessing manifest must preserve output path and input order");
    const auto stamp = fs::last_write_time(generated) - std::chrono::hours(24);
    fs::last_write_time(generated, stamp);
    execute(run, gn);
    require(fs::last_write_time(generated) == stamp, "Unchanged preprocessed output was rewritten");

    writeFile(input / "nested/template.html.js", "A<if \n expr=\"is_win\">\nremoved\n</if>B");
    writeFile(input / "module.js", "A<if expr='is_win'>\nremoved\n</if>B");
    writeFile(output / "module.ts", "stale");
    execute({command[0], command[1], "--in-folder", input, "--out-folder", output,
             "--in-files", "nested/template.html.js", "module.js", "-t", "linux",
             "--enable_removal_comments"}, gn);
    require(readFile(output / "nested/template.html.js") == "A<!--grit-removed-lines:3-->B" &&
            readFile(output / "module.js") == "A/*grit-removed-lines:2*/B" &&
            !fs::exists(output / "module.ts"), "Grit must emit removal comments and delete stale TypeScript");

    writeFile(css, "<if expr='True'>missing end");
    const auto failure = test.capture(run, gn, true);
    require(failure.status != 0 && failure.text.contains("conditional.css") &&
            readFile(generated) == expected && fs::last_write_time(generated) == stamp,
            "Unmatched Grit tags must fail without replacing previous outputs");
    std::cout << "Grit conditional preprocessing, manifests, line markers and incremental outputs passed\n";
}

void webUiHtml(const TestRun &test, const fs::path &gn)
{
    const std::string target =
            "gen/chrome/browser/resources/access_code_cast/preprocessed/access_code_cast.html.ts";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() >= 8 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "webui-html-wrapper", "WebUI HTML wrappers must use the Fil-C generator");

    const auto source = test.out / "HTML sources";
    const auto output = test.out / "HTML wrappers";
    fs::create_directories(source / "nested");
    const auto input = source / "nested/my_panel.html";
    writeFile(input, "<!-- #html_wrapper_imports_start\r\n"
            "import {when} from './helpers.js';\r\n"
            "#html_wrapper_imports_end -->\r\n"
            "<div>${this.title}</div>\r\n");
    writeFile(source / "nested/my_panel.ts", "import {LitElement} from '//resources/lit/v3_0/lit.rollup.js';");
    writeFile(source / "nested/icons_lit.html", "<!-- Uses the paired icon set -->\n");
    writeFile(source / "nested/icons.html", "<iron-iconset-svg name=\"demo\"></iron-iconset-svg>\n");
    const auto generated = output / "nested/my_panel.html.ts";
    const Args run{command[0], command[1], "--in_folder", source, "--out_folder", output,
                   "--in_files", "nested/my_panel.html", "nested/icons_lit.html",
                   "--template", "detect", "--scheme", "chrome"};
    execute(run, gn);
    const std::string expected =
            "import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';\n"
            "import type {MyPanelElement} from './my_panel.js';\n"
            "import {when} from './helpers.js';\n\n"
            "export function getHtml(this: MyPanelElement) {\n"
            "  return html`<!--_html_template_start_--><div>${this.title}</div><!--_html_template_end_-->`;\n"
            "}";
    require(readFile(generated) == expected, "Lit detection must retain imports and template bindings");
    const auto icons = readFile(output / "nested/icons_lit.html.ts");
    require(icons.contains("chrome://resources/cr_elements/cr_icon/cr_iconset.js") &&
            icons.contains("<cr-iconset name=\"demo\"></cr-iconset>") &&
            !icons.contains("iron-iconset-svg"), "Lit icons must use the paired Polymer icon source");
    const auto stamp = fs::last_write_time(generated) - std::chrono::hours(24);
    fs::last_write_time(generated, stamp);
    execute(run, gn);
    require(fs::last_write_time(generated) == stamp, "An unchanged HTML wrapper was rewritten");

    writeFile(source / "native.html", "<style media=\"screen\">\n  /* spacing */ .child  .label {color: red;}\n"
            "</style><style>\n  .second {color: blue;}\n</style><p>Plain</p>\n");
    writeFile(source / "native.js", "export const native = true;\n");
    execute({command[0], command[1], "--in_folder", source, "--out_folder", output,
             "--in_files", "native.html", "--template", "detect", "--minify", "--use_js"}, gn);
    const auto native = readFile(output / "native.html.js");
    require(native.contains("import {getTrustedHTML} from '//resources/js/static_types.js';") &&
            native.contains("<style media=\"screen\">.child .label {color: red;}</style>") &&
            native.contains("<style>\n  .second {color: blue;}\n</style>"),
            "Native JavaScript wrappers must compact only the first inline style");

    writeFile(input, "<div>Changed but should not publish</div>");
    fs::remove(source / "nested/icons.html");
    const auto failure = test.capture(run, gn, true);
    require(failure.status != 0 && failure.text.contains("icons.html") &&
            readFile(generated) == expected && fs::last_write_time(generated) == stamp,
            "Missing icon sources must fail before replacing existing wrappers");
    std::cout << "WebUI HTML template detection, Lit imports, icon conversion and incremental outputs passed\n";
}

void blinkNames(const TestRun &test, const fs::path &gn)
{
    const std::string target = "gen/third_party/blink/renderer/core/event_type_names.h";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 5 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "blink-make-names", "Blink name tables must use the Fil-C generator");

    const auto input = test.out / "sample names.json5";
    const auto output = test.out / "generated names";
    const auto header = output / "sample names.h";
    const auto source = output / "sample names.cc";
    const Args generate{command[0], command[1], output, "third_party/blink/renderer/core", input};
    writeFile(input, R"({
  // Preserve symbol spelling separately from Atom contents.
  metadata: {namespace: 'test_names', export: 'CORE_EXPORT', suffix: 'Modules', allowDuplicates: true},
  data: ['cssParser', 'cssParser', 'DOMActivate', {name: 'alpha', Symbol: 'kZeta', ImplementedAs: 'Display'},],
})");
    execute(generate, gn);
    const auto h = readFile(header);
    const auto cc = readFile(source);
    require(h.contains("#include \"third_party/blink/renderer/core/core_export.h\"") &&
            h.contains("CORE_EXPORT extern const AtomicString& kCSSParser;") &&
            h.contains("CORE_EXPORT extern const AtomicString& kDOMActivate;") &&
            h.contains("constexpr unsigned kModulesNamesCount = 3;") &&
            h.contains("CORE_EXPORT void InitModules();"),
            "Blink name tables must preserve native symbol conventions, exports and suffixes");
    require(cc.contains("#include \"third_party/blink/renderer/core/sample names.h\"") &&
            cc.contains("modulesnames_storage)[1]") &&
            cc.contains("{ \"DOMActivate\", 11 }") && cc.contains("{ \"Display\", 7 }"),
            "Blink name tables must keep entries and their storage in original-name order");
    const auto before = fs::last_write_time(header) - std::chrono::hours(24);
    fs::last_write_time(header, before);
    execute(generate, gn);
    require(fs::last_write_time(header) == before, "Unchanged Blink names were rewritten");

    writeFile(input, "{metadata:{namespace:'test_names'}, data:['duplicate','duplicate']}");
    const auto failure = test.capture(generate, gn, true);
    require(failure.status != 0 && failure.text.contains("duplicate") &&
            readFile(header) == h && readFile(source) == cc && fs::last_write_time(header) == before,
            "Duplicate Blink names must fail before replacing existing outputs");
    std::cout << "Blink name casing, exports, duplicate validation and incremental writes passed\n";
}

void blinkMediaFeatures(const TestRun &test, const fs::path &gn)
{
    const std::string dir = "gen/third_party/blink/renderer/core/css/";
    const auto names = splitCommand(test.output({"ninja", "-t", "commands", "-s", dir + "media_feature_names.h"}, gn));
    const auto features = splitCommand(test.output({"ninja", "-t", "commands", "-s", dir + "media_features.h"}, gn));
    require(names.size() == 5 && features.size() == 5 &&
            fs::path(names[0]).filename() == "qt_filc_header_generators" &&
            names[0] == features[0] && names[1] == "blink-media-feature-names" &&
            features[1] == "blink-media-features" && names[4] == features[4],
            "Blink media feature rules must use Fil-C with the same JSON5 input");

    const auto source = test.out / "media_feature_names.json5";
    const auto output = test.out / "media generator";
    const auto nameHeader = output / "media_feature_names.h";
    const auto featureHeader = output / "media_features.h";
    const Args generateNames{names[0], names[1], output, "third_party/blink/renderer/core/css", source};
    const Args generateFeatures{features[0], features[1], output, "third_party/blink/renderer/core/css", source};
    writeFile(source, R"({
        metadata: {namespace: 'media_feature_names', export: 'CORE_EXPORT'},
        data: ['width', '-webkit-transform-3d', '-webkit-min-device-pixel-ratio', 'any-hover'],
    })");
    execute(generateNames, gn);
    execute(generateFeatures, gn);
    const auto generatedNames = readFile(nameHeader);
    const auto generatedFeatures = readFile(featureHeader);
    const auto data = readFile(output / "media_feature_names.cc");
    require(generatedNames.contains("CORE_EXPORT extern const AtomicString& kTransform3dMediaFeature;") &&
            generatedNames.contains("CORE_EXPORT extern const AtomicString& kMinDevicePixelRatioMediaFeature;") &&
            generatedNames.contains("constexpr unsigned kNamesCount = 4;") &&
            data.contains("{ \"-webkit-transform-3d\", 20 }") &&
            data.contains("{ \"-webkit-min-device-pixel-ratio\", 30 }"),
            "Legacy media features must omit the vendor prefix from symbols and retain it in the CSS name");
    const auto first = generatedFeatures.find("macro(media_feature_names::kWidth, Width)");
    const auto second = generatedFeatures.find("macro(media_feature_names::kTransform3d, Transform3d)");
    const auto third = generatedFeatures.find("macro(media_feature_names::kMinDevicePixelRatio, MinDevicePixelRatio)");
    const auto fourth = generatedFeatures.find("macro(media_feature_names::kAnyHover, AnyHover)");
    require(first != generatedFeatures.npos && first < second && second < third && third < fourth &&
            fourth != generatedFeatures.npos &&
            generatedFeatures.contains("CSS_MEDIAQUERY_NAMES_FOR_EACH_MEDIAFEATURE(macro)"),
            "The evaluator macro must retain JSON5 order and match the atom names");
    const auto stamp = fs::last_write_time(nameHeader) - std::chrono::hours(24);
    fs::last_write_time(nameHeader, stamp);
    fs::last_write_time(featureHeader, stamp);
    execute(generateNames, gn);
    execute(generateFeatures, gn);
    require(fs::last_write_time(nameHeader) == stamp && fs::last_write_time(featureHeader) == stamp,
            "Unchanged Blink media features were rewritten");

    writeFile(source, "{metadata:{namespace:'media_feature_names'}, data:['width','-webkit-width']}");
    require(test.capture(generateNames, gn, true).status != 0 &&
            test.capture(generateFeatures, gn, true).status != 0 &&
            readFile(nameHeader) == generatedNames && readFile(featureHeader) == generatedFeatures,
            "Ambiguous vendor aliases must fail before replacing a name table or evaluator macro");
    std::cout << "Blink media feature symbols, source order and incremental outputs passed\n";
}

void blinkAtRuleDescriptors(const TestRun &test, const fs::path &gn)
{
    const std::string dir = "gen/third_party/blink/renderer/core/css/parser/";
    const auto command = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", dir + "at_rule_descriptors.h"}, gn));
    require(command.size() == 4 && fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "blink-atrule-descriptors",
            "Blink at-rule descriptor generation must invoke Fil-C directly");

    const auto input = test.out / "at_rule_names.json5";
    const auto output = test.out / "generated descriptors";
    const auto header = output / "at_rule_descriptors.h";
    const auto implementation = output / "at_rule_descriptors.cc";
    const Args generate{command[0], command[1], output, input};
    writeFile(input, R"({
        parameters: {alias: {valid_type: 'str', default: ''}},
        data: [
            {name: 'font-feature-settings', alias: '-webkit-font-feature-settings'},
            {name: 'src'},
        ],
    })");
    execute(generate, gn);
    const auto names = readFile(header);
    const auto source = readFile(implementation);
    require(names.contains("Invalid = 0,") && names.contains("Variable = 1,") &&
            names.contains("FontFeatureSettings = 2,") && names.contains("Src = 3,") &&
            names.contains("const int numAtRuleDescriptors = 4;"),
            "At-rule descriptor IDs must preserve the reserved entries and source order");
    require(source.contains("name == \"-webkit-font-feature-settings\"") &&
            source.contains("name == \"font-feature-settings\"") &&
            !names.contains("WebkitFontFeatureSettings") &&
            source.contains("return CSSPropertyID::kFontFeatureSettings;") &&
            source.contains("case CSSPropertyID::kFontFeatureSettings:"),
            "Alias lookup must resolve to the canonical descriptor and CSS property ID");
    const auto stamp = fs::last_write_time(header) - std::chrono::hours(24);
    fs::last_write_time(header, stamp);
    fs::last_write_time(implementation, stamp);
    execute(generate, gn);
    require(fs::last_write_time(header) == stamp && fs::last_write_time(implementation) == stamp,
            "Unchanged Blink descriptor outputs were rewritten");

    writeFile(input, "{data: [{name: 'src'}, {name: 'syntax', alias: 'src'}]}");
    const auto failure = test.capture(generate, gn, true);
    require(failure.status != 0 && failure.text.contains("src") && readFile(header) == names &&
            readFile(implementation) == source, "Conflicting aliases must leave generated descriptors intact");
    std::cout << "Blink at-rule descriptors, canonical aliases and incremental outputs passed\n";
}

void blinkTries(const TestRun &test, const fs::path &gn)
{
    const std::string base = "gen/third_party/blink/renderer/core/";
    const auto action = [&](std::string_view file, std::string_view verb) {
        const auto args = splitCommand(test.output(
                {"ninja", "-t", "commands", "-s", base + std::string(file)}, gn));
        require(args.size() == 4 && fs::path(args[0]).filename() == "qt_filc_header_generators" &&
                args[1] == verb, "Blink lookup tries must invoke Fil-C directly");
        return args;
    };
    const auto units = action("css/css_primitive_value_unit_trie.cc", "blink-css-unit-trie");
    const auto tags = action("html_element_lookup_trie.h", "blink-html-tag-trie");
    const auto attrs = action("html_element_attribute_name_lookup_trie.h", "blink-html-attribute-trie");
    const auto output = test.out / "generated tries";
    const auto css = test.out / "units.json5";
    const auto html = test.out / "tags.json5";
    const auto attributes = test.out / "attrs.json5";
    writeFile(css, "{data: [{name:'em',unit_type:'kEms'}, {name:'ex',unit_type:'kExs'}]}");
    writeFile(html, R"({
        metadata: {namespace: 'HTML'},
        data: ['div', {name:'menuitem',runtimeEnabled:'MenuElements'},
                 {name:'permission',runtimeEnabled:'PermissionElement',runtimeFlagHasOriginTrial:true}],
    })");
    writeFile(attributes, "{metadata:{namespace:'HTML'}, data:['class','aria-label','aria-live']}");
    const Args generateUnits{units[0], units[1], output, css};
    const Args generateTags{tags[0], tags[1], output, html};
    const Args generateAttrs{attrs[0], attrs[1], output, attributes};
    execute(generateUnits, gn);
    execute(generateTags, gn);
    execute(generateAttrs, gn);
    const auto unitFile = output / "css_primitive_value_unit_trie.cc";
    const auto tagFile = output / "html_element_lookup_trie.cc";
    const auto attrFile = output / "html_element_attribute_name_lookup_trie.cc";
    const auto unitData = readFile(unitFile);
    const auto tagData = readFile(tagFile);
    const auto attrData = readFile(attrFile);
    require(unitData.contains("ToASCIILower") && unitData.contains("case 2:") &&
            unitData.contains("UnitType::kEms") && unitData.contains("UnitType::kExs") &&
            unitData.contains("UnitType::kUnknown"), "CSS unit branches must fold ASCII and retain values");
    require(tagData.contains("chars.subspan(0u)") &&
            tagData.contains("RuntimeEnabledFeatures::MenuElementsEnabled()") &&
            tagData.contains("HTMLTag::kPermissionOrUnknown") &&
            !tagData.contains("PermissionElementEnabled()") &&
            readFile(output / "html_element_lookup_trie.h").contains("LookupHtmlTag"),
            "HTML tags must preserve runtime gates and origin-trial tokens");
    require(attrData.contains("html_names::kAriaLabelAttr") &&
            attrData.contains("html_names::kAriaLiveAttr") && attrData.contains("return g_null_name;") &&
            !attrData.contains("ToASCIILower"), "HTML attribute lookup must preserve case and the null result");
    const auto stamp = fs::last_write_time(unitFile) - std::chrono::hours(24);
    fs::last_write_time(unitFile, stamp);
    execute(generateUnits, gn);
    require(fs::last_write_time(unitFile) == stamp, "Unchanged Blink trie was rewritten");
    writeFile(css, "{data: [{name:'em',unit_type:'not-an-identifier'}]}");
    require(test.capture(generateUnits, gn, true).status != 0 && readFile(unitFile) == unitData,
            "An invalid CSS unit identifier must leave the old trie intact");
    std::cout << "Blink CSS units, HTML tag feature gates, attribute names and incremental outputs passed\n";
}

void blinkColors(const TestRun &test, const fs::path &gn)
{
    const auto command = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s",
             "gen/third_party/blink/renderer/platform/color_data.cc"}, gn));
    require(command.size() == 4 &&
            fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "blink-color-data", "Blink named colors must invoke Fil-C directly");

    const auto input = test.out / "named colors.gperf";
    const auto output = test.out / "generated" / "color_data.cc";
    const Args generate{command[0], command[1], input, output};
    writeFile(input, "%readonly-tables\n%%\ngrey, 0xff808080\ntransparent, 0x00000000\n"
                     " blue , 0xff0000ff \n gray, 0xff808080\n%%\n");
    execute(generate, gn);
    const auto result = readFile(output);
    const auto blue = result.find("{\"blue\", 0xff0000ff}");
    const auto gray = result.find("{\"gray\", 0xff808080}");
    const auto grey = result.find("{\"grey\", 0xff808080}");
    require(blue < gray && gray < grey && grey < result.size() &&
            result.contains("{\"transparent\", 0x00000000}") &&
            result.contains("FindColor(std::string_view") &&
            result.contains("switch (name.size())"), "Blink color names or ARGB values changed");

    const auto stamp = fs::last_write_time(output) - std::chrono::hours(24);
    fs::last_write_time(output, stamp);
    execute(generate, gn);
    require(fs::last_write_time(output) == stamp, "Unchanged Blink color table was rewritten");
    for (const std::string_view invalid : {"%%\nblue, 0xff0000ff\n",
                                           "%%\nblue, 0x100000000\n%%\n",
                                           "%%\nblue, 0xff0000ff\nblue, 0xff808080\n%%\n"}) {
        writeFile(input, invalid);
        require(test.capture(generate, gn, true).status != 0 &&
                readFile(output) == result && fs::last_write_time(output) == stamp,
                "Invalid Blink color input must leave the old table intact");
    }
    std::cout << "Blink color dispatch, ARGB aliases, validation, and incremental output passed\n";
}

void blinkDeprecations(const TestRun &test, const fs::path &gn)
{
    const auto command = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s",
             "gen/third_party/blink/renderer/core/frame/deprecation/deprecation_info.cc"}, gn));
    require(command.size() == 4 &&
            fs::path(command[0]).filename() == "qt_filc_header_generators" &&
            command[1] == "blink-deprecation-info", "Blink deprecations must invoke Fil-C directly");

    const auto input = test.out / "deprecation data.json5";
    const auto output = test.out / "generated" / "deprecation_info.cc";
    const Args generate{command[0], command[1], input, output};
    writeFile(input, R"json({
        data: [
            {name: 'OldNotice', message: 'Skip this message.', web_features: ['kMain'],
                obsolete_to_be_removed_after_milestone: 150},
            {name: 'CurrentNotice', message: 'Use "new" at path C:\\test.',
                web_features: ['kMain', 'kAlias'], obsolete_to_be_removed_after_milestone: 0},
            {name: 'MetadataOnly', message: 'No feature is associated.'},
        ],
    })json");
    execute(generate, gn);
    const auto result = readFile(output);
    const auto mainFeature = result.find("case WebFeature::kMain:");
    const auto aliasFeature = result.find("case WebFeature::kAlias:");
    const auto notice = result.find(R"cpp("CurrentNotice", "Use \"new\" at path C:\\test.")cpp");
    require(mainFeature < aliasFeature && aliasFeature < notice && notice < result.size() &&
            !result.contains("OldNotice") && !result.contains("MetadataOnly") &&
            result.contains("DeprecationInfo::Invalid(feature)"),
            "Blink deprecation aliases, escaping, or obsolete filtering changed");

    const auto stamp = fs::last_write_time(output) - std::chrono::hours(24);
    fs::last_write_time(output, stamp);
    execute(generate, gn);
    require(fs::last_write_time(output) == stamp, "Unchanged Blink deprecations were rewritten");
    for (const std::string_view invalid : {
            "{data:[{name:'Dup',message:'duplicate',web_features:['kMain','kMain']}]}",
            "{data:[{name:'Invalid',message:'invalid enum',web_features:['x::kMain']}]}",
            "{data:[{name:'Invalid',message:'wrong type',web_features:['kMain'],"
            "obsolete_to_be_removed_after_milestone:'150'}]}"}) {
        writeFile(input, invalid);
        require(test.capture(generate, gn, true).status != 0 &&
                readFile(output) == result && fs::last_write_time(output) == stamp,
                "Invalid Blink deprecation data must leave the old output intact");
    }
    std::cout << "Blink deprecation aliases, obsolescence, escaping, and incremental output passed\n";
}

std::vector<std::string> blinkFeatureMojomFields(const fs::path &output, std::string_view type)
{
    const auto text = readFile(output);
    require(text.contains("\nmodule blink.mojom;\n"), "Unexpected Blink Mojom namespace");
    const auto declaration = "enum " + std::string(type) + " {\n";
    const auto start = text.find(declaration);
    require(start != text.npos, "Missing " + std::string(type) + " declaration");
    std::istringstream lines(text.substr(start + declaration.size()));
    std::vector<std::string> fields;
    for (std::string line; std::getline(lines, line);) {
        if (line == "};")
            return fields;
        if (line.empty() || line.starts_with("  //"))
            continue;
        require(line.starts_with("  k") && line.ends_with(','), "Unexpected Blink Mojom enum field");
        fields.push_back(line.substr(3, line.size() - 4));
    }
    throw std::runtime_error("Missing the end of a Blink Mojom enum");
}

void blinkFeatureMojom(const TestRun &test, const fs::path &runtimeGn, const fs::path &originGn)
{
    constexpr std::string_view runtimeTarget =
            "gen/third_party/blink/public/mojom/runtime_feature_state/runtime_feature.mojom";
    constexpr std::string_view originTarget =
            "gen/third_party/blink/public/mojom/origin_trials/origin_trial_feature.mojom";
    const auto action = [&](const fs::path &gn, std::string_view target, std::string_view mode) {
        const auto command = splitCommand(test.output(
                {"ninja", "-t", "commands", "-s", std::string(target)}, gn));
        require(command.size() == 5 &&
                fs::path(command[0]).filename() == "qt_filc_header_generators" &&
                command[1] == mode && command[4] == target,
                "Blink feature Mojom must invoke Fil-C directly");
        return command;
    };
    const auto runtime = action(runtimeGn, runtimeTarget, "blink-runtime-feature-mojom");
    const auto origin = action(originGn, originTarget, "blink-origin-trial-feature-mojom");

    // Independently read the field order from Chromium's pinned data array.
    std::vector<std::string> expectedRuntime;
    std::vector<std::string> expectedOrigin{"NonExisting"};
    std::istringstream rows(readFile(runtimeGn / runtime[2]));
    std::string feature;
    bool data = false;
    bool browser = false;
    bool trial = false;
    for (std::string line; std::getline(rows, line);) {
        if (!data) {
            data = line == "  data: [";
        } else if (line == "    {") {
            feature.clear();
            browser = false;
            trial = false;
        } else if (line.starts_with("      name: \"")) {
            const auto start = line.find('"') + 1;
            feature = line.substr(start, line.find('"', start) - start);
        } else if (line.starts_with("      browser_process_read_access: true")
                   || line.starts_with("      browser_process_read_write_access: true")) {
            browser = true;
        } else if (line.starts_with("      origin_trial_feature_name: \"")) {
            trial = !line.starts_with("      origin_trial_feature_name: \"\"");
        } else if (line == "    }," || line == "    }") {
            if (browser)
                expectedRuntime.push_back(feature);
            if (trial)
                expectedOrigin.push_back(feature);
        }
    }
    require(!expectedRuntime.empty() && expectedOrigin.size() > 1 &&
            blinkFeatureMojomFields(runtimeGn / runtimeTarget, "RuntimeFeature") == expectedRuntime &&
            blinkFeatureMojomFields(originGn / originTarget, "OriginTrialFeature") == expectedOrigin,
            "Blink feature Mojom fields differ from the source order or access and trial flags");

    const auto input = test.out / "features source.json5";
    const auto overrides = test.out / "features override.json5";
    const auto runtimeOutput = test.out / "runtime_feature.mojom";
    const auto originOutput = test.out / "origin_trial_feature.mojom";
    const Args generateRuntime{runtime[0], runtime[1], input, overrides, runtimeOutput};
    const Args generateOrigin{origin[0], origin[1], input, overrides, originOutput};
    writeFile(input, R"json({
        parameters: {browser_process_read_access: {default: true}},
        data: [
            {name: 'ZOriginal', origin_trial_feature_name: 'Shared'},
            {name: 'Replaced', origin_trial_feature_name: 'Removed'},
            {name: 'Both', browser_process_read_write_access: true, origin_trial_feature_name: 'Shared'},
            {name: 'Dependent', browser_process_read_access: false, depends_on: ['Both']},
            {name: 'ImpliedTrial', browser_process_read_access: false,
                implied_by: ['Both'], origin_trial_feature_name: 'Shared'},
            'AInherited',
        ],
    })json");
    writeFile(overrides, R"json({data: [
        {name: 'Replaced', browser_process_read_access: false},
        {name: 'Added', browser_process_read_access: false, browser_process_read_write_access: true,
            origin_trial_feature_name: 'Shared'},
    ]})json");
    execute(generateRuntime, runtimeGn);
    execute(generateOrigin, originGn);
    require(blinkFeatureMojomFields(runtimeOutput, "RuntimeFeature") ==
                std::vector<std::string>{"ZOriginal", "Both", "AInherited", "Added"} &&
            blinkFeatureMojomFields(originOutput, "OriginTrialFeature") ==
                std::vector<std::string>{"NonExisting", "ZOriginal", "Both", "ImpliedTrial", "Added"},
            "Blink Mojom defaults, override order, browser access, or direct trial membership changed");
    const auto previous = readFile(runtimeOutput);
    const auto stamp = fs::last_write_time(runtimeOutput) - std::chrono::hours(24);
    fs::last_write_time(runtimeOutput, stamp);
    execute(generateRuntime, runtimeGn);
    require(fs::last_write_time(runtimeOutput) == stamp, "Unchanged Blink Mojom output was rewritten");
    for (const std::string_view invalid : {
            "{data:[{name:'Added',depends_on:['Unknown']}]}",
            "{data:[{name:'Both',depends_on:['Dependent']}]}",
            "{data:[{name:'Added',implied_by:['Both']}]}",
            "{data:[{name:'Added',browser_process_read_access:'true'}]}",
            "{data:[{name:'Added'},{name:'Added'}]}"}) {
        writeFile(overrides, invalid);
        require(test.capture(generateRuntime, runtimeGn, true).status != 0 &&
                readFile(runtimeOutput) == previous && fs::last_write_time(runtimeOutput) == stamp,
                "Invalid Blink runtime features must preserve generated Mojom");
    }
    std::cout << "Verified " << expectedRuntime.size() << " runtime features and "
              << expectedOrigin.size() - 1 << " origin-trial features in Mojom order\n";
}

void blinkFeatureBindings(const TestRun &test, const fs::path &runtimeGn,
                          const fs::path &originGn, const fs::path &flags)
{
    const std::pair<fs::path, std::string> sources[]{
        {runtimeGn, "third_party/blink/public/mojom/runtime_feature_state/runtime_feature.mojom"},
        {originGn, "third_party/blink/public/mojom/origin_trials/origin_trial_feature.mojom"},
    };
    fs::path chromium;
    for (const auto &[gn, relative] : sources) {
        const auto target = fs::path("gen") / relative;
        const auto getCommand = [&](std::string_view suffix, std::string_view mode) {
            const auto command = splitCommand(test.output(
                    {"ninja", "-t", "commands", "-s", target.string() + std::string(suffix)}, gn));
            require(command.size() >= 10 && fs::path(command[0]).filename() == "qt_filc_mojo_files"
                    && command[1] == mode && command[2] == "--input-root",
                    "Generated Blink feature bindings must invoke the Fil-C Mojo tool");
            return command;
        };
        const auto module = getCommand("-module", "parse-enum-mojom");
        chromium = (gn / module[3]).lexically_normal();
        const auto regular = getCommand(".h", "generate-variant-enum-mojom");
        const auto blink = getCommand("-blink.h", "generate-variant-enum-mojom");
        const auto shared = getCommand("-shared.h", "generate-shared-enum-mojom");
        getCommand("-shared-message-ids.h", "generate-enum-message-ids");
        require(std::ranges::find(regular, "BLINK_COMMON_EXPORT") != regular.end()
                && std::ranges::find(blink, "PLATFORM_EXPORT") != blink.end()
                && std::ranges::find(shared, "COMPONENT_EXPORT(MOJOM_SHARED_BLINK_COMMON_EXPORT)")
                        != shared.end(),
                "Generated Blink feature bindings must preserve the variant exports");
    }
    blinkFeatureMojom(test, runtimeGn, originGn);
    const auto verifier = test.out / "verify-blink-feature-modules";
    execute({test.fil / "bin/fil++", "-std=c++23", "-O0", "-Wall", "-Wextra",
             test.root / "tests/webengine/mojom-enum-module.cpp", "-o", verifier});
    auto compile = mojomBindingsCompiler(test, chromium, flags, {runtimeGn / "gen", originGn / "gen"});
    auto compileObjects = compile;
    std::erase(compileObjects, std::string("-Wl,--gc-sections"));
    compileObjects.push_back("-c");
    for (const auto &[gn, relative] : sources) {
        const auto generated = gn / "gen" / relative;
        execute({verifier, generated, generated.string() + "-module", relative, ""});
        for (const std::string_view suffix : {".cc", "-blink.cc", "-shared.cc"}) {
            auto args = compileObjects;
            args.insert(args.end(), {generated.string() + std::string(suffix), "-o",
                    test.out / (generated.filename().string() + std::string(suffix) + ".o")});
            execute(args);
        }
    }
    const auto runtime = test.out / "blink-feature-bindings";
    compile.insert(compile.end(), {test.root / "tests/webengine/mojom-blink-feature-bindings.cpp",
                                   "-o", runtime});
    execute(compile);
    execute({runtime});
}

void v8BuildConfig(const TestRun &test, const fs::path &gn, const fs::path &target)
{
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() > 3 && fs::path(command[0]).filename() == "qt_filc_header_generators"
            && command[1] == "v8-build-config" && fs::path(command[2]) == target,
            "V8 build configuration must invoke Fil-C directly");

    std::string expected = "{";
    for (size_t index = 3; index < command.size(); ++index) {
        const auto &setting = command[index];
        const auto equal = setting.find('=');
        require(equal != setting.npos, "Expected a key and JSON value from GN");
        if (index != 3)
            expected += ", ";
        expected += '"' + setting.substr(0, equal) + "\": " + setting.substr(equal + 1);
    }
    expected += '}';
    require(readFile(gn / target) == expected, "V8 JSON must preserve every configured flag and its type");

    const auto output = test.out / "configuration with spaces" / "v8_build_config.json";
    const Args fixture{command[0], command[1], output,
                       "mode=false", R"(label="a=b, {\"in\":0}")", "mode=true",
                       R"(extras=[1.25, null, {"flag":"true"}])", R"(snow="\u2603")"};
    execute(fixture, gn);
    const std::string fixtureJson =
            R"({"mode": true, "label": "a=b, {\"in\":0}", "extras": [1.25, null, {"flag": "true"}], "snow": "\u2603"})";
    require(readFile(output) == fixtureJson, "V8 JSON values, Unicode, or duplicate settings changed");
    const auto stamp = fs::last_write_time(output) - std::chrono::hours(24);
    fs::last_write_time(output, stamp);
    execute(fixture, gn);
    require(fs::last_write_time(output) == stamp, "Unchanged V8 configuration was rewritten");
    for (const auto *invalid : {"missing_separator", "invalid=", "invalid=maybe", "invalid=[1,]"}) {
        auto rejecting = fixture;
        rejecting.push_back(invalid);
        require(test.capture(rejecting, gn, true).status != 0 && readFile(output) == fixtureJson
                && fs::last_write_time(output) == stamp,
                "Invalid V8 settings must preserve existing JSON");
    }
    std::cout << "Verified all " << command.size() - 3 << " V8 build settings\n";
}

void blinkInternalRuntimeFlags(const TestRun &test, const fs::path &gn)
{
    const fs::path target = "gen/third_party/blink/renderer/core/testing/internal_runtime_flags.h";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 5 && fs::path(command[0]).filename() == "qt_filc_header_generators"
            && command[1] == "blink-internal-runtime-flags" && fs::path(command[4]) == target.parent_path(),
            "Blink internal runtime flags must invoke Fil-C directly");
    const auto productionHeader = readFile(gn / target);
    const auto productionIdl = readFile(gn / target.parent_path() / "internal_runtime_flags.idl");
    require(productionIdl.contains("attribute boolean accelerated2dCanvasEnabled;")
            && !productionIdl.contains("readonly attribute boolean accelerated2dCanvasEnabled;")
            && productionHeader.contains("void setAccelerated2dCanvasEnabled(bool isEnabled)"),
            "Blink's real writable runtime flag changed");
    std::vector<std::string> featureNames;
    std::istringstream rows(readFile(gn / command[2]));
    for (std::string line; std::getline(rows, line);) {
        if (line.starts_with("      name:")) {
            const auto begin = line.find('"') + 1;
            featureNames.push_back(line.substr(begin, line.find('"', begin) - begin));
        }
    }
    std::vector<std::string> calls;
    std::istringstream generated(productionHeader);
    for (std::string line; std::getline(generated, line);) {
        const std::string_view prefix = "    return RuntimeEnabledFeatures::";
        if (line.starts_with(prefix)) {
            const auto end = line.rfind("Enabled");
            require(end != line.npos, "Blink runtime getter lacks its feature call");
            calls.push_back(line.substr(prefix.size(), end - prefix.size()));
        }
    }
    require(!featureNames.empty() && featureNames == calls,
            "Every pinned Blink runtime feature must have an ordered getter");

    const auto inputs = test.out / "runtime feature fixtures";
    fs::create_directories(inputs);
    const auto source = inputs / "runtime_enabled_features.json5";
    const auto overrides = inputs / "runtime_enabled_features.override.json5";
    const auto outputs = test.out / "generated flags";
    const auto header = outputs / "internal_runtime_flags.h";
    const auto idl = outputs / "internal_runtime_flags.idl";
    writeFile(source, R"json({data: [
        {name: 'RTCPeerConnection', origin_trial_feature_name: 'TestRTC'},
        {name: 'DependentFeature', depends_on: ['RTCPeerConnection']},
        {name: 'Ordinary'},
    ]})json");
    const std::string validOverride = R"json({data: [
        {name: 'DependentFeature', depends_on: ['RTCPeerConnection'],
            settable_from_internals: true, condition: 'ENABLE_TEST'},
        {name: 'AddedFeature', depends_on: ['DependentFeature']},
    ]})json";
    writeFile(overrides, validOverride);
    const Args generate{command[0], command[1], source, overrides, outputs};
    execute(generate, gn);
    const auto expectedHeader = readFile(header);
    const auto expectedIdl = readFile(idl);
    require(expectedIdl.contains(R"idl(interface InternalRuntimeFlags {
    readonly attribute boolean rtcPeerConnectionEnabled;
    [Conditional=ENABLE_TEST] attribute boolean dependentFeatureEnabled;
    readonly attribute boolean ordinaryEnabled;
    readonly attribute boolean addedFeatureEnabled;
};
)idl"), "Blink runtime attributes must preserve acronyms, order, conditions, and write access");

    const auto includes = test.out / "fixture include";
    const auto writeStub = [&](const fs::path &path, std::string_view text) {
        const auto file = includes / path;
        fs::create_directories(file.parent_path());
        writeFile(file, text);
    };
    writeStub("third_party/blink/renderer/platform/bindings/script_wrappable.h", R"cpp(
        #define DEFINE_WRAPPERTYPEINFO() static constexpr bool wrapper_type = true
        namespace blink { class ScriptWrappable {}; }
    )cpp");
    writeStub("third_party/blink/renderer/platform/heap/garbage_collected.h", R"cpp(
        namespace blink { template<typename T> T *MakeGarbageCollected() { return new T; } }
    )cpp");
    writeStub("base/memory/scoped_refptr.h", "");
    writeStub("third_party/blink/renderer/platform/wtf/ref_counted.h", "");
    const fs::path runtimeHeader = "third_party/blink/renderer/platform/runtime_enabled_features.h";
    writeStub(runtimeHeader, R"cpp(
        namespace blink {
        struct RuntimeEnabledFeatures {
            static inline bool value = false;
            static bool RTCPeerConnectionEnabledByRuntimeFlag() { return true; }
            static bool DependentFeatureEnabledByRuntimeFlag() { return value; }
            static bool AddedFeatureEnabledByRuntimeFlag() { return value; }
            static bool OrdinaryEnabled() { return true; }
            static void SetDependentFeatureEnabled(bool enabled) { value = enabled; }
        };
        }
    )cpp");
    const auto consumer = test.out / "consume-runtime-flags.cpp";
    writeFile(consumer, R"cpp(
        #include "internal_runtime_flags.h"
        #include <memory>
        int main() {
            std::unique_ptr<blink::InternalRuntimeFlags> flags(blink::InternalRuntimeFlags::create());
            if (!flags->rtcPeerConnectionEnabled() || !flags->ordinaryEnabled() ||
                flags->dependentFeatureEnabled() || flags->addedFeatureEnabled())
                return 1;
            flags->setDependentFeatureEnabled(true);
            return flags->dependentFeatureEnabled() && flags->addedFeatureEnabled() ? 0 : 2;
        }
    )cpp");
    const auto runtime = test.out / "check-internal-runtime-flags";
    execute({test.fil / "bin/fil++", "-std=c++23", "-O0", "-Wall", "-Wextra",
             "-I" + includes.string(), "-I" + outputs.string(), consumer, "-o", runtime});
    execute({runtime});

    std::string productionStubs = "namespace blink { struct RuntimeEnabledFeatures {\n";
    for (const auto &name : featureNames) {
        productionStubs += "static bool " + name + "Enabled();\nstatic bool " + name +
                           "EnabledByRuntimeFlag();\nstatic void Set" + name + "Enabled(bool);\n";
    }
    productionStubs += "}; }\n";
    writeStub(runtimeHeader, productionStubs);
    execute({test.fil / "bin/fil++", "-std=c++23", "-fsyntax-only", "-x", "c++",
             "-I" + includes.string(), gn / target});

    const auto stamp = fs::last_write_time(header) - std::chrono::hours(24);
    fs::last_write_time(header, stamp);
    fs::last_write_time(idl, stamp);
    execute(generate, gn);
    require(fs::last_write_time(header) == stamp && fs::last_write_time(idl) == stamp,
            "Unchanged Blink runtime outputs were rewritten");
    for (const std::string_view invalid : {
            "{data:[{name:'AddedFeature',depends_on:['Unknown']}]}",
            "{data:[{name:'DependentFeature',condition:'invalid]condition'}]}",
            "{data:[{name:'ordinary'}]}"}) {
        writeFile(overrides, invalid);
        require(test.capture(generate, gn, true).status != 0 && readFile(header) == expectedHeader
                && readFile(idl) == expectedIdl && fs::last_write_time(header) == stamp
                && fs::last_write_time(idl) == stamp,
                "Invalid Blink runtime data must preserve the generated header and IDL");
    }
    std::cout << "Verified " << featureNames.size() << " Blink internal runtime getters\n";
}

void blinkInternalSettings(const TestRun &test, const fs::path &gn)
{
    const fs::path directory = "gen/third_party/blink/renderer/core/testing";
    const auto command = splitCommand(test.output(
            {"ninja", "-t", "commands", "-s", directory / "internal_settings_generated.h"}, gn));
    require(command.size() == 4 && fs::path(command[0]).filename() == "qt_filc_header_generators"
            && command[1] == "blink-internal-settings" && fs::path(command[3]) == directory,
            "Blink internal settings must invoke Fil-C directly");
    const auto pinnedHeader = readFile(gn / directory / "internal_settings_generated.h");
    const auto pinnedIdl = readFile(gn / directory / "internal_settings_generated.idl");
    const auto pinnedSource = readFile(gn / directory / "internal_settings_generated.cc");
    require(pinnedHeader.contains("void setDefaultTextEncodingName(const String& defaultTextEncodingName);")
            && pinnedIdl.contains("void setDefaultTextEncodingName(DOMString defaultTextEncodingName);")
            && pinnedSource.contains("backup_.SetDefaultTextEncodingName("),
            "Blink must expose and restore its real default text encoding setting");
    size_t backupOperations = 0;
    std::istringstream generated(pinnedSource);
    for (std::string line; std::getline(generated, line);) {
        if (line.starts_with("  backup_.Set"))
            ++backupOperations;
    }
    size_t definedSettings = 0;
    std::istringstream input(readFile(gn / command[2]));
    for (std::string line; std::getline(input, line);) {
        if (line.starts_with("      name:"))
            ++definedSettings;
    }
    require(definedSettings > 0 && definedSettings == backupOperations,
            "Blink must back up every pinned setting");

    const auto fixture = test.out / "settings fixture.json5";
    const auto output = test.out / "generated settings";
    const std::string data = R"json({
      parameters: {type: {default: 'bool'}},
      data: [
        {name: 'zeta', type: 'float'},
        {name: 'measure', type: 'double'},
        {name: 'unsignedValue', type: 'unsigned'},
        {name: 'description', type: 'String'},
        'enabled',
        {name: 'count', type: 'int'},
        {name: 'sizeHint', type: 'size_t'},
      ],
    })json";
    writeFile(fixture, data);
    const Args generate{command[0], command[1], fixture, output};
    execute(generate, gn);
    const auto idl = output / "internal_settings_generated.idl";
    const auto header = output / "internal_settings_generated.h";
    const auto source = output / "internal_settings_generated.cc";
    const auto expectedIdl = readFile(idl);
    require(expectedIdl.contains(R"idl(interface InternalSettingsGenerated {
    void setCount(long count);
    void setDescription(DOMString description);
    void setEnabled(boolean enabled);
    void setMeasure(double measure);
    void setSizeHint(unsigned long sizeHint);
    void setUnsignedValue(unsigned long unsignedValue);
};
)idl"), "Blink must preserve all Web IDL type mappings and sort the supported setters");

    const auto includes = test.out / "settings includes";
    fs::create_directories(includes);
    writeFile(includes / "fixture.hpp", R"cpp(
        #pragma once
        #include <cassert>
        #include <cstddef>
        #include <string>
        #define DEFINE_WRAPPERTYPEINFO() static constexpr bool wrapper = true
        #define CHECK(value) assert(value)
        namespace blink {
        using String = std::string;
        struct Visitor {};
        class ScriptWrappable {
        public:
            virtual ~ScriptWrappable() = default;
            virtual void Trace(Visitor *) const {}
        };
        struct Settings {
            int count = 3;
            String description = "original";
            bool enabled = true;
            double measure = 2.0;
            size_t size_hint = 6;
            unsigned unsigned_value = 9;
            float zeta = 1.0f;
            int GetCount() const { return count; }
            const String &GetDescription() const { return description; }
            bool GetEnabled() const { return enabled; }
            double GetMeasure() const { return measure; }
            size_t GetSizeHint() const { return size_hint; }
            unsigned GetUnsignedValue() const { return unsigned_value; }
            float GetZeta() const { return zeta; }
            void SetCount(int value) { count = value; }
            void SetDescription(const String &value) { description = value; }
            void SetEnabled(bool value) { enabled = value; }
            void SetMeasure(double value) { measure = value; }
            void SetSizeHint(size_t value) { size_hint = value; }
            void SetUnsignedValue(unsigned value) { unsigned_value = value; }
            void SetZeta(float value) { zeta = value; }
        };
        struct Page {
            Settings settings;
            Settings &GetSettings() { return settings; }
        };
        class InternalSettingsPageSupplementBase {
        public:
            explicit InternalSettingsPageSupplementBase(Page &page) : page_(&page) {}
            Page *GetSupplementable() const { return page_; }
            void Trace(Visitor *) const {}
        private:
            Page *page_;
        };
        }
    )cpp");
    for (const fs::path alias : {"base/memory/scoped_refptr.h",
                               "third_party/blink/renderer/core/frame/settings.h",
                               "third_party/blink/renderer/core/page/page.h",
                               "third_party/blink/renderer/platform/bindings/script_wrappable.h",
                               "third_party/blink/renderer/platform/heap/garbage_collected.h",
                               "third_party/blink/renderer/platform/heap/member.h",
                               "third_party/blink/renderer/platform/wtf/ref_counted.h",
                               "third_party/blink/renderer/platform/wtf/text/wtf_string.h"}) {
        const auto destination = includes / alias;
        fs::create_directories(destination.parent_path());
        writeFile(destination, "#include \"fixture.hpp\"\n");
    }
    const auto consumer = test.out / "check-internal-settings.cpp";
    writeFile(consumer, R"cpp(
        #include "internal_settings_generated.h"
        struct TestSettings : blink::InternalSettingsGenerated {
            using InternalSettingsGenerated::InternalSettingsGenerated;
            using InternalSettingsGenerated::ResetToConsistentState;
        };
        int main() {
            blink::Page page;
            TestSettings flags(page);
            flags.setCount(42);
            flags.setDescription("changed");
            flags.setEnabled(false);
            flags.setMeasure(0.5);
            flags.setSizeHint(0);
            flags.setUnsignedValue(3);
            page.settings.SetZeta(8.0f);
            if (page.settings.count != 42 || page.settings.description != "changed" ||
                page.settings.enabled || page.settings.measure != 0.5 || page.settings.size_hint ||
                page.settings.unsigned_value != 3 || page.settings.zeta != 8.0f)
                return 1;
            flags.ResetToConsistentState();
            return page.settings.count == 3 && page.settings.description == "original"
                    && page.settings.enabled && page.settings.measure == 2.0
                    && page.settings.size_hint == 6 && page.settings.unsigned_value == 9
                    && page.settings.zeta == 1.0f ? 0 : 2;
        }
    )cpp");
    const auto runtime = test.out / "check-internal-settings";
    execute({test.fil / "bin/fil++", "-std=c++23", "-O0", "-Wall", "-Wextra",
             "-I" + includes.string(), "-I" + output.string(), source, consumer, "-o", runtime});
    execute({runtime});

    const std::array outputs{idl, header, source};
    const std::array original{expectedIdl, readFile(header), readFile(source)};
    const auto stamp = fs::last_write_time(idl) - std::chrono::hours(24);
    for (const auto &file : outputs)
        fs::last_write_time(file, stamp);
    execute(generate, gn);
    writeFile(fixture, replace(data, "'enabled'", "'enabled', 'Enabled'"));
    require(test.capture(generate, gn, true).status != 0, "Duplicate Blink setters must fail");
    for (size_t index = 0; index < outputs.size(); ++index) {
        require(readFile(outputs[index]) == original[index]
                && fs::last_write_time(outputs[index]) == stamp,
                "Unchanged and invalid Blink settings must preserve generated outputs");
    }
    std::cout << "Verified backups for " << definedSettings << " Blink settings and reset behavior\n";
}

void blinkSettingsBase(const TestRun &test, const fs::path &gn)
{
    const fs::path base = "third_party/blink/renderer/core";
    const auto target = fs::path("gen") / base / "settings_base.h";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 4 && fs::path(command[0]).filename() == "qt_filc_header_generators"
            && command[1] == "blink-settings-base" && fs::path(command[3]) == target.parent_path(),
            "Blink SettingsBase must invoke Fil-C directly");
    const auto productionHeader = readFile(gn / target);
    const auto productionSource = readFile(gn / target.parent_path() / "settings_base.cc");
    const std::string setter = "void SetDefaultTextEncodingName(const String& default_text_encoding_name);";
    require(productionHeader.contains(setter)
            && productionSource.contains("SetDefaultTextEncodingName(FromString<String>()(value));")
            && productionSource.contains("BUILDFLAG(IS_MAC)")
            && productionSource.contains("#if BUILDFLAG(IS_WIN)"),
            "Blink's pinned settings must preserve conversions and platform defaults");
    size_t generatedGetters = 0;
    std::istringstream generated(productionHeader);
    for (std::string line; std::getline(generated, line);)
        generatedGetters += line.starts_with("  ") && line.contains("() const { return ");
    size_t definedSettings = 0;
    std::istringstream input(readFile(gn / command[2]));
    for (std::string line; std::getline(input, line);)
        definedSettings += line.starts_with("      name:");
    require(definedSettings > 0 && generatedGetters == definedSettings,
            "Blink SettingsBase must expose every pinned setting");

    const auto fixture = test.out / "settings fixture.json5";
    const auto gen = test.out / "generated";
    const auto output = gen / base;
    const auto testing = output / "testing";
    const auto header = output / "settings_base.h";
    const auto source = output / "settings_base.cc";
    const std::string data = R"json({
      parameters: {
        type: {default: 'bool'},
        initial: {valid_keys: ['Mac', 'Win']},
      },
      data: [
        {name: 'weight', type: 'double', initial: -0.0},
        {name: 'limit', type: 'int', initial: {Mac: 7, Win: 9, default: 3},
            invalidate: ['Style', 'MediaQuery'], include_paths: ['fixture_extra.h']},
        {name: 'flag', initial: {Win: true, default: false}},
        {name: 'label', type: 'String', initial: '"baseline"', include_paths: ['fixture_extra.h']},
      ],
    })json";
    writeFile(fixture, data);
    const Args generate{command[0], command[1], fixture, output};
    execute(generate, gn);
    execute({command[0], "blink-internal-settings", fixture, testing}, gn);
    const auto expectedHeader = readFile(header);
    const auto expectedSource = readFile(source);
    const std::string_view extraInclude = "#include \"fixture_extra.h\"";
    require(expectedHeader.contains("bool flag_ : 1;") && expectedSource.contains("weight_(-0.0)")
            && expectedSource.contains("#elif BUILDFLAG(IS_WIN)")
            && expectedHeader.contains(extraInclude)
            && expectedHeader.find(extraInclude) == expectedHeader.rfind(extraInclude),
            "Blink SettingsBase must preserve bit fields, numeric defaults, and platform branches");

    const auto includes = test.out / "settings includes";
    fs::create_directories(includes);
    const auto writeStub = [&](const fs::path &path, std::string_view text) {
        const auto destination = includes / path;
        fs::create_directories(destination.parent_path());
        writeFile(destination, text);
    };
    writeStub("third_party/blink/renderer/core/core_export.h", R"cpp(
        #pragma once
        #define CORE_EXPORT
        #define DISALLOW_NEW() static constexpr bool stack_only = true
    )cpp");
    writeStub("build/build_config.h", R"cpp(
        #define BUILDFLAG(value) (value)
        #define IS_MAC (QT_FILC_SETTINGS_PLATFORM == 1)
        #define IS_WIN (QT_FILC_SETTINGS_PLATFORM == 2)
    )cpp");
    writeStub(base / "frame/settings_delegate.h", R"cpp(
        #pragma once
        namespace blink {
        struct SettingsDelegate {
            enum class ChangeType { kStyle, kMediaQuery };
            virtual void SettingsChanged(ChangeType) = 0;
        };
        }
    )cpp");
    writeStub("third_party/blink/renderer/platform/wtf/text/wtf_string.h", R"cpp(
        #pragma once
        #include <string>
        namespace blink { using String = std::string; }
    )cpp");
    writeStub(base / "frame/settings_string_converter.h", R"cpp(
        #pragma once
        #include <type_traits>
        namespace blink {
        template<typename T> struct FromString {
            T operator()(const String &value) const {
                if constexpr (std::is_same_v<T, String>)
                    return value;
                else if constexpr (std::is_same_v<T, bool>)
                    return value == "true";
                else
                    return static_cast<T>(std::stod(value));
            }
        };
        }
    )cpp");
    writeStub(base / "frame/settings.h", R"cpp(
        #pragma once
        #include "third_party/blink/renderer/core/settings_base.h"
        namespace blink { struct Settings : SettingsBase {}; }
    )cpp");
    writeStub(base / "page/page.h", R"cpp(
        #pragma once
        #include <cassert>
        #include "third_party/blink/renderer/core/frame/settings.h"
        #define CHECK(value) assert(value)
        namespace blink {
        struct Visitor;
        struct Page {
            Settings settings;
            Settings &GetSettings() { return settings; }
        };
        class InternalSettingsPageSupplementBase {
        public:
            explicit InternalSettingsPageSupplementBase(Page &page) : page_(&page) {}
            Page *GetSupplementable() const { return page_; }
            void Trace(Visitor *) const {}
        private:
            Page *page_;
        };
        }
    )cpp");
    writeStub("third_party/blink/renderer/platform/bindings/script_wrappable.h", R"cpp(
        #pragma once
        #define DEFINE_WRAPPERTYPEINFO() static constexpr bool wrapper = true
        namespace blink {
        struct Visitor {};
        class ScriptWrappable {
        public:
            virtual ~ScriptWrappable() = default;
            virtual void Trace(Visitor *) const {}
        };
        }
    )cpp");
    for (const fs::path empty : {"base/memory/scoped_refptr.h", "fixture_extra.h",
                                "third_party/blink/renderer/platform/heap/garbage_collected.h",
                                "third_party/blink/renderer/platform/heap/member.h",
                                "third_party/blink/renderer/platform/wtf/ref_counted.h"}) {
        writeStub(empty, "");
    }
    const auto consumer = test.out / "check-settings-base.cpp";
    writeFile(consumer, R"cpp(
        #include "internal_settings_generated.h"
        #include <cmath>
        #include <vector>
        struct TestSettings : blink::InternalSettingsGenerated {
            using InternalSettingsGenerated::InternalSettingsGenerated;
            using InternalSettingsGenerated::ResetToConsistentState;
        };
        struct Delegate : blink::SettingsDelegate {
            std::vector<ChangeType> changes;
            void SettingsChanged(ChangeType type) override { changes.push_back(type); }
        };
        int main() {
            constexpr int limits[] = {3, 7, 9};
            const int defaultLimit = limits[QT_FILC_SETTINGS_PLATFORM];
            const bool defaultFlag = QT_FILC_SETTINGS_PLATFORM == 2;
            blink::Page page;
            auto &settings = page.settings;
            if (settings.GetLimit() != defaultLimit || settings.GetFlag() != defaultFlag ||
                settings.GetLabel() != "baseline" || !std::signbit(settings.GetWeight()))
                return 1;
            Delegate delegate;
            settings.SetDelegate(&delegate);
            TestSettings internals(page);
            settings.SetFromStrings("limit", "12");
            settings.SetFromStrings("limit", "12");
            settings.SetFromStrings("unknown", "ignore");
            internals.setFlag(!defaultFlag);
            internals.setLabel("modified");
            internals.setWeight(0.25);
            using Change = Delegate::ChangeType;
            const std::vector pair{Change::kStyle, Change::kMediaQuery};
            if (settings.GetLimit() != 12 || settings.GetFlag() == defaultFlag ||
                settings.GetLabel() != "modified" || settings.GetWeight() != 0.25 ||
                delegate.changes != pair)
                return 2;
            internals.ResetToConsistentState();
            const std::vector reset{Change::kStyle, Change::kMediaQuery, Change::kStyle, Change::kMediaQuery};
            return settings.GetLimit() == defaultLimit && settings.GetFlag() == defaultFlag &&
                    settings.GetLabel() == "baseline" && std::signbit(settings.GetWeight()) &&
                    delegate.changes == reset ? 0 : 3;
        }
    )cpp");
    const auto runtime = test.out / "check-settings-base";
    for (const char platform : {'0', '1', '2'}) {
        execute({test.fil / "bin/fil++", "-std=c++23", "-O0", "-Wall", "-Wextra",
                 "-DQT_FILC_SETTINGS_PLATFORM=" + std::string(1, platform),
                 "-I" + includes.string(), "-I" + gen.string(), "-I" + testing.string(), source,
                 testing / "internal_settings_generated.cc", consumer, "-o", runtime});
        execute({runtime});
    }

    const auto stamp = fs::last_write_time(header) - std::chrono::hours(24);
    fs::last_write_time(header, stamp);
    fs::last_write_time(source, stamp);
    execute(generate, gn);
    writeFile(fixture, replace(data, "Win: 9, default: 3", "Win: 9"));
    require(test.capture(generate, gn, true).status != 0 && readFile(header) == expectedHeader
            && readFile(source) == expectedSource && fs::last_write_time(header) == stamp
            && fs::last_write_time(source) == stamp,
            "Unchanged and invalid Blink setting defaults must preserve both output files");
    std::cout << "Verified " << definedSettings << " Blink SettingsBase getters and three platform cases\n";
}

void blinkDocumentPolicy(const TestRun &test, const fs::path &gn)
{
    const fs::path target =
            "gen/third_party/blink/common/permissions_policy/document_policy_features.cc";
    const auto command = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, gn));
    require(command.size() == 4 && fs::path(command[0]).filename() == "qt_filc_header_generators"
            && command[1] == "blink-document-policy-features" && fs::path(command[3]) == target,
            "Blink document policy features must invoke Fil-C directly");
    const auto fixture = test.out / "document policy fixtures.json5";
    const auto output = test.out / "generated policy" / "document_policy_features.cc";
    const std::string data = R"json({data: [
      {name: 'Numeric', document_policy_name: 'number', value_type: 'DecDouble', default_value: 'min',
       default_value_behind_flag: [['First', 'max'], ['Second', 3.25]]},
      {name: 'BoolOverride', document_policy_name: 'boolean', value_type: 'Bool', default_value: true,
       default_value_behind_flag: [['First', false], ['Second', true]]},
      {name: 'Escaped', document_policy_name: 'quoted"policy', value_type: 'Bool', default_value: false},
    ]})json";
    writeFile(fixture, data);
    const Args generate{command[0], command[1], fixture, output};
    execute(generate, gn);

    const auto includes = test.out / "policy includes";
    fs::create_directories(includes);
    writeFile(includes / "document_policy_fixture.hpp", R"cpp(
        #pragma once
        #include <map>
        #include <string>
        #include <utility>
        namespace base {
        struct FeatureList {
            static bool IsEnabled(bool flag) { return flag; }
        };
        template<typename Value> class NoDestructor {
        public:
            explicit NoDestructor(Value value) : value_(std::move(value)) {}
            const Value &operator*() const { return value_; }
        private:
            Value value_;
        };
        }
        namespace blink {
        namespace mojom {
        enum class PolicyValueType { kBool, kDecDouble };
        enum class DocumentPolicyFeature {
            kDefault, kForceLoadAtTop, kJSProfiling, kSyncXHR, kIncludeJSCallStacksInCrashReports,
            kExpectNoLinkedResources, kNumeric, kBoolOverride, kEscaped,
        };
        }
        namespace features {
        inline bool kFirst = false;
        inline bool kSecond = false;
        }
        struct PolicyValue {
            mojom::PolicyValueType type;
            double number;
            int bound;
            static PolicyValue CreateBool(bool value) {
                return {mojom::PolicyValueType::kBool, value ? 1.0 : 0.0, 0};
            }
            static PolicyValue CreateDecDouble(double value) {
                return {mojom::PolicyValueType::kDecDouble, value, 0};
            }
            static PolicyValue CreateMinPolicyValue(mojom::PolicyValueType type) {
                return {type, 0.0, -1};
            }
            static PolicyValue CreateMaxPolicyValue(mojom::PolicyValueType type) {
                return {type, 0.0, 1};
            }
        };
        struct DocumentPolicyFeatureInfo {
            std::string feature_name;
            PolicyValue default_value;
        };
        using DocumentPolicyFeatureInfoMap = std::map<mojom::DocumentPolicyFeature, DocumentPolicyFeatureInfo>;
        using DocumentPolicyNameFeatureMap = std::map<std::string, mojom::DocumentPolicyFeature>;
        const DocumentPolicyFeatureInfoMap &GetDocumentPolicyFeatureInfoMap();
        const DocumentPolicyNameFeatureMap &GetDocumentPolicyNameFeatureMap();
        }
    )cpp");
    for (const fs::path include : {"base/no_destructor.h", "base/feature_list.h",
             "third_party/blink/public/common/features.h",
             "third_party/blink/public/common/permissions_policy/document_policy_features.h",
             "third_party/blink/public/common/permissions_policy/policy_value.h",
             "third_party/blink/public/mojom/permissions_policy/policy_value.mojom.h",
             "third_party/blink/public/mojom/permissions_policy/document_policy_feature.mojom.h"}) {
        const auto path = includes / include;
        fs::create_directories(path.parent_path());
        writeFile(path, "#include \"document_policy_fixture.hpp\"\n");
    }
    const auto consumer = test.out / "check-document-policy.cpp";
    writeFile(consumer, R"cpp(
        #include "document_policy_fixture.hpp"
        int main(int argc, char **argv) {
            using namespace blink;
            using enum mojom::DocumentPolicyFeature;
            const int mask = argc == 2 ? argv[1][0] - '0' : 0;
            features::kFirst = mask & 1;
            features::kSecond = mask & 2;
            const auto &info = GetDocumentPolicyFeatureInfoMap();
            const auto &names = GetDocumentPolicyNameFeatureMap();
            #ifdef QT_FILC_REAL_POLICY
            const std::pair<std::string_view, mojom::DocumentPolicyFeature> expected[]{
                {"*", kDefault}, {"force-load-at-top", kForceLoadAtTop}, {"js-profiling", kJSProfiling},
                {"sync-xhr", kSyncXHR}, {"include-js-call-stacks-in-crash-reports", kIncludeJSCallStacksInCrashReports},
                {"expect-no-linked-resources", kExpectNoLinkedResources},
            };
            if (names.size() != 6 || info.size() != 6)
                return 1;
            for (const auto &[name, feature] : expected) {
                const auto value = info.at(feature).default_value;
                if (names.at(std::string(name)) != feature || info.at(feature).feature_name != name
                    || value.type != mojom::PolicyValueType::kBool
                    || value.number != (feature == kDefault || feature == kSyncXHR))
                    return 2;
            }
            #else
            if (names.size() != 3 || names.at("quoted\"policy") != kEscaped ||
                names.at("number") != kNumeric || names.at("boolean") != kBoolOverride)
                return 3;
            const auto &value = info.at(kNumeric).default_value;
            const int bound = mask & 1 ? 1 : mask & 2 ? 0 : -1;
            if (value.type != mojom::PolicyValueType::kDecDouble || value.bound != bound ||
                value.number != (bound == 0 ? 3.25 : 0.0) ||
                info.at(kBoolOverride).default_value.number != ((mask & 1) ? 0.0 : 1.0))
                return 4;
            #endif
        }
    )cpp");
    const Args compile{test.fil / "bin/fil++", "-std=c++23", "-O0", "-Wall", "-Wextra",
                       "-I" + includes.string(), consumer};
    const auto production = test.out / "pinned-policy";
    auto productionArgs = compile;
    productionArgs.insert(productionArgs.end(), {"-DQT_FILC_REAL_POLICY", gn / target, "-o", production});
    execute(productionArgs);
    execute({production});
    const auto runtime = test.out / "check-document-policy";
    auto fixtureArgs = compile;
    fixtureArgs.insert(fixtureArgs.end(), {output, "-o", runtime});
    execute(fixtureArgs);
    for (const auto *mask : {"0", "1", "2", "3"})
        execute({runtime, mask});

    const auto expected = readFile(output);
    const auto stamp = fs::last_write_time(output) - std::chrono::hours(24);
    fs::last_write_time(output, stamp);
    execute(generate, gn);
    require(fs::last_write_time(output) == stamp, "Unchanged document policies were rewritten");
    const std::pair<std::string_view, std::string_view> invalid[]{
        {"value_type: 'DecDouble'", "value_type: 'Enum'"},
        {"['Second', 3.25]", "['Second']"},
        {"document_policy_name: 'boolean'", "document_policy_name: 'number'"},
    };
    for (const auto &[from, to] : invalid) {
        writeFile(fixture, replace(data, from, to));
        require(test.capture(generate, gn, true).status != 0 && readFile(output) == expected
                && fs::last_write_time(output) == stamp,
                "Malformed document policies must preserve the earlier implementation");
    }
    std::cout << "Verified six Blink document policies and ordered flag overrides\n";
}

void libyuvMjpeg(const TestRun &test, const fs::path &gn, const fs::path &chromium,
                 const fs::path &jpeg)
{
    const fs::path archive = "obj/third_party/libyuv/libyuv_internal.a";
    execute({"ninja", "-j2", archive}, gn);
    const auto executable = test.out / "libyuv-mjpeg";
    const auto libdir = jpeg / "lib";
    execute({test.fil / "bin/fil++", "-std=c++23", "-I", chromium / "third_party/libyuv/include",
             "-I", jpeg / "include", test.root / "tests/webengine/libyuv-mjpeg.cpp",
             gn / archive, "-L", libdir, "-Wl,-rpath," + libdir.string(), "-ljpeg", "-o", executable});
    execute({executable});
}

void quickEffectMakerUi(const TestRun &test, const fs::path &build, const fs::path &prefix)
{
    const std::string target = "bin/qqem";
    const std::string object = "tools/qqem/CMakeFiles/qqem.dir/main.cpp.o";
    execute({"ninja", "-j4", target}, build);
    auto compile = splitCommand(test.output({"ninja", "-t", "commands", "-s", object}, build));
    require(!compile.empty() && fs::path(compile[0]).filename() == "fil++",
            "The editor needs a Fil++ build");
    const auto sourceArg = std::ranges::find(compile, "-c");
    require(sourceArg != compile.end() && sourceArg + 1 != compile.end(),
            "Cannot locate the editor main source");
    const auto mainSource = (build / *(sourceArg + 1)).lexically_normal();
    const std::string appVersion = "#define APP_VERSION_STR \"";
    std::string version;
    std::istringstream source(readFile(mainSource));
    for (std::string line; std::getline(source, line);) {
        if (line.starts_with(appVersion)) {
            const auto end = line.find('"', appVersion.size());
            if (end != line.npos)
                version = line.substr(appVersion.size(), end - appVersion.size());
            break;
        }
    }
    require(!version.empty(), "Cannot read the editor's project format version");

    const auto probeObject = test.out / "qqem-ui.o";
    *(sourceArg + 1) = (test.root / "tests/qqem-ui.cpp").string();
    std::ranges::replace(compile, object, probeObject.string());
    std::ranges::replace(compile, object + ".d", probeObject.string() + ".d");
    compile.push_back("-I" + mainSource.parent_path().string());
    execute(compile, build);

    auto link = splitCommand(test.output({"ninja", "-t", "commands", "-s", target}, build));
    require(link.size() >= 7 && link[0] == ":" && link[1] == "&&"
            && link[link.size() - 2] == "&&" && link.back() == ":",
            "Cannot reuse the editor's Ninja link command");
    link.erase(link.begin(), link.begin() + 2);
    link.resize(link.size() - 2);
    const auto output = std::ranges::find(link, "-o");
    require(output != link.end() && output + 1 != link.end() && *(output + 1) == target
            && std::ranges::find(link, object) != link.end(), "Cannot substitute the editor test entry point");
    const auto probe = test.out / "qqem-ui";
    *(output + 1) = probe.string();
    std::ranges::replace(link, object, probeObject.string());
    link.push_back((prefix / "lib/libQt6Test.so").string());
    execute(link, build);

    const auto projects = test.out / "effect projects";
    const auto runtime = test.out / "runtime";
    const auto config = test.out / "config";
    const auto data = test.out / "data";
    const auto cache = test.out / "cache";
    const auto temporary = test.out / "tmp";
    for (const auto &path : {projects, runtime, config, data, cache, temporary})
        fs::create_directory(path);
    fs::permissions(runtime, fs::perms::owner_all);
    execute({"timeout", "45s", "xvfb-run", "-a", "env", "LANG=C", "QT_QPA_PLATFORM=xcb",
             "QT_QUICK_BACKEND=software", "QT_PLUGIN_PATH=" + (prefix / "plugins").string(),
             "QML_IMPORT_PATH=" + (prefix / "qml").string(),
             "PATH=" + (prefix / "bin").string() + ':' + env("PATH", "/usr/bin"),
             "XDG_CONFIG_HOME=" + config.string(), "XDG_DATA_HOME=" + data.string(),
             "XDG_CACHE_HOME=" + cache.string(), "XDG_RUNTIME_DIR=" + runtime.string(),
             "TMPDIR=" + temporary.string(), probe, projects, version});
}

void googleApiKeyCheck(const TestRun &test, const fs::path &gn,
                       const fs::path &chromium, const fs::path &profile)
{
    const auto source = test.out / "chromium";
    const auto googleApis = source / "google_apis";
    const auto internal = googleApis / "internal";
    fs::create_directories(internal);
    for (const auto &entry : fs::directory_iterator(chromium)) {
        const auto name = entry.path().filename();
        if (name != "google_apis")
            fs::create_symlink(entry.path(), source / name);
    }
    for (const auto &entry : fs::directory_iterator(chromium / "google_apis")) {
        const auto name = entry.path().filename();
        if (name != "internal")
            fs::create_symlink(entry.path(), googleApis / name);
    }

    const auto out = test.out / "gn output";
    fs::create_directory(out);
    const auto args = readFile(profile / "args.gn") +
            "\nis_chrome_branded = false\ngoogle_api_key = \"\"\n"
            "google_default_client_id = \"\"\ngoogle_default_client_secret = \"\"\n";
    const Args switches{"--root=" + source.string(), "--root-target=//google_apis",
                        "--root-pattern=//google_apis:buildflags",
                        "--ignore-asserts=enable_extensions_core,enable_extensions",
                        "--script-executable=/usr/bin/false"};
    Args generate{gn, "gen", out};
    Args describe{gn, "desc", out, "//google_apis:key_defines", "defines", "--format=json"};
    generate.insert(generate.end(), switches.begin(), switches.end());
    describe.insert(describe.end(), switches.begin(), switches.end());
    const auto checkKeys = [&](std::string_view setting, bool expected) {
        writeFile(out / "args.gn",
                  args + "use_official_google_api_keys = " + std::string(setting) + '\n');
        const auto result = test.capture(generate, {}, true);
        require(result.status == 0,
                "GN failed to configure the Google API key check with its interpreter disabled");
        const auto config = test.capture(describe, {}, true);
        require(config.status == 0 && config.text.contains("\"//google_apis:key_defines\"") &&
                config.text.contains("\"USE_OFFICIAL_GOOGLE_API_KEYS=1\"") == expected,
                "Unexpected Google API key selection for setting " + std::string(setting));
    };

    checkKeys("\"\"", false);
    checkKeys("true", true);
    writeFile(internal / "google_chrome_api_keys.h", "");
    checkKeys("\"\"", true);
    checkKeys("false", false);
    std::cout << "Google API key autodetection and explicit overrides passed\n";
}

void externalReferences(const TestRun &test, const fs::path &gn, const fs::path &source,
                        bool unoptimized, bool native)
{
    const auto fixture = test.root / "tests/webengine/external-reference";
    const fs::path toolchain = native ? "v8" : "";
    const auto objects = toolchain / "obj/v8/v8_base_without_compiler";
    std::vector<fs::path> jumbo;
    for (const auto &entry : fs::directory_iterator(gn / toolchain / "gen/v8")) {
        if (entry.path().filename().string().starts_with("v8_base_without_compiler_jumbo_") &&
            entry.path().extension() == ".cc")
            jumbo.push_back(entry.path().stem());
    }
    std::ranges::sort(jumbo);
    const auto filename = jumbo.empty() ? "external-reference.o" : jumbo.front().string() + ".o";
    auto flags = splitCommand(test.output({"ninja", "-t", "commands", "-s", objects / filename}, gn));
    std::erase(flags, "-MD");
    const auto depfile = option(flags, "-MF");
    flags.erase(depfile, std::next(depfile, 2));
    if (unoptimized)
        flags.push_back("-O0");

    Args link{native ? env("NATIVE_CXX", "c++") : (test.fil / "bin/fil++").string(),
              "-Wl,--gc-sections"};
    std::vector<std::future<void>> builds;
    for (const auto &unit : {source / "src/codegen/external-reference.cc",
                            source / "src/codegen/external-reference-table.cc",
                            source / "src/ic/stub-cache.cc",
                            source / "src/interpreter/bytecodes.cc",
                            source / "src/logging/counters.cc",
                            source / "src/runtime/runtime.cc",
                            fixture / "fixture.cc", fixture / "accessors.cc",
                            fixture / "bytecode-sizes.cc", fixture / "table-loads.cc",
                            fixture / "stub-cache-entries.cc", fixture / "stats-counters.cc"}) {
        auto args = flags;
        const auto object = test.out / unit.filename().replace_extension(".o");
        *std::next(option(args, "-c")) = unit;
        *std::next(option(args, "-o")) = object;
        if (unit.parent_path() == fixture)
            args.push_back("-fno-access-control");
        args.insert(args.end(), {"-ffunction-sections", "-fdata-sections"});
        link.push_back(object);
        builds.push_back(std::async(std::launch::async, [args, &gn] { execute(args, gn); }));
        if (builds.size() == 3) {
            for (auto &build : builds)
                build.get();
            builds.clear();
        }
    }
    for (auto &build : builds)
        build.get();
    const auto executable = test.out / "fixture";
    link.insert(link.end(), {gn / toolchain / "obj/v8/libv8_libbase.a", "-pthread", "-ldl",
                             "-lrt", "-o", executable});
    execute(link, gn);
    execute({executable});
}

void profilerMarker(const TestRun &test, const fs::path &embedded)
{
    const auto generated = readFile(embedded);
    constexpr std::string_view section = ".section .text\n";
    auto start = size_t{0};
    if (!generated.starts_with(section)) {
        start = generated.find("\n.section .text\n");
        require(start != std::string::npos, "Snapshot has no .text section");
        ++start;
    }
    const auto alignment = generated.find("\n.balign ", start);
    require(alignment != std::string::npos, "Snapshot has no code alignment");
    const auto end = generated.find('\n', alignment + 1);
    require(end != std::string::npos, "Snapshot code alignment directive is incomplete");
    const auto marker = test.out / "marker.S";
    writeFile(marker, std::string_view(generated).substr(start, end - start + 1));
    execute({test.cc, "-c", marker, "-o", test.out / "marker.o"});

    const auto nativeSource = test.out / "native.s";
    const auto filSource = test.out / "filc.s";
    execute({test.native, "-E", "-P", embedded, "-o", nativeSource});
    execute({test.cc, "-E", "-P", embedded, "-o", filSource});
    require(readFile(nativeSource).contains("\nv8_code_start_for_profiler_:\n"),
            "Missing native profiler marker");
    require(!readFile(filSource).contains("v8_code_start_for_profiler_"),
            "Fil-C output contains the profiler marker");

    // Compare the native encoding of both preprocessed streams.
    const auto readSections = [&](const fs::path &source) {
        auto object = source;
        object.replace_extension(".o");
        execute({test.native, "-c", source, "-o", object});
        std::istringstream symbols(test.output({"nm", "--defined-only", object}));
        std::string row;
        constexpr std::string_view symbol = " v8_Default_embedded_blob_code_";
        while (std::getline(symbols, row) && !row.ends_with(symbol)) {}
        require(row.ends_with(symbol), "Snapshot code symbol is missing");
        const auto offset = std::stoull(row, nullptr, 16);

        const auto code = test.out / "code";
        const auto metadata = test.out / "metadata";
        execute({"objcopy", "--dump-section", ".text=" + code.string(), "--dump-section",
                 ".rodata=" + metadata.string(), object});
        const auto bytes = readFile(code);
        require(offset < bytes.size() && offset % 4096 == 0,
                "Snapshot code offset is outside its section or lacks page alignment");
        return std::pair{bytes.substr(offset), readFile(metadata)};
    };
    require(readSections(nativeSource) == readSections(filSource),
            "Snapshot builtin bytes or metadata changed");
    std::cout << "Profiler marker stayed native-only and builtin bytes retained page alignment\n";
}

void assemblerTests(const TestRun &test, std::string_view regression)
{
    using namespace SarcasmInput;
    const auto assembler = env("FILC_SARCASM", test.fil / "bin/sarcasm");
    const auto input = test.out / "input.s";
    const auto object = test.out / "input.o";
    const Args assemble{assembler, "--x86_64", input, "-o", object};
    const auto fixture = test.root / "tests/sarcasm" / regression / "fixture.c";
    const auto executable = test.out / "fixture";
    const auto checkInput = [&](std::string_view contents, Args linkOptions = {}) {
        writeFile(input, contents);
        execute(assemble);
        Args link{test.cc, fixture, object, "-o", executable};
        link.insert(link.end(), linkOptions.begin(), linkOptions.end());
        execute(link);
        execute({executable});
    };
    const auto rejectInput = [&](std::string_view contents,
                                 std::initializer_list<std::string_view> diagnostics) {
        writeFile(input, contents);
        test.reject(assemble, diagnostics);
    };

    constexpr std::string_view unsupported = "data in a function body is not supported";
    if (regression == "octa") {
        checkInput(OctaCode);
        checkInput(OctaData, {"-DTEST_DATA"});
        rejectInput(replace(OctaCode, "0x90909090909090909090900000002ab8",
                            "0x100000000000000000000000000000000"),
                    {"expected unsigned hexadecimal .octa literals of at most 128 bits"});
    } else if (regression == "pop-memory") {
        checkInput(PopMemory);
        constexpr auto diagnostic = "memory pop requires a proven spill and a non-stack destination";
        rejectInput(replace(PopMemory, "    pushq %rdx\n", ""), {diagnostic});
        rejectInput(replace(PopMemory, "0x8f, 0x02", "0x8f, 0x04, 0x24"), {diagnostic});
        rejectInput(replace(PopMemory, "0x8f, 0x02", "0x66, 0x8f, 0x02"), {diagnostic});
        const auto result = test.capture({executable, "bounds"}, {}, true);
        require(result.status && result.text.contains("cannot write pointer with ptr >= upper") &&
                result.text.contains("expected 8 writable bytes"), "Unexpected bounds result\n" + result.text);
    } else if (regression == "raw-indirect-call") {
        checkInput(RawIndirectCall);
        rejectInput(replace(RawIndirectCall, " ;! int(int)\n", "\n"),
                    {"indirect call has no signature annotation"});
        rejectInput(replace(RawIndirectCall, ".byte 0xff, 0xd0 ;! int(int)",
                            ".byte 0xff\n    .byte 0xd0 ;! int(int)"), {unsupported});
        rejectInput(replace(RawIndirectCall, "0xff, 0xd0 ;! int(int)",
                            "0xff, 0x10 ;! int(int)"), {unsupported});
        rejectInput(replace(RawIndirectCall, ";! int(ptr, int)", ";! int(long, int)"),
                    {"indirect call target must be a function pointer value"});
        constexpr std::string_view diagnostic{"cannot access pointer with null object"};
        test.reject({executable, "null"}, std::span{&diagnostic, 1});
    } else if (regression == "rex-packed-move") {
        checkInput(RexPackedMove);
        rejectInput(replace(RexPackedMove, "0xf3, 0x48, 0x0f", "0x48, 0xf3, 0x0f"), {unsupported});
    } else if (regression == "rip-relative-lea") {
        checkInput(RipRelativeLea);
        rejectInput(replace(RipRelativeLea, "0x15, 0x10,", "0x15, 0x12,"), {unsupported});
        rejectInput(replace(RipRelativeLea, "0x15, 0x10,", "0x15, 0x7f,"), {unsupported});
    } else if (regression == "stack-slot-restore") {
        const auto reuseInput = test.out / "reuse.s";
        const auto reuseObject = test.out / "reuse.o";
        writeFile(reuseInput, StackSlotReuse);
        execute({assembler, "--x86_64", reuseInput, "-o", reuseObject});
        checkInput(StackSlotRestore, {reuseObject});
        const std::initializer_list<std::string_view> diagnostics{
            "restoring %rsp", "stack access before a mid-function", "stack access into a frame slot"};
        constexpr auto restore = "    movq (%rsp), %rsp";
        for (const auto &replacement : {
                "    movl $0, 4(%rsp)\n    movq (%rsp), %rsp",
                "    subq $8, %rsp\n    movq (%rsp), %rsp",
                "    testl %eax, %eax\n    je .Lrestore\n    movl $0, 4(%rsp)\n.Lrestore:\n    movq (%rsp), %rsp"}) {
            rejectInput(replace(StackSlotRestore, restore, replacement), diagnostics);
        }
        rejectInput(replace(StackSlotRestore, "    call *%rdi",
                            "    movl $0, -4(%r10)\n    call *%rdi"), diagnostics);
        auto outside = replace(StackSlotReuse, "movq %r10, (%rsp)", "movq %r10, 8(%rsp)");
        rejectInput(replace(outside, "movq (%rsp), %rsp", "movq 8(%rsp), %rsp"), diagnostics);
    } else {
        throw std::invalid_argument("Unknown assembler regression " + std::string(regression));
    }
    std::cout << regression << " passed\n";
}

std::string requiredEnv(const char *name)
{
    auto value = env(name);
    require(!value.empty(), "Set " + std::string(name) + " to run this regression");
    return value;
}

struct RootCase
{
    std::string_view name;
    int expected;
    int observed = -1;
};

struct StackRoots
{
    const TestRun &test;
    const fs::path path;
    const std::string compiler = requiredEnv("FILC_PROBE_CC");
    const std::string library = requiredEnv("FILC_RUNTIME_LIBDIR");
    const std::string include = requiredEnv("FILC_RUNTIME_INCLUDE");
    const fs::path loader = test.fil / "lib" / ("ld-fil1-" + architecture() + ".so");

    static std::string architecture()
    {
        utsname info;
        if (uname(&info) != 0)
            check(errno, "uname");
        return info.machine;
    }

    Args invocation(const fs::path &executable, std::string_view scenario = {},
                    std::string alternateLibrary = {}) const
    {
        const auto &lib = alternateLibrary.empty() ? library : alternateLibrary;
        Args args{loader, "--library-path", lib + ":" + (test.fil / "lib").string(), executable};
        if (!scenario.empty())
            args.emplace_back(scenario);
        return args;
    }

    void compileHarness() const
    {
        execute({test.cc, "-I", include, "-O2", "-c", path / "fixture.c",
                 "-o", test.out / "fixture.o"});
    }

    void build(const std::string &cc, std::string_view optimization,
               const fs::path &source, const fs::path &executable, bool instrument = true) const
    {
        const auto object = test.out / "probe.o";
        Args command{cc, std::string(optimization), "-isystem", test.fil / "include",
                     "-c", path / source, "-o", object};
        if (instrument)
            command.insert(command.end(), {"-mllvm", "-filc-probe-root-addresses"});
        execute(command);
        execute({test.cc, "-L" + library, test.out / "fixture.o", object, "-o", executable});
    }

    void checkMasks(const fs::path &executable, std::span<const RootCase> cases) const
    {
        for (const auto &item : cases) {
            const int observed = item.observed < 0 ? item.expected : item.observed;
            const auto summary = std::string(item.name) + " root mask " + std::to_string(observed) +
                                 ", expected " + std::to_string(item.expected);
            test.expect(invocation(executable, item.name), observed != item.expected, summary);
        }
    }
};

void copiedRoots(const StackRoots &roots)
{
    roots.compileHarness();
    const auto baseline = roots.test.out / "baseline";
    const auto experiment = roots.test.out / "experiment";
    const auto verifyBaseline = [&](const char *variable, std::initializer_list<std::string_view> levels,
                                    std::initializer_list<RootCase> cases) {
        const auto cc = env(variable);
        if (cc.empty())
            return;
        for (const auto level : levels) {
            roots.build(cc, level, "copy.c", baseline);
            roots.checkMasks(baseline, cases);
        }
        std::cout << variable << " baseline passed\n";
    };
    verifyBaseline("FILC_BEFORE_COPIES_CC", {"-O0"},
                   {{"single", 1, 0}, {"pair", 3, 0}, {"overlap", 3, 0},
                    {"integer", 0}, {"partial", 0}});
    verifyBaseline("FILC_BEFORE_COPIES_CC", {"-O2"},
                   {{"single", 1}, {"pair", 3}, {"overlap", 3, 0}, {"integer", 0}});
    verifyBaseline("FILC_BEFORE_SCALAR_CC", {"-O0", "-O2"},
                   {{"byte-store", 4, 0}, {"word-store", 4, 0}, {"capless-store", 0}});
    verifyBaseline("FILC_BEFORE_LIFETIME_CC", {"-O1", "-O2"},
                   {{"scope", 7 | (4 << 3), 3 | (3 << 3)}});
    verifyBaseline("FILC_BEFORE_PROMOTED_CC", {"-O0", "-O2"},
                   {{"promoted", 1, 0}, {"promoted-atomic", 1, 0}, {"promoted-overlap", 3, 0},
                    {"promoted-integer", 0}, {"ordinary-heap", 0}});
    verifyBaseline("FILC_BEFORE_PROMOTED_LIFETIME_CC", {"-O1", "-O2"},
                   {{"promoted-scope", 1 | (2 << 6), 1 | (1 << 3) | (2 << 6) | (2 << 9)}});
    verifyBaseline("FILC_BEFORE_DIRECT_ROOT_LIVENESS_CC", {"-O1", "-O2"},
                   {{"loaded-roots", 3 | (2 << 3), 3 | (3 << 3)}});

    constexpr RootCase common[]{
        {"single", 1}, {"pair", 3}, {"overlap", 3}, {"integer", 0},
        {"byte-store", 4}, {"word-store", 4}, {"capless-store", 0},
        {"promoted", 1}, {"promoted-atomic", 1}, {"promoted-overlap", 3},
        {"promoted-integer", 0}, {"ordinary-heap", 0},
    };
    constexpr RootCase partial[]{{"partial", 0}};
    constexpr RootCase lifetime[]{
        {"scope", 7 | (4 << 3)}, {"promoted-scope", 1 | (2 << 6)}, {"loaded-roots", 3 | (2 << 3)},
    };
    for (const std::string_view optimization : {"-O0", "-O1", "-O2"}) {
        roots.build(roots.compiler, optimization, "copy.c", experiment);
        for (int round = 0; round < 20; ++round) {
            roots.checkMasks(experiment, common);
            // Optimized builds emit lifetime markers. At -O0 the partial copy stays a copy.
            roots.checkMasks(experiment, optimization == "-O0" ? std::span<const RootCase>(partial)
                                                                 : std::span<const RootCase>(lifetime));
        }
        std::cout << optimization << " passed 20 rounds of copied-root checks\n";
    }
}

void incomingRoots(const StackRoots &roots)
{
    roots.compileHarness();
    const auto probe = roots.test.out / "probe";
    constexpr RootCase expected[]{{"direct", 1}, {"pair", 3}, {"variadic", 2}};
    if (const auto before = env("FILC_BEFORE_INCOMING_CC"); !before.empty()) {
        constexpr RootCase baseline[]{{"direct", 1, 0}, {"pair", 3, 0}, {"variadic", 2, 0}};
        roots.build(before, "-O2", "holder.c", probe);
        roots.checkMasks(probe, baseline);
    }

    for (const auto optimization : {"-O0", "-O2"}) {
        roots.build(roots.compiler, optimization, "holder.c", probe);
        for (int round = 0; round < 20; ++round)
            roots.checkMasks(probe, expected);
        std::cout << optimization << " passed 20 rounds of incoming-root checks\n";
    }
}

void rematerializedRoots(const StackRoots &roots)
{
    roots.compileHarness();
    const auto probe = roots.test.out / "probe";
    const auto expectRoot = [&](std::string_view scenario, bool found) {
        roots.test.expect(roots.invocation(probe, scenario), found ? 0 : 1,
                          found ? "interior root captured" : "interior root missing");
    };
    if (const auto before = env("FILC_PRE_HOIST_CC"); !before.empty()) {
        roots.build(before, "-O2", "holder.c", probe);
        expectRoot("optional", false);
        expectRoot("two-arms", false);
        expectRoot("straight", true);
    }

    for (const auto optimization : {"-O0", "-O2"}) {
        roots.build(roots.compiler, optimization, "holder.c", probe);
        for (int round = 0; round < 20; ++round) {
            for (const auto scenario : {"optional", "two-arms", "straight"})
                expectRoot(scenario, true);
            for (const auto scenario : {"reload", "other-path", "loop"})
                expectRoot(scenario, false);
        }
        std::cout << optimization << " passed 20 rounds of rematerialized-root checks\n";
    }
}

void runtimeRoots(const StackRoots &roots)
{
    const auto &test = roots.test;
    const auto executable = test.out / "fixture";
    const auto object = test.out / "fixture.o";
    const auto legacy = test.out / "legacy.o";
    const auto use = test.out / "use.o";
    const auto compile = [&](const std::string &cc, const char *level) {
        execute({cc, level, "-isystem", test.fil / "include", "-I", roots.include,
                 "-mllvm", "-filc-probe-root-addresses", "-c", roots.path / "fixture.c", "-o", object});
        execute({test.cc, "-pthread", "-L" + roots.library, object, legacy, use, "-o", executable});
    };
    const auto reject = [&](std::string_view scenario, std::string_view diagnostic) {
        test.reject(roots.invocation(executable, scenario), std::span{&diagnostic, 1});
    };

    for (const auto level : {"-O0", "-O2"}) {
        execute({test.cc, level, "-c", roots.path / "legacy.c", "-o", legacy});
        execute({test.cc, level, "-c", roots.path / "../stack-root-snapshot/use.c", "-o", use});
        if (const auto before = env("FILC_PRE_MARKER_CC"); !before.empty()) {
            compile(before, level);
            reject({}, "mixed stack root mask 0, expected 3");
        }

        compile(roots.compiler, level);
        std::string summary;
        for (int round = 0; round < 20; ++round)
            summary = test.output(roots.invocation(executable));
        std::cout << level << " passed 20 rounds. " << summary << '\n';
        reject("invalid-range", "cannot read 128 bytes when upper - ptr = 111");
        reject("invalid-output", "cannot write 16 bytes when upper - ptr = 8");
        reject("invalid-record-output", "cannot write 32 bytes when upper - ptr = 16");
        reject("overflow-record-output", "stack root output capacity overflows");
        reject("invalid-capability", "cannot read arena pointer with null object");
    }
}

void setjmpRoots(const StackRoots &roots)
{
    roots.compileHarness();
    const auto probe = roots.test.out / "probe";
    const auto check = [&](std::string_view scenario, std::string_view expected,
                           const std::string &library = {}) {
        roots.test.expect(roots.invocation(probe, scenario, library), 0, expected);
    };
    const auto checkBaseline = [&](const std::string &library = {}) {
        check("plain", "plain root mask 1", library);
        check("setjmp", "setjmp root mask 0", library);
        check("setjmp-at-call", "setjmp root mask 0", library);
        check("longjmp", "saved 0, changed 0, child 4, resumed 0", library);
    };

    for (const std::string_view level : {"-O0", "-O1", "-O2"}) {
        if (const auto before = env("FILC_BEFORE_SETJMP_CC"); !before.empty()) {
            roots.build(before, level, "jump.c", probe);
            checkBaseline();
        }
        roots.build(roots.compiler, level, "jump.c", probe);
        for (int round = 0; round < 20; ++round) {
            check("plain", "plain root mask 1");
            check("setjmp-at-call", "setjmp root mask 1");
            if (level != "-O0") {
                check("setjmp", "setjmp root mask 1");
                check("longjmp", "saved 1, changed 2, child 6, resumed 1");
            }
        }
        if (const auto before = env("FILC_BEFORE_SETJMP_LIBDIR"); !before.empty())
            checkBaseline(before);
        roots.build(roots.test.cc, level, "jump.c", probe, false);
        check("longjmp", "saved 0, changed 0, child 0, resumed 0");
        std::cout << level << " passed 20 rounds of setjmp-root checks\n";
    }
}

void snapshotRoots(const TestRun &test)
{
    const auto fixture = test.root / "tests/filc/stack-root-snapshot";
    const fs::path runtime = env("FILC_RUNTIME_PROBE_BUILD", test.root / "build/port-tests/filc-large-reservation");
    const auto baseline = env("FILC_CC", test.cc);
    const auto compiler = requiredEnv("FILC_PROBE_CC");
    const auto include = env("FILC_INCLUDE", test.fil / "include");
    const auto observer = test.out / "observer.o";
    const auto use = test.out / "use.o";
    execute({test.native, "-fPIC", "-pthread", "-nostdinc",
             "-isystem", runtime / "yolo/include", "-isystem", runtime / "os-include",
             "-isystem", runtime / "source/filc/include",
             "-isystem", fs::path(test.output({test.native, "-print-resource-dir"})) / "include",
             "-I", runtime / "source/libpas/src/libpas", "-DPAS_FILC=1", "-O2",
             "-c", fixture / "observer.c", "-o", observer});
    execute({baseline, "-O2", "-c", fixture / "use.c", "-o", use});
    const auto output = test.out / "fixture";
    const auto object = test.out / "fixture.o";
    const auto build = [&](const std::string &cc, const char *optimization, bool instrument) {
        Args args{cc, optimization, "-isystem", include,
                  instrument ? "-DV8_PROBE_HAS_ROOT_ADDRESSES=1" : "-DV8_PROBE_HAS_ROOT_ADDRESSES=0",
                  "-mllvm", "-yolo-assembler", "-c", fixture / "fixture.c", "-o", object};
        if (instrument)
            args.insert(args.end(), {"-mllvm", "-filc-probe-root-addresses"});
        execute(args);
        execute({baseline, "-pthread", object, use, observer, "-o", output});
    };

    for (const auto optimization : {"-O0", "-O2"}) {
        build(baseline, optimization, false);
        test.expect({output}, 1, "current frame returned root mask 0, expected 3");
        build(compiler, optimization, true);
        std::string summary;
        for (int round = 0; round < 20; ++round)
            summary = test.output({output});
        std::cout << optimization << " passed 20 rounds. " << summary << '\n';
    }
}

void rootTests(const TestRun &test, std::string_view regression)
{
    if (regression == "snapshot") {
        snapshotRoots(test);
        return;
    }
    const auto path = test.root / "tests/filc" / ("stack-root-" + std::string(regression));
    const StackRoots roots{test, path};
    if (regression == "copies")
        copiedRoots(roots);
    else if (regression == "incoming-arguments")
        incomingRoots(roots);
    else if (regression == "rematerialization")
        rematerializedRoots(roots);
    else if (regression == "runtime")
        runtimeRoots(roots);
    else if (regression == "setjmp")
        setjmpRoots(roots);
    else
        throw std::invalid_argument("Unknown stack-root regression " + std::string(regression));
}

constexpr auto usage =
    "Usage: build/qt-filc-test external-reference [--unoptimized | --native] GN_DIR V8_SOURCE\n"
    "       build/qt-filc-test libdrm-fourcc GN_DIR\n"
    "       build/qt-filc-test gpu-workarounds GN_DIR\n"
    "       build/qt-filc-test gpu-control-lists GN_DIR\n"
    "       build/qt-filc-test v8-tool-runner GN_DIR\n"
    "       build/qt-filc-test dafsa GN_DIR\n"
    "       build/qt-filc-test spirv-language-header GN_DIR\n"
    "       build/qt-filc-test glslang-headers GN_DIR\n"
    "       build/qt-filc-test spirv-metadata GN_DIR\n"
    "       build/qt-filc-test spirv-core-tables GN_DIR CHROMIUM_SOURCE\n"
    "       build/qt-filc-test lookup-tables GN_DIR\n"
    "       build/qt-filc-test breadcrumb-actions GN_DIR\n"
    "       build/qt-filc-test geolanguage-data GN_DIR\n"
    "       build/qt-filc-test autofill-patterns GN_DIR\n"
    "       build/qt-filc-test permission-strings GN_DIR\n"
    "       build/qt-filc-test ct-log-table GN_DIR\n"
    "       build/qt-filc-test hyphenation-zip GN_DIR\n"
    "       build/qt-filc-test devtools-grd GN_DIR\n"
    "       build/qt-filc-test devtools-compress GN_DIR\n"
    "       build/qt-filc-test devtools-copy GN_DIR\n"
    "       build/qt-filc-test devtools-validation GN_DIR\n"
    "       build/qt-filc-test inspector-protocol GN_DIR\n"
    "       build/qt-filc-test inspector-compat GN_DIR\n"
    "       build/qt-filc-test inspector-client-checks GN_DIR\n"
    "       build/qt-filc-test browser-protocol GN_DIR [content|chrome]\n"
    "       build/qt-filc-test devtools-entrypoints GN_DIR\n"
    "       build/qt-filc-test devtools-tsconfig GN_DIR\n"
    "       build/qt-filc-test devtools-project-config GN_DIR\n"
    "       build/qt-filc-test devtools-type-declarations GN_DIR\n"
    "       build/qt-filc-test devtools-annotated-functions GN_DIR\n"
    "       build/qt-filc-test devtools-extended-signatures GN_DIR\n"
    "       build/qt-filc-test devtools-exported-constants GN_DIR\n"
    "       build/qt-filc-test devtools-enums-and-overloads GN_DIR\n"
    "       build/qt-filc-test devtools-classes GN_DIR\n"
    "       build/qt-filc-test devtools-color-utils GN_DIR\n"
    "       build/qt-filc-test devtools-common GN_DIR\n"
    "       build/qt-filc-test devtools-host GN_DIR\n"
    "       build/qt-filc-test devtools-visual-logging GN_DIR\n"
    "       build/qt-filc-test devtools-module-entrypoint GN_DIR GEN_FILE\n"
    "       build/qt-filc-test devtools-leaf-bundle GN_DIR [GEN_FILE]\n"
    "       build/qt-filc-test devtools-platform-bundle GN_DIR\n"
    "       build/qt-filc-test devtools-i18n GN_DIR\n"
    "       build/qt-filc-test devtools-image-bundle GN_DIR\n"
    "       build/qt-filc-test devtools-lit-bundle GN_DIR\n"
    "       build/qt-filc-test devtools-stylesheet-bundle GN_DIR\n"
    "       build/qt-filc-test devtools-i18n-bundle GN_DIR\n"
    "       build/qt-filc-test devtools-standalone-bundle GN_DIR\n"
    "       build/qt-filc-test devtools-render-coordinator GN_DIR\n"
    "       build/qt-filc-test devtools-dom-extension GN_DIR\n"
    "       build/qt-filc-test devtools-prebuilt-package GN_DIR GEN_FILE\n"
    "       build/qt-filc-test devtools-runtime-enums GN_DIR GEN_FILE\n"
    "       build/qt-filc-test devtools-runtime-bundle GN_DIR\n"
    "       build/qt-filc-test devtools-web-vitals-bundle GN_DIR\n"
    "       build/qt-filc-test devtools-acorn-declarations GN_DIR GEN_FILE\n"
    "       build/qt-filc-test devtools-acorn-bundle GN_DIR\n"
    "       build/qt-filc-test devtools-source-map-scopes GN_DIR\n"
    "       build/qt-filc-test devtools-code-highlighter GN_DIR\n"
    "       build/qt-filc-test devtools-code-highlighter-bundle GN_DIR\n"
    "       build/qt-filc-test devtools-ui-lit GN_DIR\n"
    "       build/qt-filc-test devtools-ui-lit-bundle GN_DIR\n"
    "       build/qt-filc-test devtools-core-i18n-declarations GN_DIR\n"
    "       build/qt-filc-test devtools-core-i18n-bundle GN_DIR\n"
    "       build/qt-filc-test devtools-collect-strings GN_DIR\n"
    "       build/qt-filc-test devtools-minify-json GN_DIR\n"
    "       build/qt-filc-test devtools-assets GN_DIR\n"
    "       build/qt-filc-test devtools-css GN_DIR\n"
    "       build/qt-filc-test webui-css GN_DIR\n"
    "       build/qt-filc-test grit-preprocess GN_DIR\n"
    "       build/qt-filc-test grit-resource-ids GN_DIR\n"
    "       build/qt-filc-test grit-binary-data-pack GN_DIR\n"
    "       build/qt-filc-test grit-plain-message-pack GN_DIR\n"
    "       build/qt-filc-test grit-generated-data-pack GN_DIR\n"
    "       build/qt-filc-test grit-lottie-data-pack GN_DIR\n"
    "       build/qt-filc-test grit-localized-data-pack GN_DIR\n"
    "       build/qt-filc-test grit-chrome-locale-packs GN_DIR\n"
    "       build/qt-filc-test grit-components-locale-pack GN_DIR\n"
    "       build/qt-filc-test grit-qt-browser-pak GN_DIR\n"
    "       build/qt-filc-test mojom-enum-modules GN_DIR\n"
    "       build/qt-filc-test mojom-geometry-module GN_DIR\n"
    "       build/qt-filc-test mojom-geometry-variants GN_DIR FLAGS_DIR\n"
    "       build/qt-filc-test mojom-enum-bindings GN_DIR FLAGS_GN_DIR\n"
    "       build/qt-filc-test mojom-enum-variants GN_DIR FLAGS_GN_DIR\n"
    "       build/qt-filc-test mojom-platform-enums GN_DIR FLAGS_GN_DIR\n"
    "       build/qt-filc-test mojom-ui-enums GN_DIR FLAGS_GN_DIR\n"
    "       build/qt-filc-test mojom-ax-enums GN_DIR\n"
    "       build/qt-filc-test mojom-ax-bindings SHARED_GN_DIR ORDINARY_GN_DIR BLINK_GN_DIR FLAGS_GN_DIR\n"
    "       build/qt-filc-test webrtc-field-trials GN_DIR\n"
    "       build/qt-filc-test libyuv-mjpeg GN_DIR CHROMIUM_DIR JPEG_PREFIX\n"
    "       build/qt-filc-test angle-commit-id GN_DIR\n"
    "       build/qt-filc-test permissions-policy-features GN_DIR\n"
    "       build/qt-filc-test permissions-policy-public-names GN_DIR\n"
    "       build/qt-filc-test chromium-flat-map CHROMIUM_DIR GN_DIR\n"
    "       build/qt-filc-test webui-html GN_DIR\n"
    "       build/qt-filc-test blink-names GN_DIR\n"
    "       build/qt-filc-test blink-media-features GN_DIR\n"
    "       build/qt-filc-test blink-atrule-descriptors GN_DIR\n"
    "       build/qt-filc-test blink-tries GN_DIR\n"
    "       build/qt-filc-test blink-colors GN_DIR\n"
    "       build/qt-filc-test blink-deprecations GN_DIR\n"
    "       build/qt-filc-test blink-feature-mojom RUNTIME_GN_DIR ORIGIN_GN_DIR\n"
    "       build/qt-filc-test blink-feature-bindings RUNTIME_GN_DIR ORIGIN_GN_DIR FLAGS_GN_DIR\n"
    "       build/qt-filc-test v8-build-config GN_DIR [TARGET]\n"
    "       build/qt-filc-test blink-internal-runtime-flags GN_DIR\n"
    "       build/qt-filc-test blink-internal-settings GN_DIR\n"
    "       build/qt-filc-test blink-settings-base GN_DIR\n"
    "       build/qt-filc-test blink-document-policy GN_DIR\n"
    "       build/qt-filc-test quick-effect-maker-ui BUILD_DIR INSTALL_PREFIX\n"
    "       build/qt-filc-test google-api-key-check GN_EXECUTABLE CHROMIUM_SOURCE GN_DIR\n"
    "       build/qt-filc-test profiler-marker EMBEDDED.S\n"
    "       build/qt-filc-test sarcasm CASE\n"
    "       build/qt-filc-test stack-root CASE\n";

}  // namespace

int main(int argc, char *argv[])
{
    if (argc == 2 && std::string_view(argv[1]) == "--help") {
        std::cout << usage;
        return 0;
    }
    try {
        const rlimit coreLimit{0, 0};
        if (setrlimit(RLIMIT_CORE, &coreLimit) != 0)
            check(errno, "setrlimit");
        const std::span arguments(argv, argc);
        if (argc < 2)
            throw std::invalid_argument(usage);
        const std::string_view command = arguments[1];
        if (command == "external-reference") {
            const bool unoptimized = argc == 5 && std::string_view(arguments[2]) == "--unoptimized";
            const bool native = argc == 5 && std::string_view(arguments[2]) == "--native";
            require(argc == 4 || unoptimized || native, usage);
            externalReferences(TestRun{}, fs::absolute(arguments[argc - 2]),
                               fs::absolute(arguments[argc - 1]), unoptimized, native);
        } else if (argc == 3 && command == "libdrm-fourcc") {
            libdrmFourcc(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "gpu-workarounds") {
            gpuWorkarounds(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "gpu-control-lists") {
            gpuControlLists(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "v8-tool-runner") {
            v8ToolRunner(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "dafsa") {
            dafsaTables(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "spirv-language-header") {
            spirvLanguageHeader(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "glslang-headers") {
            glslangHeaders(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "spirv-metadata") {
            spirvMetadata(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 4 && command == "spirv-core-tables") {
            spirvCoreTables(TestRun{}, fs::absolute(arguments[2]), fs::absolute(arguments[3]));
        } else if (argc == 3 && command == "lookup-tables") {
            lookupTables(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "breadcrumb-actions") {
            breadcrumbActions(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "geolanguage-data") {
            geolanguageData(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "autofill-patterns") {
            autofillPatterns(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "permission-strings") {
            permissionStrings(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "ct-log-table") {
            ctLogTable(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "hyphenation-zip") {
            hyphenationZip(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-grd") {
            devToolsGrd(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-compress") {
            devToolsCompression(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-copy") {
            devToolsCopy(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-validation") {
            devToolsValidation(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "inspector-protocol") {
            inspectorProtocol(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "inspector-compat") {
            inspectorCompatibility(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "inspector-client-checks") {
            inspectorClientChecks(TestRun{}, fs::absolute(arguments[2]));
        } else if ((argc == 3 || argc == 4) && command == "browser-protocol") {
            browserProtocol(TestRun{}, fs::absolute(arguments[2]), argc == 4 ? arguments[3] : "");
        } else if (argc == 3 && command == "devtools-entrypoints") {
            devToolsEntrypoints(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-tsconfig") {
            devToolsTsconfig(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-project-config") {
            devToolsProjectConfig(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-type-declarations") {
            devToolsTypeDeclarations(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-annotated-functions") {
            devToolsRuntimeTypeScript(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-extended-signatures") {
            devToolsExtendedSignatures(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-exported-constants") {
            devToolsExportedConstants(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-enums-and-overloads") {
            devToolsEnumsAndOverloads(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-classes") {
            devToolsClasses(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-color-utils") {
            devToolsColorUtils(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-common") {
            devToolsCommon(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-host") {
            devToolsHost(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-visual-logging") {
            devToolsVisualLogging(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 4 && command == "devtools-module-entrypoint") {
            devToolsModuleEntrypoint(TestRun{}, fs::absolute(arguments[2]), arguments[3]);
        } else if ((argc == 3 || argc == 4) && command == "devtools-leaf-bundle") {
            devToolsLeafBundle(TestRun{}, fs::absolute(arguments[2]), argc == 4 ? arguments[3] :
                    "gen/third_party/devtools-frontend/src/front_end/third_party/intl-messageformat/intl-messageformat.js");
        } else if (argc == 3 && command == "devtools-platform-bundle") {
            devToolsPlatformBundle(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-i18n") {
            devToolsI18n(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-image-bundle") {
            devToolsImageBundle(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-lit-bundle") {
            devToolsLitBundle(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-stylesheet-bundle") {
            devToolsStylesheetBundle(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-i18n-bundle") {
            devToolsI18nBundle(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-standalone-bundle") {
            devToolsStandaloneBundle(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-render-coordinator") {
            devToolsRenderCoordinator(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-dom-extension") {
            devToolsDomExtension(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 4 && command == "devtools-prebuilt-package") {
            devToolsPrebuiltPackage(TestRun{}, fs::absolute(arguments[2]), arguments[3]);
        } else if (argc == 4 && command == "devtools-runtime-enums") {
            devToolsRuntimeEnums(TestRun{}, fs::absolute(arguments[2]), arguments[3]);
        } else if (argc == 3 && command == "devtools-runtime-bundle") {
            devToolsRuntimeBundle(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-web-vitals-bundle") {
            devToolsWebVitalsBundle(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 4 && command == "devtools-acorn-declarations") {
            devToolsAcornDeclarations(TestRun{}, fs::absolute(arguments[2]), arguments[3]);
        } else if (argc == 3 && command == "devtools-acorn-bundle") {
            devToolsAcornBundle(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-source-map-scopes") {
            devToolsSourceMapScopes(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-code-highlighter") {
            devToolsCodeHighlighter(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-code-highlighter-bundle") {
            devToolsCodeHighlighterBundle(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-ui-lit") {
            devToolsUiLit(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-ui-lit-bundle") {
            devToolsUiLitBundle(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-core-i18n-declarations") {
            devToolsCoreI18nDeclarations(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-core-i18n-bundle") {
            devToolsCoreI18nBundle(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-collect-strings") {
            devToolsCollectStrings(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-minify-json") {
            devToolsMinifyJson(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-assets") {
            devToolsAssets(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "devtools-css") {
            devToolsCss(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "webui-css") {
            webUiCss(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "grit-preprocess") {
            gritPreprocess(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "grit-resource-ids") {
            gritResourceIds(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "grit-binary-data-pack") {
            gritBinaryDataPack(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "grit-plain-message-pack") {
            gritPlainMessagePack(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "grit-generated-data-pack") {
            gritGeneratedDataPack(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "grit-lottie-data-pack") {
            gritLottieDataPack(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "grit-localized-data-pack") {
            gritLocalizedDataPack(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "grit-chrome-locale-packs") {
            gritChromeLocalePacks(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "grit-components-locale-pack") {
            gritComponentsLocalePack(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "grit-qt-browser-pak") {
            gritQtBrowserPack(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "mojom-enum-modules") {
            mojomEnumModules(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "mojom-geometry-module") {
            mojomGeometryModule(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 4 && command == "mojom-geometry-variants") {
            mojomGeometryVariants(TestRun{}, fs::absolute(arguments[2]), fs::absolute(arguments[3]));
        } else if (argc == 4 && command == "mojom-enum-bindings") {
            mojomEnumBindings(TestRun{}, fs::absolute(arguments[2]), fs::absolute(arguments[3]));
        } else if (argc == 4 && command == "mojom-enum-variants") {
            mojomEnumVariants(TestRun{}, fs::absolute(arguments[2]), fs::absolute(arguments[3]));
        } else if (argc == 4 && command == "mojom-platform-enums") {
            mojomPlatformEnums(TestRun{}, fs::absolute(arguments[2]), fs::absolute(arguments[3]));
        } else if (argc == 4 && command == "mojom-ui-enums") {
            mojomUiEnums(TestRun{}, fs::absolute(arguments[2]), fs::absolute(arguments[3]));
        } else if (argc == 3 && command == "mojom-ax-enums") {
            mojomAxEnums(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 6 && command == "mojom-ax-bindings") {
            mojomAxBindings(TestRun{}, fs::absolute(arguments[2]), fs::absolute(arguments[3]),
                            fs::absolute(arguments[4]), fs::absolute(arguments[5]));
        } else if (argc == 3 && command == "webrtc-field-trials") {
            webRtcFieldTrials(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 5 && command == "libyuv-mjpeg") {
            libyuvMjpeg(TestRun{}, fs::absolute(arguments[2]), fs::absolute(arguments[3]),
                        fs::absolute(arguments[4]));
        } else if (argc == 3 && command == "angle-commit-id") {
            angleCommitId(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "permissions-policy-features") {
            permissionsPolicyFeatures(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "permissions-policy-public-names") {
            publicPermissionsPolicyNames(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 4 && command == "chromium-flat-map") {
            chromiumFlatMap(TestRun{}, fs::absolute(arguments[2]), fs::absolute(arguments[3]));
        } else if (argc == 3 && command == "webui-html") {
            webUiHtml(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "blink-names") {
            blinkNames(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "blink-media-features") {
            blinkMediaFeatures(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "blink-atrule-descriptors") {
            blinkAtRuleDescriptors(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "blink-tries") {
            blinkTries(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "blink-colors") {
            blinkColors(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "blink-deprecations") {
            blinkDeprecations(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 4 && command == "blink-feature-mojom") {
            blinkFeatureMojom(TestRun{}, fs::absolute(arguments[2]), fs::absolute(arguments[3]));
        } else if (argc == 5 && command == "blink-feature-bindings") {
            blinkFeatureBindings(TestRun{}, fs::absolute(arguments[2]), fs::absolute(arguments[3]),
                                 fs::absolute(arguments[4]));
        } else if ((argc == 3 || argc == 4) && command == "v8-build-config") {
            v8BuildConfig(TestRun{}, fs::absolute(arguments[2]),
                          argc == 4 ? fs::path(arguments[3]) : fs::path("v8_build_config.json"));
        } else if (argc == 3 && command == "blink-internal-runtime-flags") {
            blinkInternalRuntimeFlags(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "blink-internal-settings") {
            blinkInternalSettings(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "blink-settings-base") {
            blinkSettingsBase(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 3 && command == "blink-document-policy") {
            blinkDocumentPolicy(TestRun{}, fs::absolute(arguments[2]));
        } else if (argc == 4 && command == "quick-effect-maker-ui") {
            quickEffectMakerUi(TestRun{}, fs::absolute(arguments[2]), fs::absolute(arguments[3]));
        } else if (argc == 5 && command == "google-api-key-check") {
            googleApiKeyCheck(TestRun{}, fs::absolute(arguments[2]), fs::absolute(arguments[3]),
                              fs::absolute(arguments[4]));
        } else if (argc == 3 && command == "profiler-marker") {
            profilerMarker(TestRun{}, arguments[2]);
        } else if (argc == 3 && command == "sarcasm") {
            assemblerTests(TestRun{}, arguments[2]);
        } else if (argc == 3 && command == "stack-root") {
            rootTests(TestRun{}, arguments[2]);
        } else {
            throw std::invalid_argument(usage);
        }
    } catch (const std::exception &failure) {
        std::cerr << failure.what() << '\n';
        return 1;
    }
}
