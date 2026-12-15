#include "process.h"

#include <fstream>
#include <iostream>
#include <string_view>

#ifndef __FILC__
#error Build this program with fil++.
#endif

namespace {

constexpr std::string_view logSetting = "logdir = ";

struct ReplayPaths
{
    fs::path recipe;
    fs::path output;
    fs::path logs;
    fs::path cmakeGen;
};

std::ifstream openInput(const fs::path &path)
{
    std::ifstream input(path);
    if (!input)
        throw std::runtime_error("Cannot read " + path.string());
    input.exceptions(std::ios::badbit);
    return input;
}

void replace(std::string &line, std::string_view from, std::string_view to)
{
    for (auto position = line.find(from); position != std::string::npos;
         position = line.find(from, position + to.size())) {
        line.replace(position, from.size(), to);
    }
}

void removeLegacyInclude(std::string &line)
{
    // The staged Fil++ driver supplies this system include with --filc-include.
    constexpr std::string_view flag = " -I/opt/fil/include";
    for (auto position = line.find(flag); position != std::string::npos;
         position = line.find(flag, position)) {
        const auto end = position + flag.size();
        if (end == line.size() || line[end] == ' ')
            line.erase(position, flag.size());
        else
            position = end;
    }
}

fs::path recipeLogs(const fs::path &recipe)
{
    auto input = openInput(recipe / ".part1/part1.ninja");
    for (std::string line; std::getline(input, line);) {
        if (line.starts_with(logSetting))
            return line.substr(logSetting.size());
    }
    throw std::runtime_error("The recipe has no logdir assignment");
}

void exportGraph(const fs::path &inputPath, const fs::path &stagedPath,
                 const ReplayPaths &paths, const fs::path &responses)
{
    auto input = openInput(inputPath);
    std::ofstream generated(stagedPath);
    generated.exceptions(std::ios::failbit | std::ios::badbit);
    const auto recipePrefix = paths.recipe.string() + "/";
    const auto outputPrefix = paths.output.string() + "/";
    const auto responsePrefix = responses.string() + "/";
    const auto outputResponses = (paths.output / ".part1/response").string() + "/";
    const auto staleInclude = "-I" + paths.cmakeGen.string();
    const auto generatedInclude = "-I" + (paths.output / "gen").string();
    for (std::string line; std::getline(input, line);) {
        if (line.starts_with(logSetting)) {
            generated << logSetting << paths.logs.string() << '\n';
            continue;
        }
        replace(line, responsePrefix, outputResponses);
        replace(line, recipePrefix, outputPrefix);
        replace(line, "$logdir/response/", "$builddir/response/");
        if (line.starts_with("  compile = ")) {
            removeLegacyInclude(line);
            replace(line, staleInclude + "/", generatedInclude + "/");
            replace(line, staleInclude + " ", generatedInclude + " ");
            if (line.ends_with(staleInclude))
                line.replace(line.size() - staleInclude.size(), staleInclude.size(), generatedInclude);
            if (line.find(" -o qt-build/src/core/api/") != std::string::npos
                    && line.find(" " + generatedInclude + " ") == std::string::npos)
                throw std::runtime_error("Qt Core command lacks the replay gen include. Check CMAKE_GN_GEN.");
        }
        generated << line << '\n';
    }
    generated.close();
}

void copyInput(const fs::path &recipe, const fs::path &staging, const fs::path &relative)
{
    fs::create_directories((staging / relative).parent_path());
    fs::copy_file(recipe / relative, staging / relative);
}

void exposeQtFeatureHeaders(const fs::path &generated, const fs::path &cmakeGen)
{
    // GN places these embedder headers under the encoded absolute Qt output
    // path. Qt includes them by basename through its generated include root.
    const auto embedderPath = fs::path("ABS_PATH") / cmakeGen.parent_path().relative_path();
    for (const auto *name : {"qt_api_features.h", "qt_permission_features.h"}) {
        const auto target = embedderPath / name;
        if (!fs::is_regular_file(generated / target))
            throw std::runtime_error("Missing generated Qt feature header " + target.string());
        const auto alias = generated / name;
        if (fs::is_symlink(alias) && fs::read_symlink(alias) == target)
            continue;
        if (fs::exists(fs::symlink_status(alias)))
            throw std::runtime_error("Unexpected generated Qt feature header " + alias.string());
        fs::create_symlink(target, alias);
    }
}

void prepare(const ReplayPaths &paths)
{
    const auto &[recipe, output, logs, cmakeGen] = paths;
    // The bounded graph resolves Chromium source and dependency paths relative
    // to the milestone directory.
    if (recipe.parent_path() != output.parent_path() || fs::exists(fs::symlink_status(output)))
        throw std::runtime_error("The replay output must be a new sibling of the recipe");
    for (const auto &path : {recipe, output, logs, cmakeGen}) {
        if (path.string().find_first_not_of(
                "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789/._-") != std::string::npos)
            throw std::runtime_error("Unsupported characters in Ninja path " + path.string());
    }
    const auto originalLogs = fs::weakly_canonical(recipeLogs(recipe));
    if (logs == originalLogs || logs == recipe || logs == output
            || logs.string().starts_with(recipe.string() + "/")
            || logs.string().starts_with(output.string() + "/"))
        throw std::runtime_error("Use a separate directory for replay logs");
    const auto logClaim = logs / ".replay-output";
    if (fs::exists(logClaim) || fs::exists(logs / "compiled.ok"))
        throw std::runtime_error("The log directory already belongs to a build");
    if (!fs::is_regular_file(recipe / "gen/components/spellcheck/spellcheck_buildflags.h"))
        throw std::runtime_error("The recipe is missing its generated Chromium headers");

    const auto localResponses = recipe / ".part1/response";
    const auto responses = fs::is_directory(localResponses)
            ? localResponses : originalLogs / "response";
    const TemporaryDirectory pending(output.parent_path());
    const auto staging = pending.path / "output";
    fs::create_directories(staging / ".part1");
    fs::create_directories(staging / "qt-build/lib");
    fs::create_directories(staging / "qt-build/libexec");
    fs::copy(recipe / "gen", staging / "gen",
             fs::copy_options::recursive | fs::copy_options::copy_symlinks);
    fs::copy(responses, staging / ".part1/response", fs::copy_options::recursive);
    for (const auto *name : {"part1.ninja", "qt.ninja", "compiler-abi.ninja"}) {
        exportGraph(recipe / ".part1" / name, staging / ".part1" / name, paths, responses);
    }
    exposeQtFeatureHeaders(staging / "gen", cmakeGen);
    for (const auto *name : {".part1/toolchain-abi.cpp", "icudtl.dat",
                             "QtWebEngineCore_ldir.rsp", "QtWebEngineCore_lflags.rsp",
                             "QtWebEngineCore_libs.rsp"}) {
        copyInput(recipe, staging, name);
    }
    const fs::path pch = "qt-build/src/core/api/CMakeFiles/WebEngineCore.dir";
    copyInput(recipe, staging, pch / "cmake_pch.hxx");
    copyInput(recipe, staging, pch / "cmake_pch.hxx.cxx");
    fs::create_directories(logs);
    if (!fs::create_directory(logClaim))
        throw std::runtime_error("The log directory already belongs to a replay");
    try {
        fs::rename(staging, output);
    } catch (...) {
        std::error_code ignored;
        fs::remove(logClaim, ignored);
        throw;
    }
}

} // namespace

int main(int argc, char **argv)
{
    if (argc != 5) {
        std::cerr << "Usage: replay-webengine RECIPE NEW_OUTPUT LOGS CMAKE_GN_GEN\n";
        return 2;
    }
    try {
        prepare({fs::canonical(argv[1]), fs::weakly_canonical(argv[2]),
                 fs::weakly_canonical(argv[3]), fs::weakly_canonical(argv[4])});
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
