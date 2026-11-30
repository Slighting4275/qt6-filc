#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>

#ifndef __FILC__
#error Build this program with fil++.
#endif

namespace fs = std::filesystem;
using namespace std::string_literals;
using Args = std::vector<std::string>;

class TemporaryDirectory
{
public:
    explicit TemporaryDirectory(const fs::path &parent)
    {
        fs::create_directories(parent);
        auto pattern = (parent / ".qt-filc-XXXXXX").string();
        if (!mkdtemp(pattern.data()))
            throw std::system_error(errno, std::generic_category(), pattern);
        path = pattern;
    }

    ~TemporaryDirectory()
    {
        std::error_code ignored;
        fs::remove_all(path, ignored);
    }

    TemporaryDirectory(const TemporaryDirectory &) = delete;
    TemporaryDirectory &operator=(const TemporaryDirectory &) = delete;
    fs::path path;
};

const std::string qtVersion = "6.12.1";
const std::string vulkanVersion = "1.4.363";

std::string env(const char *name, std::string fallback = {})
{
    const char *value = std::getenv(name);
    return value && *value ? value : fallback;
}

void setEnv(const char *name, const std::string &value)
{
    if (setenv(name, value.c_str(), 1) == -1)
        throw std::system_error(errno, std::generic_category(), name);
}

void check(int error, const std::string &operation)
{
    if (error)
        throw std::system_error(error, std::generic_category(), operation);
}

int run(const Args &args, const fs::path &directory = {}, const fs::path &output = {})
{
    std::vector<char *> argv;
    for (const auto &arg : args)
        argv.push_back(const_cast<char *>(arg.c_str()));
    argv.push_back(nullptr);

    posix_spawn_file_actions_t actions;
    check(posix_spawn_file_actions_init(&actions), "posix_spawn_file_actions_init");
    int error = 0;
    if (!directory.empty())
        error = posix_spawn_file_actions_addchdir_np(&actions, directory.c_str());
    if (!error && !output.empty())
        error = posix_spawn_file_actions_addopen(
                &actions, 1, output.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0666);
    pid_t child = -1;
    if (!error)
        error = posix_spawnp(&child, argv[0], &actions, nullptr, argv.data(), environ);
    posix_spawn_file_actions_destroy(&actions);
    check(error, args.front());

    int status;
    while (waitpid(child, &status, 0) == -1) {
        if (errno != EINTR)
            check(errno, "waitpid");
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}

void execute(const Args &args, const fs::path &directory = {}, const fs::path &output = {})
{
    int result = run(args, directory, output);
    if (result)
        throw std::runtime_error(args.front() + " exited with status " + std::to_string(result));
}

struct Build
{
    const fs::path root = fs::read_symlink("/proc/self/exe").parent_path().parent_path();
    const fs::path source = root / "src";
    const fs::path build = root / "build";
    const fs::path fil = env("FILC_ROOT", "/opt/fil");
    const fs::path prefix = env("QT_FILC_PREFIX", "/opt/qt6-filc");
    const fs::path deps = env("QT_FILC_DEPS_PREFIX", "/opt/synthshorts-filc-gtk4");
    const fs::path desktop = env("QT_FILC_DESKTOP_DEPS_PREFIX", build / "desktop-deps");
    const fs::path stage = env("QT_FILC_DESKTOP_INSTALL_PREFIX", build / "qt-desktop-stage");
    const fs::path filSource = env("FILC_SOURCE_DIR", fs::path(env("HOME")) / "src/fil-c");
    const std::string jobs = env("JOBS", "5");
    const fs::path host = env("QT_HOST_PATH", "/usr");

    explicit Build()
    {
        if (!fs::is_regular_file(root / "SHA256SUMS"))
            throw std::runtime_error("Build this executable as build/qt-filc inside the checkout");

        setEnv("CC", tool("filcc"));
        setEnv("CXX", tool("fil++"));
        setEnv("NM", tool("nm"));
        setEnv("CONFIG_SHELL", tool("bash"));
        setEnv("PATH", (fil / "bin").string() + ":" + env("PATH"));
        setEnv("PKG_CONFIG_LIBDIR", pkgConfig(prefix) + ":" + pkgConfig(deps) + ":" +
               (fil / "lib/pkgconfig").string());
        setEnv("PKG_CONFIG_PATH", "");
        setEnv("LDFLAGS", "-Wl,-rpath," + (prefix / "lib").string() + ":" +
               (deps / "lib").string() + ":" + (fil / "lib").string() +
               " -L" + (prefix / "lib").string() + " -L" + (deps / "lib").string());
        setEnv("CPPFLAGS", "-I" + (prefix / "include").string());
        setEnv("CFLAGS", "-O2 -g");
        setEnv("CXXFLAGS", "-O2 -g");
    }

    std::string tool(std::string_view name) const
    {
        return (fil / "bin" / name).string();
    }

    static std::string pkgConfig(const fs::path &directory)
    {
        return (directory / "lib/pkgconfig").string() + ":" +
               (directory / "share/pkgconfig").string();
    }

    void fetch(const std::string &archive, const std::string &url, const std::string &hash) const
    {
        fs::create_directories(source);
        const fs::path destination = source / archive;
        const TemporaryDirectory scratch(source);
        const fs::path partial = scratch.path / archive;
        const fs::path checksum = scratch.path / "SHA256SUMS";
        const bool download = !fs::is_regular_file(destination);
        if (download)
            execute({tool("curl"), "-fL", "--retry", "3", "-o", partial, url});
        {
            std::ofstream manifest(checksum);
            manifest.exceptions(std::ios::failbit | std::ios::badbit);
            manifest << hash << "  " << archive << '\n';
            manifest.close();
        }
        int result = run({tool("sha256sum"), "-c", checksum}, download ? scratch.path : source);
        if (result)
            throw std::runtime_error("Checksum mismatch for " + archive);
        if (download)
            fs::rename(partial, destination);
    }

    std::string checksum(const std::string &archive) const
    {
        std::ifstream manifest(root / "SHA256SUMS");
        std::string hash, name;
        while (manifest >> hash >> name) {
            if (name == archive)
                return hash;
        }
        throw std::runtime_error("Missing checksum for " + archive);
    }

    void fetchSources() const
    {
        const std::string qtDownloads = "https://download.qt.io/official_releases/qt/6.12/" +
                qtVersion + "/submodules/";
        for (auto module : {"qtbase", "qtdeclarative"}) {
            const auto archive = module + "-everywhere-src-"s + qtVersion + ".tar.xz";
            fetch(archive, qtDownloads + archive, checksum(archive));
        }
        for (auto project : {"Vulkan-Headers", "Vulkan-Loader"}) {
            const auto archive = project + "-"s + vulkanVersion + ".tar.gz";
            fetch(archive, "https://codeload.github.com/KhronosGroup/"s + project +
                  "/tar.gz/refs/tags/v" + vulkanVersion, checksum(archive));
        }
        const std::string dbus = "dbus-1.16.4.tar.xz";
        fetch(dbus, "https://dbus.freedesktop.org/releases/dbus/" + dbus, checksum(dbus));
        const std::string xkb = "libxkbcommon-xkbcommon-1.13.2.tar.gz";
        fetch(xkb, "https://github.com/xkbcommon/libxkbcommon/archive/refs/tags/xkbcommon-1.13.2.tar.gz",
              checksum(xkb));
        for (auto package : xcbPackages) {
            const auto archive = std::string(package) + ".tar.xz";
            fetch(archive, "https://xorg.freedesktop.org/archive/individual/lib/" + archive, checksum(archive));
        }
    }

    void extract(const fs::path &archive, const fs::path &destination) const
    {
        fs::create_directories(destination);
        execute({tool("tar"), "-C", destination, "-xf", archive});
    }

    void patch(const fs::path &tree, const fs::path &file, bool alreadyApplied = false) const
    {
        if (alreadyApplied &&
            run({tool("patch"), "--batch", "--reverse", "--dry-run", "-s", "-p1", "-i", file}, tree) == 0)
            return;
        execute({tool("patch"), "--batch", "--forward", "-p1", "-i", file}, tree);
    }

    void prepareQt(const std::string &module) const
    {
        if (module != "qtbase" && module != "qtdeclarative")
            throw std::runtime_error("prepare-qt accepts qtbase or qtdeclarative");
        const std::string name = module + "-everywhere-src-" + qtVersion;
        const fs::path tree = build / name;
        if (fs::exists(tree))
            throw std::runtime_error(tree.string() + " already exists. Move it aside to prepare a fresh tree");

        extract(source / (name + ".tar.xz"), build);
        std::vector<fs::path> patches;
        for (const auto &file : fs::directory_iterator(root / "patches" / module)) {
            if (file.path().extension() == ".patch")
                patches.push_back(file.path());
        }
        std::sort(patches.begin(), patches.end());
        for (const auto &file : patches)
            patch(tree, file);
    }

    void configureQt(bool sharedDesktop, const Args &overrides) const
    {
        Args args = {"cmake", "-S", build / ("qtbase-everywhere-src-" + qtVersion),
                     "-B", build / "qt-build", "-G", "Ninja",
                     cmakeToolchain(sharedDesktop || !env("QT_FILC_DESKTOP_DEPS_PREFIX").empty()),
                     "-DQT_HOST_PATH=" + host.string(),
                     "-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_C_FLAGS=-g", "-DCMAKE_CXX_FLAGS=-g",
                     "-DCMAKE_INSTALL_PREFIX=" + (prefix / "qt6").string(), "-DBUILD_SHARED_LIBS=OFF",
                     "-DQT_BUILD_EXAMPLES=OFF", "-DQT_BUILD_TESTS=OFF", "-DQT_BUILD_BENCHMARKS=OFF",
                     "-DQT_GENERATE_SBOM=OFF", "-DINPUT_opengl=no"};
        const Args enabled = {"xcb", "xcb_xlib", "xlib", "xkbcommon", "xkbcommon_x11", "fontconfig",
            "freetype", "system_freetype", "harfbuzz", "system_harfbuzz", "system_pcre2", "system_zlib",
            "system_png", "system_jpeg", "dbus", "dbus_linked", "openssl", "openssl_linked", "sql",
            "sql_sqlite", "concurrent", "testlib"};
        const Args disabled = {"opengl", "vulkan", "egl", "wayland", "glib", "icu", "system_sqlite",
            "sql_psql", "sql_mysql", "sql_odbc", "sql_ibase", "printsupport", "libudev", "evdev",
            "libinput", "tslib", "mtdev", "linuxfb", "vnc", "eglfs", "journald", "backtrace", "gssapi",
            "reduce_relocations", "version_tagging", "valgrind", "intelcet", "stack_protector",
            "stack_clash_protection"};
        for (const auto &feature : enabled)
            args.push_back("-DFEATURE_" + feature + "=ON");
        for (const auto &feature : disabled)
            args.push_back("-DFEATURE_" + feature + "=OFF");
        if (sharedDesktop) {
            setEnv("QT_FILC_DESKTOP_DEPS_PREFIX", desktop);
            args.insert(args.end(), {"-B", build / "qt-desktop-build", "-DCMAKE_INSTALL_PREFIX=" + stage.string(),
                "-DCMAKE_C_FLAGS=-g1", "-DCMAKE_CXX_FLAGS=-g1", "-DBUILD_SHARED_LIBS=ON",
                "-DFEATURE_wayland=ON", "-DFEATURE_printsupport=ON", "-DFEATURE_cups=ON",
                "-DFEATURE_glib=ON", "-DFEATURE_icu=ON", "-DINPUT_opengl=es2",
                "-DFEATURE_opengl=ON", "-DFEATURE_egl=ON"});
        }
        args.insert(args.end(), overrides.begin(), overrides.end());
        execute(args, root);
    }

    void configureDeclarative(const Args &overrides) const
    {
        setEnv("QT_FILC_DESKTOP_DEPS_PREFIX", desktop);
        const auto qtbase = env("QTBASE_BUILD_DIR", build / "qt-desktop-build");
        Args args = {"cmake", "-S", build / ("qtdeclarative-everywhere-src-" + qtVersion),
                     "-B", build / "qtdeclarative-desktop-build", "-G", "Ninja", cmakeToolchain(true),
                     "-DQT_HOST_PATH=" + host.string(),
                     "-DCMAKE_FIND_ROOT_PATH=" + qtbase, "-DCMAKE_PREFIX_PATH=" + qtbase,
                     "-DCMAKE_INSTALL_PREFIX=" + stage.string(), "-DCMAKE_BUILD_TYPE=Release",
                     "-DCMAKE_C_FLAGS=-g1", "-DCMAKE_CXX_FLAGS=-g1", "-DBUILD_SHARED_LIBS=ON",
                     "-DQT_BUILD_TESTS=OFF", "-DQT_BUILD_EXAMPLES=OFF", "-DQT_GENERATE_SBOM=OFF",
                     "-DFEATURE_qml_jit=OFF"};
        args.insert(args.end(), overrides.begin(), overrides.end());
        execute(args, root);
    }

    static constexpr std::string_view xcbPackages[] = {
        "xcb-util-0.4.1", "xcb-util-renderutil-0.3.10", "xcb-util-image-0.4.1",
        "xcb-util-keysyms-0.4.1", "xcb-util-wm-0.4.2", "xcb-util-cursor-0.1.6"
    };

    void buildDependencies() const;
    void buildDesktop() const;
    void buildIntelMesa() const;
    void buildVulkan() const;
    void makePatch() const;
    fs::path generateToolchain(bool desktopEnabled) const;
    std::string cmakeToolchain(bool desktopEnabled) const
    {
        return "-DCMAKE_TOOLCHAIN_FILE=" + generateToolchain(desktopEnabled).string();
    }
    std::string runtimePath(const std::vector<fs::path> &prefixes) const;
    fs::path hostQtTool(std::string_view name) const;
    fs::path compileExample(const fs::path &output, const Args &sources,
                            const std::vector<fs::path> &qtRoots, const Args &modules,
                            const Args &options = {}, const Args &libraries = {}) const;
    void buildSmoke() const;
    void testCore() const;
    void testDeclarative(const Args &options) const;
    void testGlx(bool qt) const;
    void testVulkan() const;
};

template <typename Edit>
void rewriteLines(const fs::path &file, Edit edit)
{
    std::ifstream input(file);
    if (!input)
        throw std::runtime_error("Could not read " + file.string());
    const TemporaryDirectory scratch(file.parent_path());
    const fs::path replacement = scratch.path / file.filename();
    std::ofstream output(replacement);
    output.exceptions(std::ios::failbit | std::ios::badbit);
    for (std::string line; std::getline(input, line);)
        output << edit(std::move(line)) << '\n';
    if (!input.eof())
        throw std::runtime_error("Could not finish reading " + file.string());
    output.close();
    fs::permissions(replacement, fs::status(file).permissions());
    fs::rename(replacement, file);
}

std::string replaceText(std::string line, std::string_view from, std::string_view to)
{
    auto position = line.find(from);
    if (position != std::string::npos)
        line.replace(position, from.size(), to);
    return line;
}

static std::string cmakeValue(std::string_view value)
{
    std::string delimiter;
    while (value.find("]" + delimiter + "]") != std::string_view::npos)
        delimiter += '=';
    return "[" + delimiter + "[" + std::string(value) + "]" + delimiter + "]";
}

std::string Build::runtimePath(const std::vector<fs::path> &prefixes) const
{
    std::string result;
    for (const auto &path : prefixes) {
        if (!result.empty())
            result += ':';
        result += (path / "lib").string();
    }
    return result;
}

fs::path Build::generateToolchain(bool desktopEnabled) const
{
    std::vector<fs::path> roots{prefix, prefix / "qt6", deps, fil};
    std::vector<fs::path> libraries{prefix, deps, fil};
    std::string pkgDirs = env("PKG_CONFIG_LIBDIR");
    if (desktopEnabled) {
        roots.insert(roots.begin(), desktop);
        libraries.insert(libraries.begin(), desktop);
        pkgDirs = pkgConfig(desktop) + ":" + pkgDirs;
    }
    std::ostringstream config;
    config << "# Generated by qt-filc for upstream CMake projects.\n"
              "set(CMAKE_SYSTEM_NAME Linux)\n"
              "set(CMAKE_SYSTEM_PROCESSOR x86_64)\n";
    const auto assign = [&](std::string_view key, std::string_view value) {
        config << "set(" << key << ' ' << cmakeValue(value) << ")\n";
    };
    assign("CMAKE_C_COMPILER", tool("filcc"));
    assign("CMAKE_CXX_COMPILER", tool("fil++"));
    assign("CMAKE_AR", tool("ar"));
    assign("CMAKE_RANLIB", tool("ranlib"));
    assign("CMAKE_NM", tool("nm"));
    assign("ENV{PKG_CONFIG_LIBDIR}", pkgDirs);
    assign("ENV{PKG_CONFIG_PATH}", "");
    assign("ENV{PKG_CONFIG_SYSROOT_DIR}", "");
    const std::string link = "-Wl,-rpath,\"" + runtimePath(libraries) + "\" -Wl,--no-keep-memory";
    assign("CMAKE_EXE_LINKER_FLAGS_INIT", link);
    assign("CMAKE_SHARED_LINKER_FLAGS_INIT", link);
    assign("CMAKE_MODULE_LINKER_FLAGS_INIT", link);
    config << "list(APPEND CMAKE_FIND_ROOT_PATH";
    for (const auto &path : roots)
        config << ' ' << cmakeValue(path.string());
    config << ")\n"
              "list(REMOVE_DUPLICATES CMAKE_FIND_ROOT_PATH)\n"
              "set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)\n"
              "set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)\n"
              "set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)\n"
              "set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)\n"
              "set(CMAKE_JOB_POOL_LINK filc_link CACHE STRING \"Fil-C link job pool\")\n"
              "get_property(_filc_pools GLOBAL PROPERTY JOB_POOLS)\n"
              "if(CMAKE_JOB_POOL_LINK STREQUAL \"filc_link\" AND NOT \"filc_link=1\" IN_LIST _filc_pools)\n"
              "    set_property(GLOBAL APPEND PROPERTY JOB_POOLS filc_link=1)\n"
              "endif()\n";

    const std::string settings = config.str();
    const fs::path directory = build / "toolchains" / std::to_string(std::hash<std::string>{}(settings));
    const fs::path launcher = directory / "link-qt-filc";
    const fs::path source = root / "scripts/link-qt-filc.c";
    const fs::path toolchainFile = directory / "filc.cmake";
    if (!fs::is_regular_file(launcher) || fs::last_write_time(source) > fs::last_write_time(launcher)) {
        const TemporaryDirectory scratch(directory);
        const fs::path executable = scratch.path / "link-qt-filc";
        execute({tool("filcc"), "-std=c11", "-O2", source, "-o", executable});
        fs::rename(executable, launcher);
    }
    if (!fs::is_regular_file(toolchainFile)) {
        const TemporaryDirectory scratch(directory);
        const fs::path generated = scratch.path / "filc.cmake";
        std::ofstream file(generated);
        file.exceptions(std::ios::failbit | std::ios::badbit);
        file << settings
             << "get_property(_filc_probe GLOBAL PROPERTY IN_TRY_COMPILE)\n"
                "if(NOT _filc_probe AND NOT " << cmakeValue(launcher.string()) << " IN_LIST CMAKE_CXX_LINKER_LAUNCHER)\n"
                "    list(PREPEND CMAKE_CXX_LINKER_LAUNCHER " << cmakeValue(launcher.string())
             << ' ' << cmakeValue(tool("objcopy")) << ")\nendif()\n";
        file.close();
        fs::rename(generated, toolchainFile);
    }
    return toolchainFile;
}

fs::path Build::hostQtTool(std::string_view name) const
{
    for (const auto &directory : {host / "libexec", host / "lib/qt6", host / "lib/qt6/libexec", host / "bin"}) {
        if (fs::is_regular_file(directory / name))
            return directory / name;
    }
    throw std::runtime_error("Set QT_HOST_PATH to the Qt " + qtVersion + " installation containing " +
                             std::string(name));
}

fs::path Build::compileExample(const fs::path &output, const Args &sources,
                               const std::vector<fs::path> &qtRoots, const Args &modules,
                               const Args &options, const Args &libraries) const
{
    const fs::path directory = output.parent_path();
    fs::create_directories(directory);
    std::vector<fs::path> roots = qtRoots;
    roots.insert(roots.end(), {desktop, prefix, deps, fil});
    const std::string linkPath = runtimePath(roots);
    const bool cpp = fs::path(sources.front()).extension() == ".cpp";
    Args compileArgs = {"-O2", cpp ? "-std=c++20" : "-std=gnu11", "-I" + directory.string()};
    for (const auto &qt : qtRoots) {
        compileArgs.push_back("-I" + (qt / "include").string());
        for (const auto &module : modules) {
            if (!module.starts_with("Qt"))
                continue;
            const fs::path include = qt / "include" / module;
            compileArgs.push_back("-I" + include.string());
            compileArgs.push_back("-I" + (include / qtVersion).string());
            compileArgs.push_back("-I" + (include / qtVersion / module).string());
        }
    }
    for (const auto &dependency : {desktop, prefix, deps})
        compileArgs.push_back("-I" + (dependency / "include").string());
    compileArgs.insert(compileArgs.end(), options.begin(), options.end());
    Args args{tool(cpp ? "fil++" : "filcc")};
    args.insert(args.end(), compileArgs.begin(), compileArgs.end());
    args.insert(args.end(), sources.begin(), sources.end());
    args.insert(args.end(), {"-pthread", "-Wl,--no-keep-memory", "-Wl,--gc-sections", "-Wl,-rpath," + linkPath,
                             "-Wl,-rpath-link," + linkPath});
    for (const auto &path : roots)
        args.push_back("-L" + (path / "lib").string());
    args.push_back("-Wl,--start-group");
    Args staticDeps;
    const auto appendQtLibrary = [&](fs::path library, const fs::path &qt) {
        args.push_back(library);
        if (library.extension() != ".a")
            return;
        std::ifstream metadata(library.replace_extension(".prl"));
        const std::string key = "QMAKE_PRL_LIBS_FOR_CMAKE = ";
        std::string line;
        while (std::getline(metadata, line)) {
            if (!line.starts_with(key))
                continue;
            std::istringstream fields(line.substr(key.size()));
            std::string field;
            while (std::getline(fields, field, ';')) {
                field = replaceText(field, "$$[QT_INSTALL_PREFIX]", qt.string());
                field = replaceText(field, "$$[QT_INSTALL_LIBS]", (qt / "lib").string());
                field = replaceText(field, "$$[QT_INSTALL_PLUGINS]", (qt / "plugins").string());
                if (!field.empty() && std::find(staticDeps.begin(), staticDeps.end(), field) == staticDeps.end())
                    staticDeps.push_back(field);
            }
            break;
        }
        if (!metadata)
            throw std::runtime_error("Missing static Qt link metadata for " + library.string());
    };
    for (const auto &module : modules) {
        const auto filename = "lib" + replaceText(module, "Qt", "Qt6");
        bool found = false;
        for (const auto &qt : qtRoots) {
            const auto library = qt / "lib" / filename;
            for (const auto *suffix : {".so", ".a"}) {
                if (!fs::is_regular_file(library.string() + suffix))
                    continue;
                appendQtLibrary(library.string() + suffix, qt);
                found = true;
                break;
            }
            if (found)
                break;
        }
        if (!found)
            throw std::runtime_error("Cannot find " + filename + " in the selected Qt builds");
    }
    for (const auto &library : libraries) {
        if (fs::path(library).extension() == ".a" && !qtRoots.empty())
            appendQtLibrary(library, qtRoots.front());
        else
            args.push_back(library);
    }
    for (const auto &dependency : staticDeps) {
        if (std::find(args.begin(), args.end(), dependency) == args.end())
            args.push_back(dependency);
    }
    const TemporaryDirectory scratch(directory);
    const fs::path executable = scratch.path / output.filename();
    args.insert(args.end(), {"-Wl,--end-group", "-o", executable});
    execute(args);
    fs::rename(executable, output);
    return output;
}

void Build::buildSmoke() const
{
    const fs::path qt = env("QTBASE_BUILD_DIR", stage.string());
    Args plugins;
    if (fs::is_regular_file(qt / "lib/libQt6Core.a")) {
        plugins = {qt / "plugins/platforms/libqxcb.a", qt / "plugins/platforms/libqminimal.a",
                   qt / "plugins/platforms/libqoffscreen.a", qt / "plugins/sqldrivers/libqsqlite.a",
                   qt / "plugins/tls/libqopensslbackend.a"};
    }
    std::cout << compileExample(build / "desktop-smoke/qt-filc-smoke", {root / "smoke/main.cpp"}, {qt},
                                {"QtWidgets", "QtGui", "QtSql", "QtDBus", "QtNetwork", "QtCore"},
                                {}, plugins).string() << '\n';
}

void Build::testCore() const
{
    const fs::path qt = env("QTBASE_BUILD_DIR", (build / "qt-build").string());
    const fs::path qtSource = env("QTBASE_SOURCE_DIR", (build / ("qtbase-everywhere-src-" + qtVersion)).string());
    const fs::path property = qtSource / "tests/auto/corelib/kernel/qproperty/tst_qproperty.cpp";
    const fs::path output = build / "port-tests/property-cpp";
    fs::create_directories(output);
    execute({hostQtTool("moc"), "-I" + (qt / "include").string(), "-I" + (qt / "include/QtCore").string(),
             "-I" + (qt / "include/QtTest").string(), property, "-o", output / "tst_qproperty.moc"});
    execute({compileExample(output / "tst_qproperty", {property}, {qt}, {"QtTest", "QtCore"})});
    execute({compileExample(output / "tst_qversionnumber_storage", {root / "tests/versionnumber.cpp"},
                            {qt}, {"QtCore"})});
}

void Build::testDeclarative(const Args &options) const
{
    const bool quick = std::find(options.begin(), options.end(), "--quick") != options.end();
    const bool aot = std::find(options.begin(), options.end(), "--aot") != options.end();
    for (const auto &option : options) {
        if (option != "--quick" && option != "--aot")
            throw std::runtime_error("Unknown test-declarative option: " + option);
    }
    const fs::path qt = env("QTBASE_BUILD_DIR", stage.string());
    const fs::path declarative = env("QTDECLARATIVE_BUILD_DIR", stage.string());
    const std::vector<fs::path> qtRoots{declarative, qt};
    const fs::path sourceRoot = root / "tests/declarative";
    const fs::path output = build / "port-tests/declarative-cpp";
    fs::create_directories(output);
    setEnv("QML_IMPORT_PATH", (declarative / "qml").string());
    setEnv("QT_PLUGIN_PATH", (qt / "plugins").string());
    const Args modules{"QtQml", "QtNetwork", "QtCore"};
    execute({compileExample(output / "tst_jsvalues", {sourceRoot / "jsvalues.cpp"}, qtRoots, modules)});
    const fs::path binding = sourceRoot / "qmlbinding.cpp";
    execute({hostQtTool("moc"), binding, "-o", output / "qmlbinding.moc"});
    execute({compileExample(output / "tst_qmlbinding", {binding}, qtRoots, modules)});
    if (aot) {
        const fs::path qtSource = env("QTDECLARATIVE_SOURCE_DIR",
                                       (build / ("qtdeclarative-everywhere-src-" + qtVersion)).string());
        const fs::path fixture = qtSource / "tests/auto/qml/qmlcppcodegen/data/funcWithParams.qml";
        fs::copy_file(fixture, output / "funcWithParams.qml", fs::copy_options::overwrite_existing);
        const fs::path resource = output / "aot.qrc";
        {
            std::ofstream file(resource);
            file.exceptions(std::ios::failbit | std::ios::badbit);
            file << "<RCC><qresource prefix=\"/qt/qml/FilcAot\">"
                    "<file empty=\"true\">funcWithParams.qml</file></qresource></RCC>\n";
            file.close();
        }
        const fs::path compiled = output / "aot-unit.cpp";
        const fs::path loader = output / "aot_qmlcache_loader.cpp";
        const fs::path rcc = output / "aot-resource.cpp";
        const std::string resourcePath = "/qt/qml/FilcAot/funcWithParams.qml";
        const fs::path cachegen = hostQtTool("qmlcachegen");
        execute({cachegen, "--bare", "-I", declarative / "qml", "--resource-path", resourcePath,
                 "--resource", resource, "--dump-aot-stats", "--module-id", "FilcAot",
                 "-o", compiled, output / "funcWithParams.qml"});
        execute({cachegen, "--resource-name", "filc_aot", "-o", loader, resourcePath});
        execute({hostQtTool("rcc"), "--name", "filc_aot_resource", "-o", rcc, resource});
        execute({compileExample(output / "tst_aotbinding", {sourceRoot / "aotbinding.cpp", compiled, loader, rcc},
                                qtRoots, modules)});
        execute({compileExample(output / "tst_aotcodegen", {sourceRoot / "aotcodegen.cpp"}, qtRoots, {"QtCore"}),
                 compiled.string() + ".aotstats"});
    }
    if (quick) {
        const auto executable = compileExample(output / "tst_quickbehavior", {sourceRoot / "quickbehavior.cpp"},
                                               qtRoots, {"QtQuick", "QtGui", "QtQml", "QtNetwork", "QtCore"});
        execute({"env", "QT_QPA_PLATFORM=offscreen", "QT_QUICK_BACKEND=software", executable});
    }
}

void Build::testGlx(bool qt) const
{
    const fs::path sourceRoot = root / "tests/glx";
    const fs::path output = build / "port-tests/glx-cpp";
    const auto glx = compileExample(output / "glx-smoke", {sourceRoot / "main.c"},
                                    {}, {}, {}, {"-lGL", "-lX11"});
    execute({"xvfb-run", "-a", glx});
    if (qt) {
        const fs::path base = env("QTBASE_BUILD_DIR", (build / "qt-glx-build").string());
        const auto executable = compileExample(output / "qt-glx-smoke", {sourceRoot / "qtglx.cpp"},
                                              {base}, {"QtGui", "QtCore"});
        execute({"xvfb-run", "-a", "env", "QT_QPA_PLATFORM=xcb", "QT_XCB_GL_INTEGRATION=xcb_glx",
                 "QT_PLUGIN_PATH=" + (base / "plugins").string(), executable});
    }
}

void Build::testVulkan() const
{
    const fs::path vulkan = env("QT_FILC_VULKAN_PREFIX", (build / "vulkan-deps").string());
    const fs::path output = build / "port-tests/vulkan-c";
    const fs::path drivers = output / "empty-drivers";
    fs::create_directories(drivers);
    const auto executable = compileExample(output / "vulkan-loader-smoke", {root / "tests/vulkan-loader/main.c"},
                                            {}, {}, {"-I" + (vulkan / "include").string()},
                                            {vulkan / "lib/libvulkan.so", "-Wl,-rpath," + (vulkan / "lib").string()});
    execute({"env", "VK_DRIVER_FILES=" + drivers.string(), "VK_LOADER_LAYERS_DISABLE=~all~", executable});
}

void markInstalled(const fs::path &path)
{
    std::ofstream marker(path);
    marker.exceptions(std::ios::failbit | std::ios::badbit);
    marker.close();
}

void setupMeson(const fs::path &tree, const fs::path &build, const fs::path &prefix, const Args &options)
{
    Args args{"meson", "setup"};
    if (fs::is_regular_file(build / "meson-private/coredata.dat"))
        args.push_back("--reconfigure");
    args.insert(args.end(), {build, tree, "--prefix=" + prefix.string(), "--libdir=lib"});
    args.insert(args.end(), options.begin(), options.end());
    execute(args);
}

void Build::buildDependencies() const
{
    const fs::path work = build / "dependencies";
    fs::create_directories(prefix);
    for (auto package : xcbPackages) {
        const fs::path marker = prefix / (".done-" + std::string(package));
        if (fs::exists(marker))
            continue;
        const auto name = std::string(package);
        const fs::path tree = work / name;
        extract(source / (name + ".tar.xz"), work);
        const fs::path makefile = tree / "cursor/Makefile.in";
        if (fs::is_regular_file(makefile)) {
            rewriteLines(makefile, [](std::string line) {
                return replaceText(std::move(line), " -export-symbols-regex '^xcb_cursor_'", "");
            });
        }
        execute({tool("bash"), "./configure", "--prefix=" + prefix.string(), "--disable-static"}, tree);
        execute({tool("make"), "-j" + jobs, "SHELL=" + tool("bash")}, tree);
        execute({tool("make"), "install", "SHELL=" + tool("bash")}, tree);
        markInstalled(marker);
    }

    const std::string xkb = "libxkbcommon-xkbcommon-1.13.2";
    const fs::path xkbMarker = prefix / (".done-" + xkb);
    if (!fs::exists(xkbMarker)) {
        const fs::path tree = work / xkb;
        const fs::path objects = tree / "_b";
        extract(source / (xkb + ".tar.gz"), work);
        // Keep exported C symbols under their Fil-C names.
        for (const auto &file : fs::directory_iterator(tree)) {
            if (file.path().extension() == ".map") {
                rewriteLines(file.path(), [](std::string line) {
                    auto first = line.find_first_not_of(" \t");
                    if (first != std::string::npos && line.compare(first, 4, "xkb_") == 0)
                        line.insert(first, "pizlonated_");
                    return line;
                });
            }
        }
        setupMeson(tree, objects, prefix, {
            "-Denable-wayland=false", "-Denable-docs=false", "-Denable-tools=false",
            "-Denable-xkbregistry=false", "-Denable-bash-completion=false",
            "-Dxkb-config-root=/usr/share/X11/xkb", "-Dx-locale-root=/usr/share/X11/locale"
        });
        execute({"ninja", "-C", objects, "-j" + jobs, "libxkbcommon.so.0.13.2",
                 "libxkbcommon-x11.so.0.13.2"});
        execute({"meson", "install", "-C", objects, "--no-rebuild"});
        markInstalled(xkbMarker);
    }

    const std::string dbus = "dbus-1.16.4";
    const fs::path dbusMarker = prefix / (".done-" + dbus);
    if (!fs::exists(dbusMarker)) {
        const fs::path tree = work / dbus;
        const fs::path objects = tree / "_b";
        extract(source / (dbus + ".tar.xz"), work);
        rewriteLines(tree / "dbus/Version.in", [](std::string line) {
            line = replaceText(std::move(line), "_dbus_*;", "_dbus_*; pizlonated__dbus_*;");
            if (line.find("_dbus_*;") == std::string::npos)
                line = replaceText(std::move(line), "dbus_*;", "dbus_*; pizlonated_dbus_*;");
            return line;
        });
        rewriteLines(tree / "meson.build", [](std::string line) {
            return replaceText(std::move(line),
                               "if cc.has_argument('-fvisibility=hidden') and not platform_windows", "if false");
        });
        setupMeson(tree, objects, prefix, {
            "-Dsystemd=disabled", "-Dselinux=disabled", "-Dapparmor=disabled", "-Dlibaudit=disabled",
            "-Dx11_autolaunch=disabled", "-Dmodular_tests=disabled", "-Ddoxygen_docs=disabled",
            "-Dxml_docs=disabled", "-Dducktype_docs=disabled", "-Dqt_help=disabled", "-Dmessage_bus=false",
            "-Dtools=false", "-Dinotify=disabled", "-Dkqueue=disabled", "-Dlaunchd=disabled",
            "-Dinstalled_tests=false", "-Dsystem_socket=/run/dbus/system_bus_socket"
        });
        execute({"ninja", "-C", objects, "-j" + jobs});
        execute({"ninja", "-C", objects, "install"});
        markInstalled(dbusMarker);
    }
}

void Build::buildDesktop() const
{
    setEnv("PKG_CONFIG_LIBDIR", pkgConfig(desktop) + ":" + env("PKG_CONFIG_LIBDIR"));
    setEnv("LDFLAGS", "-Wl,-rpath," + (desktop / "lib").string() + " " + env("LDFLAGS"));
    const auto meson = [&](const fs::path &tree, const fs::path &objects, const fs::path &install, Args options) {
        std::string flags = env("LDFLAGS");
        if (install != desktop)
            flags = "-Wl,-rpath," + (install / "lib").string() + " " + flags;
        options.insert(options.end(), {"--buildtype=release", "-Dc_link_args=" + flags, "-Dcpp_link_args=" + flags});
        setupMeson(tree, objects, install, options);
        execute({"meson", "compile", "-C", objects, "-j", jobs});
        execute({"meson", "install", "-C", objects, "--no-rebuild"});
    };

    meson(filSource / "projects/wayland-1.24.0", build / "wayland-build", desktop, {
        "-Ddocumentation=false", "-Ddtd_validation=false", "-Dtests=false",
        "-Dicon_directory=/usr/share/icons"
    });
    const fs::path protocols = build / "wayland-protocols-source/wayland-protocols-1.45";
    if (!fs::is_directory(protocols))
        extract(filSource / "pizlix/wayland-protocols-1.45.tar.xz", protocols.parent_path());
    meson(protocols, build / "wayland-protocols-build", desktop, {"-Dtests=false"});

    const std::string cups = "cups-2.4.20-source.tar.gz";
    fetch(cups, "https://github.com/OpenPrinting/cups/releases/download/v2.4.20/" + cups,
          "ab4d9cd7f3e58060091d2b24972223d6401675f11c49b65abf4f6ef31dea22ff");
    const fs::path cupsTree = build / "cups-2.4.20";
    if (!fs::is_directory(cupsTree))
        extract(source / cups, build);
    patch(cupsTree, root / "patches/cups/0001-no-dnssd-local-queues.patch", true);
    execute({tool("bash"), "./configure", "--prefix=" + desktop.string(),
             "--libdir=" + (desktop / "lib").string(), "--with-tls=openssl",
             "--without-dnssd", "--disable-libusb", "--disable-pam", "--disable-gssapi"}, cupsTree);
    execute({tool("make"), "-C", "cups", "-j", jobs, "SHELL=" + tool("bash")}, cupsTree);
    execute({tool("make"), "-C", "cups", "install-headers", "install-libs", "SHELL=" + tool("bash")}, cupsTree);

    const std::string xshmfence = "libxshmfence-1.3.3.tar.xz";
    fetch(xshmfence, "https://xorg.freedesktop.org/archive/individual/lib/" + xshmfence,
          "d4a4df096aba96fea02c029ee3a44e11a47eb7f7213c1a729be83e85ec3fde10");
    const fs::path fenceTree = build / "libxshmfence-1.3.3";
    if (!fs::is_directory(fenceTree))
        extract(source / xshmfence, build);
    execute({tool("bash"), "./configure", "--prefix=" + desktop.string(),
             "--libdir=" + (desktop / "lib").string()}, fenceTree);
    execute({tool("make"), "-j", jobs, "SHELL=" + tool("bash")}, fenceTree);
    execute({tool("make"), "install", "SHELL=" + tool("bash")}, fenceTree);

    const fs::path mesa = build / "mesa-port/mesa";
    if (!fs::is_regular_file(mesa / "meson.build")) {
        fs::create_directories(mesa.parent_path());
        const fs::path project = mesa.parent_path() / "mesa.projeny";
        fs::copy_file(filSource / "projects/mesa.projeny", project, fs::copy_options::overwrite_existing);
        execute({filSource / "filc/projeny", "setup", project});
    }
    patch(mesa, root / "patches/mesa/0001-align-freelist-pointers.patch", true);
    const Args mesaOptions = {"-Dgallium-drivers=swrast", "-Dvulkan-drivers=", "-Dllvm=disabled",
        "-Dlmsensors=disabled", "-Dvalgrind=disabled", "-Dlibunwind=disabled",
        "-Dglvnd=false", "-Dcpp_rtti=false", "-Dbuild-tests=false"};
    Args egl = mesaOptions;
    egl.insert(egl.end(), {"-Dplatforms=x11,wayland", "-Dglx=disabled"});
    meson(mesa, build / "mesa-build", desktop, egl);

    if (env("QT_FILC_BUILD_GLX") == "1") {
        patch(mesa, root / "patches/mesa/0002-export-xlib-glx-filc-symbols.patch", true);
        const fs::path glxPrefix = env("QT_FILC_GLX_PREFIX", build / "glx-deps");
        Args glx = mesaOptions;
        glx.insert(glx.end(), {"-Dplatforms=x11", "-Dglx=xlib", "-Degl=disabled"});
        meson(mesa, build / "mesa-glx-build", glxPrefix, glx);
    }
}

void Build::buildIntelMesa() const
{
    const std::string mesa = "mesa-24.3.4";
    const std::string xxf86vm = "libXxf86vm-1.1.7";
    const fs::path work = build / "mesa-intel-24.3.4" / "iris-support";
    const fs::path install = work / "stage";
    const fs::path patches = root / "patches/mesa";
    const auto xxf86vmArchive = xxf86vm + ".tar.xz";
    const auto mesaArchive = mesa + ".tar.xz";

    fetch(xxf86vmArchive, "https://xorg.freedesktop.org/archive/individual/lib/" + xxf86vmArchive,
          checksum(xxf86vmArchive));
    fetch(mesaArchive, "https://archive.mesa3d.org/" + mesaArchive, checksum(mesaArchive));

    const fs::path xxf86vmTree = work / xxf86vm;
    if (!fs::is_regular_file(xxf86vmTree / "configure"))
        extract(source / xxf86vmArchive, work);
    setEnv("PKG_CONFIG_LIBDIR", pkgConfig(install) + ":" + pkgConfig(desktop) + ":" + env("PKG_CONFIG_LIBDIR"));
    setEnv("LDFLAGS", "-Wl,-rpath," + (install / "lib").string() + ":" +
           (desktop / "lib").string() + " " + env("LDFLAGS"));
    execute({tool("bash"), "./configure", "--prefix=" + install.string(),
             "--libdir=" + (install / "lib").string()}, xxf86vmTree);
    execute({tool("make"), "-j", jobs, "SHELL=" + tool("bash")}, xxf86vmTree);
    execute({tool("make"), "install", "SHELL=" + tool("bash")}, xxf86vmTree);

    const fs::path mesaTree = work / mesa;
    if (!fs::is_directory(mesaTree)) {
        const TemporaryDirectory scratch(work);
        extract(source / mesaArchive, scratch.path);
        const fs::path tree = scratch.path / mesa;
        for (const auto *filename : {"mesa-24.3.4-filc-base.patch", "0001-align-freelist-pointers.patch",
                                    "0003-read-intel-elf-build-id.patch", "0004-preserve-rb-tree-parent-pointer.patch",
                                    "0005-export-gallium-dri-filc-symbols.patch",
                                    "0006-use-o0-for-intel-perf-with-filc.patch"})
            patch(tree, patches / filename);
        fs::rename(tree, mesaTree);
    }

    const fs::path objects = work / "build";
    setupMeson(mesaTree, objects, install, {
        "--buildtype=release", "-Doptimization=1", "-Dgallium-drivers=iris,softpipe", "-Dvulkan-drivers=",
        "-Dintel-clc=system", "-Dintel-rt=disabled", "-Dllvm=disabled", "-Dglx=dri", "-Degl=enabled",
        "-Dplatforms=x11,wayland", "-Dglvnd=false", "-Dlmsensors=disabled", "-Dvalgrind=disabled",
        "-Dlibunwind=disabled", "-Dcpp_rtti=false", "-Dbuild-tests=false",
        "-Dc_args=-O1", "-Dcpp_args=-O1", "-Dc_link_args=" + env("LDFLAGS"),
        "-Dcpp_link_args=" + env("LDFLAGS")
    });
    execute({"meson", "compile", "-C", objects, "-j", jobs});
    execute({"meson", "install", "-C", objects, "--no-rebuild"});
}

void Build::buildVulkan() const
{
    const fs::path work = build / "vulkan-loader";
    const fs::path install = env("QT_FILC_VULKAN_PREFIX", build / "vulkan-deps");
    setEnv("QT_FILC_DESKTOP_DEPS_PREFIX", desktop);
    for (auto project : {"Vulkan-Headers", "Vulkan-Loader"}) {
        const std::string name = project + "-"s + vulkanVersion;
        const std::string archive = name + ".tar.gz";
        const TemporaryDirectory scratch(build);
        const fs::path manifest = scratch.path / "SHA256SUMS";
        std::ofstream(manifest) << checksum(archive) << "  " << archive << '\n';
        execute({tool("sha256sum"), "-c", manifest}, source);
        if (!fs::is_regular_file(work / name / "CMakeLists.txt"))
            extract(source / archive, work);
    }

    const std::string destination = "-DCMAKE_INSTALL_PREFIX=" + install.string();
    const fs::path headers = work / "headers";
    execute({"cmake", "-S", work / ("Vulkan-Headers-" + vulkanVersion), "-B", headers, "-G", "Ninja",
             destination});
    execute({"cmake", "--install", headers});

    const fs::path loader = work / "loader";
    const std::string dependencies = install.string() + ";" + desktop.string();
    execute({"cmake", "-S", work / ("Vulkan-Loader-" + vulkanVersion), "-B", loader, "-G", "Ninja",
             cmakeToolchain(true),
             "-DCMAKE_FIND_ROOT_PATH=" + dependencies, "-DCMAKE_PREFIX_PATH=" + dependencies,
             destination, "-DCMAKE_BUILD_TYPE=Release", "-DUSE_GAS=OFF", "-DBUILD_TESTS=OFF"});
    execute({"cmake", "--build", loader, "--parallel", jobs});
    execute({"cmake", "--install", loader});
}

void Build::makePatch() const
{
    const TemporaryDirectory scratch(build);
    const std::string name = "qtbase-everywhere-src-" + qtVersion;
    extract(source / (name + ".tar.xz"), scratch.path);
    const fs::path pristine = scratch.path / name;
    const fs::path output = scratch.path / "qtbase.patch";
    int result = run({tool("diff"), "-ruN", "-x", "*.orig", pristine, name}, build, output);
    if (result > 1)
        throw std::runtime_error("Could not generate the QtBase patch");

    int changes = 0;
    rewriteLines(output, [&](std::string line) {
        if (line.starts_with("--- " + pristine.string() + "/"))
            line.replace(4, pristine.string().size(), "a");
        if (line.starts_with("+++ " + name + "/")) {
            line.replace(4, name.size(), "b");
            ++changes;
        }
        return line;
    });
    // Keep the aggregate diff separate from the ordered patches applied to a fresh tree.
    fs::rename(output, build / "qtbase.patch");
    std::cout << changes << " changed paths in " << build / "qtbase.patch" << '\n';
}

int main(int argc, char *argv[])
{
    try {
        const std::string_view command = argc > 1 ? argv[1] : "--help";
        if (command == "--help") {
            std::cout << "Usage: qt-filc <command> [arguments]\n"
                         "Commands: fetch-sources, build-deps, prepare-qt [qtbase|qtdeclarative],\n"
                         "          configure-qt, configure-desktop-qt, configure-qtdeclarative,\n"
                         "          build-desktop-deps, build-intel-mesa, build-vulkan-loader, make-patch,\n"
                         "          cmake <configure arguments>, build-smoke, test-core,\n"
                         "          test-declarative [--quick] [--aot], test-glx [--qt], test-vulkan\n";
            return 0;
        }
        const Args arguments(argv + 2, argv + argc);
        const Build project;
        if (command == "configure-qt" || command == "configure-desktop-qt")
            project.configureQt(command == "configure-desktop-qt", arguments);
        else if (command == "configure-qtdeclarative")
            project.configureDeclarative(arguments);
        else if (command == "prepare-qt" && arguments.size() <= 1)
            project.prepareQt(arguments.empty() ? "qtbase" : arguments.front());
        else if (command == "cmake") {
            Args args{"cmake", project.cmakeToolchain(!env("QT_FILC_DESKTOP_DEPS_PREFIX").empty()),
                      "-DQT_HOST_PATH=" + project.host.string()};
            args.insert(args.end(), arguments.begin(), arguments.end());
            execute(args);
        } else if (command == "test-declarative")
            project.testDeclarative(arguments);
        else if (command == "test-glx" && (arguments.empty() || arguments == Args{"--qt"}))
            project.testGlx(!arguments.empty());
        else if (!arguments.empty())
            throw std::runtime_error("Unexpected arguments for " + std::string(command));
        else if (command == "fetch-sources")
            project.fetchSources();
        else if (command == "build-deps")
            project.buildDependencies();
        else if (command == "build-desktop-deps")
            project.buildDesktop();
        else if (command == "build-intel-mesa")
            project.buildIntelMesa();
        else if (command == "build-vulkan-loader")
            project.buildVulkan();
        else if (command == "build-smoke")
            project.buildSmoke();
        else if (command == "test-core")
            project.testCore();
        else if (command == "test-vulkan")
            project.testVulkan();
        else if (command == "make-patch")
            project.makePatch();
        else
            throw std::runtime_error("Unknown command " + std::string(command));
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "qt-filc: " << error.what() << '\n';
        return 1;
    }
}
