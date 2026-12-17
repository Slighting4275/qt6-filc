#include "process.h"

#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include <fcntl.h>
#include <spawn.h>
#include <sys/file.h>
#include <sys/wait.h>
#include <unistd.h>

#ifndef __FILC__
#error Build this program with fil++.
#endif

using namespace std::string_literals;

const std::string qtVersion = "6.12.1";
const std::string vulkanVersion = "1.4.363";

struct Build
{
    const fs::path root = fs::read_symlink("/proc/self/exe").parent_path().parent_path();
    const fs::path source = root / "src";
    const fs::path build = root / "build";
    const fs::path fil = env("FILC_ROOT", "/opt/fil");
    const fs::path prefix = env("QT_FILC_PREFIX", "/opt/qt6-filc");
    const fs::path deps = env("QT_FILC_DEPS_PREFIX", "/opt/synthshorts-filc-gtk4");
    const fs::path desktop = env("QT_FILC_DESKTOP_DEPS_PREFIX", build / "desktop-deps");
    const fs::path iris = build / "mesa-intel-24.3.4/iris-support/stage";
    const fs::path media = env("QT_FILC_MEDIA_DEPS_PREFIX", build / "qt-media-deps/stage");
    const fs::path flite = build / "qt-addons/flite-stage";
    const fs::path speechDispatcher = build / "qt-addons/speech-dispatcher-stage";
    const fs::path qdocClang = env("QT_FILC_QDOC_CLANG_BUILD", build / "qt-addons/qdoc-clang");
    const fs::path grpcDeps = build / "qt-grpc-deps/stage";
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

    static bool qtTagArchive(std::string_view module)
    {
        return module == "qtcoap" || module == "qtmqtt" || module == "qtopcua";
    }

    std::string qtArchive(const std::string &module) const
    {
        if (!module.starts_with("qt") || module.size() <= 2 ||
                module.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789") != std::string::npos)
            throw std::runtime_error("Invalid Qt source module: " + module);
        return qtTagArchive(module) ? module + "-v" + qtVersion + ".tar.gz"
                                    : module + "-everywhere-src-" + qtVersion + ".tar.xz";
    }

    void fetchQt(const std::string &module) const
    {
        const auto archive = qtArchive(module);
        const std::string url = qtTagArchive(module)
                ? "https://codeload.github.com/qt/" + module + "/tar.gz/refs/tags/v" + qtVersion
                : "https://download.qt.io/official_releases/qt/6.12/" + qtVersion + "/submodules/" + archive;
        fetch(archive, url, checksum(archive));
    }

    void fetchSources() const
    {
        for (auto module : {"qtbase", "qtdeclarative"})
            fetchQt(module);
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
            run({tool("patch"), "--force", "--reverse", "--dry-run", "-s", "-p1", "-i", file}, tree) == 0)
            return;
        execute({tool("patch"), "--batch", "--forward", "-p1", "-i", file}, tree);
    }

    void applyPatches(const fs::path &tree, const std::string &module, bool alreadyApplied = false) const
    {
        std::vector<fs::path> patches;
        const fs::path patchDirectory = root / "patches" / module;
        if (fs::is_directory(patchDirectory)) {
            for (const auto &file : fs::directory_iterator(patchDirectory)) {
                if (file.path().extension() == ".patch")
                    patches.push_back(file.path());
            }
        }
        std::sort(patches.begin(), patches.end());
        for (const auto &file : patches)
            patch(tree, file, alreadyApplied);
    }

    void prepareQt(const std::string &module) const
    {
        const auto archive = qtArchive(module);
        const auto hash = checksum(archive);
        const std::string name = module + "-everywhere-src-" + qtVersion;
        const fs::path tree = build / name;
        if (fs::exists(tree))
            throw std::runtime_error(tree.string() + " already exists. Move it aside to prepare a fresh tree");

        const TemporaryDirectory scratch(build);
        const fs::path manifest = scratch.path / "SHA256SUMS";
        {
            std::ofstream file(manifest);
            file.exceptions(std::ios::badbit | std::ios::failbit);
            file << hash << "  " << archive << '\n';
            file.close();
        }
        execute({tool("sha256sum"), "-c", manifest}, source);
        extract(source / archive, scratch.path);
        const fs::path extracted = scratch.path / (qtTagArchive(module) ? module + "-" + qtVersion : name);
        applyPatches(extracted, module);
        fs::rename(extracted, tree);
    }

    void prepareWebEngine(bool checkOnly) const
    {
        struct PreparationLock {
            explicit PreparationLock(const fs::path &path)
            {
                // Keep the lock held by tar or patch if this process is interrupted.
                fd = open(path.c_str(), O_CREAT | O_RDWR, 0666);
                if (fd < 0)
                    check(errno, path.string());
                while (flock(fd, LOCK_EX) == -1) {
                    if (errno == EINTR)
                        continue;
                    const int error = errno;
                    close(fd);
                    check(error, path.string());
                }
            }

            ~PreparationLock() { close(fd); }
            PreparationLock(const PreparationLock &) = delete;
            PreparationLock &operator=(const PreparationLock &) = delete;
            int fd;
        };
        const PreparationLock lock(build / ".qtwebengine-prepare.lock");

        const std::string webEngineRevision = "d4735ce2f841ffbe7cbac9ee7fd954f00514825f";
        const std::string chromiumRevision = "71a2fa55e2e2f5a5d6567aac93bda8775fc7b084";
        const fs::path tree = build / "qtwebengine-source";
        if (!checkOnly && fs::exists(tree))
            throw std::runtime_error(tree.string() + " already exists. Move it aside to prepare a fresh tree");

        const std::string webEngine = "qtwebengine-" + webEngineRevision;
        const std::string chromium = "qtwebengine-chromium-" + chromiumRevision;
        const auto webEngineArchive = webEngine + ".tar.gz";
        const auto chromiumArchive = chromium + ".tar.gz";
        fetch(webEngineArchive, "https://codeload.github.com/qt/qtwebengine/tar.gz/" + webEngineRevision,
              checksum(webEngineArchive));
        fetch(chromiumArchive, "https://codeload.github.com/qt/qtwebengine-chromium/tar.gz/" + chromiumRevision,
              checksum(chromiumArchive));
        const std::string treeSitterRevision = "da6fe9beb4f7f67beb75914ca8e0d48ae48d6406";
        const std::string typescriptRevision = "f975a621f4e7f532fe322e13c4f79495e0a7b2e7";
        const std::string treeSitter = "tree-sitter-" + treeSitterRevision;
        const std::string typescript = "tree-sitter-typescript-" + typescriptRevision;
        const auto treeSitterArchive = treeSitter + ".tar.gz";
        const auto typescriptArchive = typescript + ".tar.gz";
        fetch(treeSitterArchive, "https://codeload.github.com/tree-sitter/tree-sitter/tar.gz/" + treeSitterRevision,
              checksum(treeSitterArchive));
        fetch(typescriptArchive, "https://codeload.github.com/tree-sitter/tree-sitter-typescript/tar.gz/" + typescriptRevision,
              checksum(typescriptArchive));
        const fs::path scratchParent = build / ".qtwebengine-prepare";
        fs::remove_all(scratchParent);
        const TemporaryDirectory scratch(scratchParent);
        extract(source / webEngineArchive, scratch.path);
        extract(source / chromiumArchive, scratch.path);
        extract(source / treeSitterArchive, scratch.path);
        extract(source / typescriptArchive, scratch.path);
        const auto extracted = scratch.path / webEngine;
        fs::rename(scratch.path / chromium, extracted / "src/3rdparty");
        const auto parser = extracted / "src/3rdparty/chromium/third_party/qt_filc_tree_sitter";
        fs::create_directories(parser);
        fs::rename(scratch.path / treeSitter, parser / "runtime");
        fs::rename(scratch.path / typescript, parser / "grammar");
        applyPatches(extracted, "qtwebengine");
        if (checkOnly)
            fs::remove_all(scratch.path);
        else
            fs::rename(extracted, tree);
    }

    void buildAddon(const std::string &module, const Args &overrides) const
    {
        if (module == "qtbase" || module == "qtdeclarative")
            throw std::runtime_error("Use the dedicated configure command for " + module);
        fetchQt(module);
        const fs::path tree = build / (module + "-everywhere-src-" + qtVersion);
        if (!fs::is_directory(tree))
            prepareQt(module);
        else if (module == "qtwayland" || module == "qttools")
            applyPatches(tree, module, true);
        if (!fs::is_regular_file(stage / "lib/cmake/Qt6/Qt6Config.cmake"))
            throw std::runtime_error("Install shared QtBase in " + stage.string() + " first");
        const bool buildTools = std::find(overrides.begin(), overrides.end(), "--tools") != overrides.end();
        const fs::path objects = build / "qt-addons" / (buildTools ? module + "-tools" : module);
        std::string packages = stage.string();
        Args features;
        if (module == "qtquick3d")
            packages += ";" + deps.string();
        if (module == "qttools" && buildTools &&
            fs::is_regular_file(qdocClang / "lib/libclang.so") &&
            fs::is_regular_file(qdocClang / "lib/libclangTooling.a")) {
            packages += ";" + qdocClang.string();
            features = {"-DFEATURE_clang=ON", "-DFEATURE_qdoc=ON",
                        "-DQT_FILC_QDOC_CLANG=ON",
                        "-DLLVM_INSTALL_DIR=" + qdocClang.string(),
                        "-DCMAKE_INSTALL_RPATH=" + (qdocClang / "lib").string()};
            const auto clangOverlay = qdocClang / "clang-source-overlay.json";
            if (fs::is_regular_file(clangOverlay)) {
                std::ostringstream flags;
                flags << "-DCMAKE_CXX_FLAGS=-g1 -ivfsoverlay " << std::quoted(clangOverlay.string());
                features.push_back(flags.str());
            }
        }
        if (module == "qtgrpc" && fs::is_regular_file(grpcDeps / "bin/protoc")) {
            packages += ";" + grpcDeps.string();
            features = {"-D__WrapProtoc_protoc_imported_location=" + (grpcDeps / "bin/protoc").string(),
                        "-DCMAKE_INSTALL_RPATH=" + (grpcDeps / "lib").string()};
        }
        if (module == "qtmultimedia" && fs::is_regular_file(media / "lib/pkgconfig/libavformat.pc") &&
                fs::is_regular_file(media / "lib/pkgconfig/libpulse.pc")) {
            packages += ";" + media.string();
            setEnv("PKG_CONFIG_LIBDIR", pkgConfig(media) + ":" + env("PKG_CONFIG_LIBDIR"));
            features = {"-DFFMPEG_DIR=" + media.string(), "-DFEATURE_ffmpeg=ON", "-DFEATURE_pulseaudio=ON",
                        "-DCMAKE_INSTALL_RPATH=" + (media / "lib").string()};
        }
        if (module == "qtspeech") {
            std::string rpath;
            if (fs::is_regular_file(flite / "lib/libflite.so")) {
                packages += ";" + flite.string() + ";" + media.string();
                features.push_back("-DFEATURE_flite=ON");
                rpath = (flite / "lib").string() + ";" + (media / "lib").string();
            }
            if (fs::is_regular_file(speechDispatcher / "lib/pkgconfig/speech-dispatcher.pc")) {
                packages += ";" + speechDispatcher.string();
                features.push_back("-DFEATURE_speechd=ON");
                if (!rpath.empty())
                    rpath += ";";
                rpath += (speechDispatcher / "lib").string();
                setEnv("PKG_CONFIG_LIBDIR", pkgConfig(speechDispatcher) + ":" + env("PKG_CONFIG_LIBDIR"));
            }
            if (!rpath.empty())
                features.push_back("-DCMAKE_INSTALL_RPATH=" + rpath);
        }
        Args args{"cmake", "-S", tree, "-B", objects, "-G", "Ninja", cmakeToolchain(true, buildTools),
                  "-DQT_HOST_PATH=" + host.string(), "-DCMAKE_INSTALL_PREFIX=" + stage.string(),
                  "-DCMAKE_FIND_ROOT_PATH=" + packages, "-DCMAKE_PREFIX_PATH=" + packages,
                  "-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_C_FLAGS=-g1", "-DCMAKE_CXX_FLAGS=-g1",
                  "-DBUILD_SHARED_LIBS=ON", "-DQT_BUILD_TESTS=OFF", "-DQT_BUILD_EXAMPLES=OFF",
                  "-DQT_BUILD_BENCHMARKS=OFF", "-DQT_GENERATE_SBOM=OFF"};
        args.insert(args.end(), features.begin(), features.end());
        if (buildTools)
            args.push_back("-DQT_FORCE_BUILD_TOOLS=ON");
        for (const auto &option : overrides) {
            if (option != "--tools")
                args.push_back(option);
        }
        execute(args, root);
        execute({"cmake", "--build", objects, "--parallel", jobs}, root);
        execute({"cmake", "--install", objects}, root);
        std::ifstream installed(objects / "install_manifest.txt");
        std::string entry;
        if (!std::getline(installed, entry) || entry.empty())
            throw std::runtime_error(module + " installed no files. Check the configure output for skipped targets");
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
                     "-DCMAKE_FIND_ROOT_PATH=" + qtbase + ";" + stage.string(),
                     "-DCMAKE_PREFIX_PATH=" + qtbase + ";" + stage.string(),
                     "-DQT_ADDITIONAL_PACKAGES_PREFIX_PATH=" + stage.string(),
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
    void buildMediaDependencies() const;
    void buildFlite() const;
    void buildSpeechDispatcher() const;
    void buildQDocClang() const;
    void buildGrpcDependencies() const;
    void buildNspr() const;
    void buildNss() const;
    void testNss() const;
    void buildIntelMesa() const;
    void buildVulkan() const;
    void makePatch() const;
    fs::path generateToolchain(bool desktopEnabled, bool sameArchitectureTools) const;
    std::string cmakeToolchain(bool desktopEnabled, bool sameArchitectureTools = false) const
    {
        return "-DCMAKE_TOOLCHAIN_FILE=" + generateToolchain(desktopEnabled, sameArchitectureTools).string();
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
    void testQDoc() const;
    void testWaylandGl(const Args &options) const;
    void testAddon(const std::string &module, const Args &options) const;
    void test3DRender(bool quick, const Args &options) const;
    void testVirtualKeyboardPanel() const;
    void testVirtualKeyboardHandwriting() const;
    void testGrpcCodegen() const;
    void testOpcUaLoopback() const;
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

fs::path Build::generateToolchain(bool desktopEnabled, bool sameArchitectureTools) const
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
    config << "# Generated by qt-filc for upstream CMake projects.\n";
    if (!sameArchitectureTools)
        config << "set(CMAKE_SYSTEM_NAME Linux)\nset(CMAKE_SYSTEM_PROCESSOR x86_64)\n";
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
    execute({compileExample(output / "tst_qthread_priority", {root / "tests/thread-priority.cpp"},
                            {qt}, {"QtCore"})});
}

void Build::testDeclarative(const Args &options) const
{
    const bool quick = std::find(options.begin(), options.end(), "--quick") != options.end();
    const bool aot = std::find(options.begin(), options.end(), "--aot") != options.end();
    const bool testModules = std::find(options.begin(), options.end(), "--modules") != options.end();
    for (const auto &option : options) {
        if (option != "--quick" && option != "--aot" && option != "--modules")
            throw std::runtime_error("Unknown test-declarative option: " + option);
    }
    const fs::path qt = env("QTBASE_BUILD_DIR", stage.string());
    const fs::path declarative = env("QTDECLARATIVE_BUILD_DIR", stage.string());
    const std::vector<fs::path> qtRoots{declarative, qt};
    const fs::path sourceRoot = root / "tests/declarative";
    const fs::path qtSource = env("QTDECLARATIVE_SOURCE_DIR",
                                   (build / ("qtdeclarative-everywhere-src-" + qtVersion)).string());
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
    if (testModules) {
        const auto executable = compileExample(output / "tst_modules", {sourceRoot / "modules.cpp"}, qtRoots,
                                               {"QtQuickWidgets", "QtWidgets", "QtQuick", "QtGui", "QtQml",
                                                "QtNetwork", "QtCore"});
        execute({"timeout", "25s", "env", "QT_QPA_PLATFORM=offscreen", "QT_QUICK_BACKEND=software",
                 executable, qtSource});
        const auto quickTest = compileExample(output / "tst_quicktest", {sourceRoot / "quicktest.cpp"},
                                              qtRoots, {"QtQuickTest", "QtTest", "QtCore"});
        execute({"timeout", "25s", "env", "QT_QPA_PLATFORM=offscreen", "QT_QUICK_BACKEND=software",
                 quickTest, "-input", qtSource / "tests/auto/qmltest/selftests/tst_compare.qml"});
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

void Build::testWaylandGl(const Args &options) const
{
    const bool hardware = options == Args{"--iris"};
    if (!options.empty() && !hardware)
        throw std::runtime_error("The Wayland GL test accepts only --iris");
    if (hardware && !fs::is_regular_file(iris / "lib/dri/iris_dri.so"))
        throw std::runtime_error("Run build-intel-mesa before testing with --iris");

    const auto executable = compileExample(build / "port-tests/wayland-egl/wayland-gl",
                                           {root / "tests/addons/wayland-gl.cpp"}, {stage},
                                           {"QtWaylandCompositor", "QtOpenGL", "QtQuick", "QtQml",
                                            "QtNetwork", "QtGui", "QtCore"});
    std::vector<fs::path> runtimeRoots{stage, desktop, prefix, deps, fil};
    Args command{"timeout", "25s"};
    if (hardware)
        runtimeRoots.insert(runtimeRoots.begin(), iris);
    else
        command.insert(command.end(), {"xvfb-run", "-a"});
    command.insert(command.end(), {"env", "-u", "QT_QUICK_BACKEND", "-u", "LIBGL_ALWAYS_SOFTWARE",
                   "-u", "GALLIUM_DRIVER", "-u", "MESA_LOADER_DRIVER_OVERRIDE", "-u", "INTEL_DEBUG",
                   "QT_QPA_PLATFORM=xcb", "QT_XCB_GL_INTEGRATION=xcb_egl", "QSG_RENDER_LOOP=basic",
                   "QT_PLUGIN_PATH=" + (stage / "plugins").string(),
                   "LD_LIBRARY_PATH=" + runtimePath(runtimeRoots)});
    if (!hardware) {
        command.insert(command.end(), {"LIBGL_ALWAYS_SOFTWARE=1", "GALLIUM_DRIVER=softpipe",
                                       "QT_WAYLAND_HARDWARE_INTEGRATION=wayland-egl", executable});
        execute(command);
        return;
    }
    for (const std::string integration : {"wayland-egl", "linux-dmabuf-v1"}) {
        const auto plugin = stage / "plugins/wayland-graphics-integration-server" /
                            ("libqt-wayland-compositor-" + integration + ".so");
        if (!fs::is_regular_file(plugin))
            throw std::runtime_error("Install the Qt Wayland compositor integration " + integration);
        Args test = command;
        test.insert(test.end(), {"MESA_LOADER_DRIVER_OVERRIDE=iris",
                                 "QT_WAYLAND_HARDWARE_INTEGRATION=" + integration, executable, "--iris"});
        execute(test);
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

void Build::testQDoc() const
{
    const fs::path qdoc = stage / "bin/qdoc";
    const fs::path fixture = build / ("qttools-everywhere-src-" + qtVersion) /
            "src/qdoc/qdoc/tests/validateqdocoutputfiles/testdata/frienddeclarations";
    if (!fs::is_regular_file(qdoc) || !fs::is_regular_file(fixture / "frienddeclarations.qdocconf"))
        throw std::runtime_error("Build Qt Tools with QDoc before running test-qdoc");

    const TemporaryDirectory output(build / "port-tests");
    const fs::path allocator = output.path / "bump-allocator";
    const fs::path llvm = filSource / "llvm";
    execute({tool("fil++"), "-std=c++23", "-O0", "-DNDEBUG", "-pthread",
             "-I" + (qdocClang / "include").string(), "-I" + (llvm / "include").string(),
             root / "tests/llvm/bump-allocator.cpp", qdocClang / "lib/libLLVMSupport.a",
             qdocClang / "lib/libLLVMDemangle.a", "-o", allocator});
    execute({allocator});

    const fs::path declarationName = output.path / "declaration-name";
    const fs::path clang = filSource / "clang";
    execute({tool("fil++"), "-std=c++23", "-O0", "-DNDEBUG", "-pthread",
             "-I" + (qdocClang / "source-overrides/clang/include").string(),
             "-I" + (clang / "include").string(), "-I" + (qdocClang / "tools/clang/include").string(),
             "-I" + (qdocClang / "include").string(), "-I" + (llvm / "include").string(),
             root / "tests/clang/declaration-name.cpp", "-Wl,--start-group",
             qdocClang / "lib/libclangBasic.a", qdocClang / "lib/libLLVMOption.a",
             qdocClang / "lib/libLLVMTargetParser.a", qdocClang / "lib/libLLVMSupport.a",
             qdocClang / "lib/libLLVMDemangle.a", "-Wl,--end-group", "-o", declarationName});
    execute({declarationName});
    const fs::path declarationAccess = output.path / "decl-access-pair";
    execute({tool("fil++"), "-std=c++23", "-O2",
             "-I" + (qdocClang / "source-overrides/clang/include").string(),
             "-I" + (clang / "include").string(), "-I" + (qdocClang / "tools/clang/include").string(),
             "-I" + (qdocClang / "include").string(), "-I" + (llvm / "include").string(),
             root / "tests/clang/decl-access-pair.cpp", "-o", declarationAccess});
    execute({declarationAccess});
    const fs::path actionResult = output.path / "action-result";
    execute({tool("fil++"), "-std=c++23", "-O2",
             "-I" + (qdocClang / "source-overrides/clang/include").string(),
             "-I" + (clang / "include").string(), "-I" + (qdocClang / "tools/clang/include").string(),
             "-I" + (qdocClang / "include").string(), "-I" + (llvm / "include").string(),
             root / "tests/clang/action-result.cpp", qdocClang / "lib/libLLVMSupport.a",
             qdocClang / "lib/libLLVMDemangle.a", "-o", actionResult});
    execute({actionResult});
    const fs::path lazyPointer = output.path / "lazy-offset-pointer";
    execute({tool("fil++"), "-std=c++23", "-O2",
             "-I" + (qdocClang / "source-overrides/clang/include").string(),
             "-I" + (clang / "include").string(), "-I" + (qdocClang / "tools/clang/include").string(),
             "-I" + (qdocClang / "include").string(), "-I" + (llvm / "include").string(),
             root / "tests/clang/lazy-offset-pointer.cpp", qdocClang / "lib/libLLVMSupport.a",
             qdocClang / "lib/libLLVMDemangle.a", "-o", lazyPointer});
    execute({lazyPointer});
    const fs::path declarationKey = output.path / "declaration-name-key";
    execute({tool("fil++"), "-std=c++23", "-O2",
             "-I" + (qdocClang / "source-overrides/clang/include").string(),
             "-I" + (clang / "include").string(), "-I" + (qdocClang / "tools/clang/include").string(),
             "-I" + (qdocClang / "include").string(), "-I" + (llvm / "include").string(),
             root / "tests/clang/declaration-name-key.cpp", qdocClang / "lib/libLLVMSupport.a",
             qdocClang / "lib/libLLVMDemangle.a", "-o", declarationKey});
    execute({declarationKey});
    const fs::path qualifiedType = output.path / "qual-type";
    execute({tool("fil++"), "-std=c++23", "-O0",
             "-I" + (qdocClang / "source-overrides/clang/include").string(),
             "-I" + (clang / "include").string(), "-I" + (qdocClang / "tools/clang/include").string(),
             "-I" + (qdocClang / "include").string(), "-I" + (llvm / "include").string(),
             root / "tests/clang/qual-type.cpp", qdocClang / "lib/libLLVMSupport.a",
             qdocClang / "lib/libLLVMDemangle.a", "-o", qualifiedType});
    execute({qualifiedType});
    const fs::path tempFileSignals = output.path / "temp-file-signals";
    execute({tool("fil++"), "-std=c++17", "-fno-rtti", "-O0", "-DNDEBUG", "-pthread",
             "-I" + (qdocClang / "include").string(), "-I" + (llvm / "include").string(),
             root / "tests/llvm/temp-file-signals.cpp", qdocClang / "lib/libLLVMSupport.a",
             qdocClang / "lib/libLLVMDemangle.a", "-o", tempFileSignals});
    execute({"timeout", "15s", tempFileSignals, output.path});
    execute({"timeout", "60s", qdoc, "-outputdir", output.path,
             fixture / "frienddeclarations.qdocconf"});
    std::ifstream webxml(output.path / "webxml/friendclass.webxml");
    const std::string contents{std::istreambuf_iterator<char>(webxml), {}};
    std::ifstream html(output.path / "html/friendclass.html");
    const std::string page{std::istreambuf_iterator<char>(html), {}};
    if (contents.find("<function name=\"operator==\"") == std::string::npos ||
        contents.find("hidden-friend=\"true\"") == std::string::npos ||
        contents.find("<function name=\"operator!=\"") != std::string::npos ||
        page.find("href=\"friendclass.html#operator-eq-eq\"") == std::string::npos)
        throw std::runtime_error("QDoc did not document the C++ hidden friend in WebXML and HTML");
    std::cout << "QDoc generated the friend declarations fixture in WebXML and HTML\n";
}

void Build::testAddon(const std::string &module, const Args &options) const
{
    const bool useSpeechDispatcher = module == "qtspeech" && options == Args{"--speech-dispatcher"};
    const bool useNetwork = module == "qtwebengine" && options == Args{"--network"};
    const bool useWasm = module == "qtwebengine" && options == Args{"--wasm"};
    const bool useExtensions = module == "qtwebengine" && options == Args{"--extensions"};
    const bool useWebRtcMdns = module == "qtwebengine" && options == Args{"--webrtc-mdns"};
    const bool useWebRtc = useWebRtcMdns || (module == "qtwebengine" && options == Args{"--webrtc"});
    const bool useWebGpu = module == "qtwebengine" && options == Args{"--webgpu"};
    const bool useRealtimeGraphics = useWebRtc || useWebGpu;
    if (!options.empty() && !useSpeechDispatcher && !useNetwork && !useWasm && !useExtensions &&
        !useRealtimeGraphics)
        throw std::runtime_error("test-addon qtspeech accepts --speech-dispatcher, and "
                                 "test-addon qtwebengine accepts --network, --wasm, --extensions, "
                                 "--webrtc, --webrtc-mdns or --webgpu");
    if (useSpeechDispatcher && env("SPEECHD_ADDRESS").empty())
        throw std::runtime_error("Set SPEECHD_ADDRESS to the running Speech Dispatcher instance");

    if (module == "qtwebengine" || module == "qtwebview") {
        const bool webView = module == "qtwebview";
        Args modules = webView ? Args{"QtWebView"}
                              : Args{"QtWebEngineWidgets", "QtWebEngineQuick", "QtWebEngineCore",
                                     "QtQuick", "QtQml"};
        modules.insert(modules.end(), {"QtWidgets", "QtGui", "QtCore"});
        const fs::path qt = env("QTBASE_BUILD_DIR", stage.string());
        // The original system toolchain uses the separate signal-context runtime.
        // A staged toolchain supplies the runtime that matches its compiler and headers.
        const fs::path signalRuntime = build / "port-tests/filc-signal-context-snapshot/runtime";
        const fs::path webEngineDeps = env("QT_FILC_WEBENGINE_NSPR_PREFIX", build / "qt-addons/webengine-deps");
        const fs::path nss = env("QT_FILC_WEBENGINE_NSS_PREFIX",
                                 build / "qt-addons/webengine-tool-sources/nss-3.134/dist/Release");
        const bool systemToolchain = fil == "/opt/fil";
        std::vector<fs::path> runtimeRoots{stage, webEngineDeps, nss, desktop, prefix, deps, fil};
        if (qt != stage)
            runtimeRoots.insert(std::next(runtimeRoots.begin()), qt);
        if (useWebGpu) {
            const fs::path vulkan = env("QT_FILC_VULKAN_PREFIX", build / "vulkan-deps");
            runtimeRoots.insert(std::next(runtimeRoots.begin()), vulkan);
        }
        if (!systemToolchain)
            std::rotate(runtimeRoots.begin(), std::prev(runtimeRoots.end()), runtimeRoots.end());
        Args flags{"-fPIC", "-Wl,-rpath-link," + runtimePath(runtimeRoots)};
        if (systemToolchain && fs::is_regular_file(signalRuntime / "lib/libpizlo.so"))
            runtimeRoots.insert(runtimeRoots.begin(), signalRuntime);
        if (webView)
            flags.push_back("-DQT_FILC_TEST_WEBVIEW");
        std::string chromiumFlags = "--no-sandbox --disable-gpu --js-flags=--jitless "
                                    "--enable-logging=stderr";
        if (useWasm || useWebRtc || useExtensions)
            chromiumFlags = "--disable-gpu --enable-logging=stderr";
        // The local data-channel fixture uses numeric host candidates so it
        // can run independently of multicast DNS on the test host.
        if (useWebRtc && !useWebRtcMdns)
            chromiumFlags += " --disable-features=WebRtcHideLocalIpsWithMdns";
        if (useWebGpu)
            chromiumFlags = "--enable-features=WebGPUService --enable-logging=stderr";
        const Args browserEnv{
            "LD_LIBRARY_PATH=" + runtimePath(runtimeRoots),
            "QT_PLUGIN_PATH=" + (stage / "plugins").string() + ":" + (qt / "plugins").string(),
            "QML_IMPORT_PATH=" + (stage / "qml").string(), "QT_WEBVIEW_PLUGIN=webengine",
            "QTWEBENGINEPROCESS_PATH=" + (stage / "libexec/QtWebEngineProcess").string(),
            "QTWEBENGINE_RESOURCES_PATH=" + (stage / "resources").string(),
            "QTWEBENGINE_LOCALES_PATH=" + (stage / "translations/qtwebengine_locales").string(),
            "QTWEBENGINE_CHROMIUM_FLAGS=" + chromiumFlags};
        if (useWasm || useNetwork || useExtensions || useRealtimeGraphics) {
            std::string fixture = "realtime-graphics-smoke";
            if (useWasm)
                fixture = "wasm-smoke";
            if (useNetwork)
                fixture = "https-smoke";
            if (useExtensions)
                fixture = "extension-smoke";
            Args libraries{"QtWebEngineCore", "QtWidgets", "QtGui", "QtCore"};
            if (useNetwork || useExtensions)
                libraries.push_back("QtNetwork");
            if (useWasm)
                libraries.push_back("QtWebEngineWidgets");
            const auto executable = compileExample(
                build / "port-tests/webengine-runtime-smoke" / fixture,
                {root / "tests/webengine" / (fixture + ".cpp")}, {stage, qt}, libraries, flags);
            Args command{"timeout", useNetwork ? "1200s" : "60s"};
            if (useWebRtcMdns)
                command.insert(command.end(), {"/bin/sh", root / "tests/webengine/run-webrtc-mdns.sh"});
            command.insert(command.end(), {"env", "QT_QPA_PLATFORM=offscreen"});
            command.insert(command.end(), browserEnv.begin(), browserEnv.end());
            command.push_back(executable);
            if (useRealtimeGraphics)
                command.push_back(useWebRtcMdns ? "webrtc-mdns" : useWebRtc ? "webrtc" : "webgpu");
            execute(command);
            const std::string_view feature = useNetwork ? "HTTPS sites" : useWasm ? "WebAssembly"
                : useExtensions ? "extension content script" : useWebRtcMdns ? "WebRTC mDNS data channel"
                : useWebRtc ? "WebRTC data channel" : "WebGPU compute";
            std::cout << "qtwebengine " << feature << " passed\n";
            return;
        }
        const auto executable = compileExample(
            build / "port-tests/webengine-runtime-smoke" / module,
            {root / "tests/webengine/browser-smoke.cpp"}, {stage, qt}, modules, flags);
        for (const auto &mode : webView ? Args{"webview"} : Args{"widgets", "quick"}) {
            Args command{"timeout", "180s", "xvfb-run", "-a", "env", "QT_QPA_PLATFORM=xcb"};
            command.insert(command.end(), browserEnv.begin(), browserEnv.end());
            command.insert(command.end(), {executable, mode});
            execute(command);
            std::cout << module << ' ' << mode << " browser rendering passed\n";
        }
        return;
    }

    struct Test {
        std::string_view module;
        Args libraries;
    };
    const Test tests[] = {
        {"qt3d", {"Qt3DExtras", "Qt3DRender", "Qt3DCore", "QtGui", "QtCore"}},
        {"qt5compat", {"QtCore5Compat", "QtCore"}},
        {"qtcanvaspainter", {"QtCanvasPainter", "QtGui", "QtCore"}},
        {"qtcharts", {"QtCharts", "QtWidgets", "QtGui", "QtCore"}},
        {"qtcoap", {"QtCoap", "QtNetwork", "QtCore"}},
        {"qtconnectivity", {"QtBluetooth", "QtNfc", "QtCore"}},
        {"qtdatavis3d", {"QtDataVisualization", "QtGui", "QtCore"}},
        {"qtgraphs", {"QtGraphs", "QtGui", "QtCore"}},
        {"qtgrpc", {"QtGrpc", "QtProtobuf", "QtNetwork", "QtCore"}},
        {"qthttpserver", {"QtHttpServer", "QtNetwork", "QtCore"}},
        {"qtimageformats", {"QtGui", "QtCore"}},
        {"qtlanguageserver", {"QtLanguageServer", "QtJsonRpc", "QtCore"}},
        {"qtlocation", {"QtLocation", "QtPositioning", "QtQml", "QtGui", "QtCore"}},
        {"qtlottie", {"QtQml", "QtGui", "QtCore"}},
        {"qtmqtt", {"QtMqtt", "QtNetwork", "QtCore"}},
        {"qtmultimedia", {"QtMultimedia", "QtGui", "QtCore"}},
        {"qtnetworkauth", {"QtNetworkAuth", "QtNetwork", "QtCore"}},
        {"qtopcua", {"QtOpcUa", "QtCore"}},
        {"qtpdf", {"QtPdfWidgets", "QtPdf", "QtWidgets", "QtQml", "QtGui", "QtCore"}},
        {"qtpositioning", {"QtPositioning", "QtCore"}},
        {"qtquick3d", {"QtQuick", "QtQml", "QtGui", "QtCore"}},
        {"qtquicktimeline", {"QtQml", "QtGui", "QtCore"}},
        {"qtremoteobjects", {"QtRemoteObjects", "QtNetwork", "QtCore"}},
        {"qtscxml", {"QtScxml", "QtCore"}},
        {"qtsensors", {"QtSensors", "QtCore"}},
        {"qtserialbus", {"QtSerialBus", "QtCore"}},
        {"qtserialport", {"QtSerialPort", "QtCore"}},
        {"qtshadertools", {"QtShaderTools", "QtGui", "QtCore"}},
        {"qtspeech", {"QtTextToSpeech", "QtMultimedia", "QtCore"}},
        {"qtsvg", {"QtSvgWidgets", "QtSvg", "QtWidgets", "QtGui", "QtCore"}},
        {"qttasktree", {"QtTaskTree", "QtCore"}},
        {"qtvirtualkeyboard", {"QtVirtualKeyboard", "QtWidgets", "QtGui", "QtCore"}},
        {"qtwayland", {"QtWaylandCompositor", "QtGui", "QtCore"}},
        {"qtwebchannel", {"QtWebChannel", "QtCore"}},
        {"qtwebsockets", {"QtWebSockets", "QtNetwork", "QtCore"}},
    };
    const auto *test = std::find_if(std::begin(tests), std::end(tests),
                                   [&](const Test &entry) { return entry.module == module; });
    if (test == std::end(tests))
        throw std::runtime_error("No add-on smoke test is registered for " + module);
    const fs::path qt = env("QTBASE_BUILD_DIR", stage.string());
    const std::string name = module.substr(2);
    Args libraries;
    const bool usesMultimedia = std::find(test->libraries.begin(), test->libraries.end(), "QtMultimedia")
            != test->libraries.end();
    if (usesMultimedia)
        libraries.push_back("-Wl,-rpath-link," + (media / "lib").string());
    const auto executable = compileExample(build / "port-tests/addons" / name,
                                            {root / "tests/addons" / (name + ".cpp")},
                                            {stage, qt}, test->libraries, {}, libraries);
    const std::string plugins = "QT_PLUGIN_PATH=" + (stage / "plugins").string() + ":" + (qt / "plugins").string();
    if (usesMultimedia) {
        const auto existingPath = env("LD_LIBRARY_PATH");
        setEnv("LD_LIBRARY_PATH", (media / "lib").string() + (existingPath.empty() ? "" : ":" + existingPath));
    }
    if (module == "qtmultimedia")
        setEnv("QT_MEDIA_BACKEND", "ffmpeg");
    Args command{"env", "QT_QPA_PLATFORM=offscreen", plugins, "QML_IMPORT_PATH=" + (stage / "qml").string(), executable};
    if (useSpeechDispatcher) {
        command.push_back("speechd");
        execute(command);
        return;
    }
    execute(command);
    if (module == "qtspeech" && fs::is_regular_file(stage / "plugins/texttospeech/libqtexttospeech_flite.so")) {
        setEnv("LD_LIBRARY_PATH", (flite / "lib").string() + ":" + env("LD_LIBRARY_PATH"));
        command.push_back("flite");
        execute(command);
    }
    std::cout << module << " smoke test passed\n";
}

void Build::test3DRender(bool quick, const Args &options) const
{
    const bool hardware = options == Args{"--iris"};
    if (!options.empty() && !hardware)
        throw std::runtime_error("The render test accepts only --iris");
    if (hardware && !fs::is_regular_file(iris / "lib/dri/iris_dri.so"))
        throw std::runtime_error("Run build-intel-mesa before testing with --iris");

    const std::string name = quick ? "quick3d-render" : "3d-render";
    const Args modules = quick ? Args{"QtQuick", "QtQml", "QtGui", "QtCore"}
                               : Args{"Qt3DExtras", "Qt3DRender", "Qt3DCore", "QtGui", "QtCore"};
    const auto executable = compileExample(build / "port-tests/addons" / name,
                                           {root / "tests/addons" / (name + ".cpp")}, {stage}, modules);
    std::vector<fs::path> runtimeRoots{stage, desktop, prefix, deps, fil};
    Args command{"timeout", "30s"};
    if (hardware)
        runtimeRoots.insert(runtimeRoots.begin(), iris);
    else
        command.insert(command.end(), {"xvfb-run", "-a"});
    command.insert(command.end(), {"env", "-u", "QT_QUICK_BACKEND", "-u", "LIBGL_ALWAYS_SOFTWARE",
                 "-u", "MESA_LOADER_DRIVER_OVERRIDE", "QT_QPA_PLATFORM=xcb", "QT_XCB_GL_INTEGRATION=xcb_egl",
                 "QT_PLUGIN_PATH=" + (stage / "plugins").string(), "QML_IMPORT_PATH=" + (stage / "qml").string(),
                 "LD_LIBRARY_PATH=" + runtimePath(runtimeRoots), "QSG_RHI_BACKEND=opengl",
                 "QSG_RHI_DISABLE_DISK_CACHE=1", "QSG_INFO=1"});
    if (hardware)
        command.insert(command.end(), {"MESA_LOADER_DRIVER_OVERRIDE=iris", "GALLIUM_DRIVER=iris"});
    else
        command.insert(command.end(), {"LIBGL_ALWAYS_SOFTWARE=1", "GALLIUM_DRIVER=softpipe"});
    const std::string expectedRenderer = hardware ? "Mesa Intel" : "softpipe";
    if (quick) {
        command.insert(command.end(), {executable, expectedRenderer});
        execute(command);
        std::cout << "Qt Quick 3D render test passed\n";
        return;
    }
    for (const std::string renderer : {"opengl", "rhi"}) {
        Args renderCommand = command;
        renderCommand.insert(renderCommand.end(), {"QT3D_RENDERER=" + renderer, executable, expectedRenderer});
        execute(renderCommand);
        std::cout << "Qt 3D " << renderer << " render test passed\n";
    }
}

void Build::testVirtualKeyboardPanel() const
{
    const fs::path fixtures = build / ("qtvirtualkeyboard-everywhere-src-" + qtVersion)
            / "tests/auto/inputpanel/data";
    if (!fs::is_regular_file(fixtures / "tst_inputpanel.qml"))
        throw std::runtime_error("Prepare Qt Virtual Keyboard to extract its input panel fixtures");

    const TemporaryDirectory output(build / "port-tests/virtualkeyboard-panel");
    const auto runnable = compileExample(output.path / "inputpanel",
                                         {root / "tests/addons/virtualkeyboard-panel.cpp"}, {stage},
                                         {"QtQuickTest", "QtQuick", "QtQml", "QtTest", "QtGui", "QtCore"});
    execute({"timeout", "65s", "xvfb-run", "-a", "env", "-u", "LD_LIBRARY_PATH",
             "QT_QPA_PLATFORM=xcb", "QT_QUICK_BACKEND=software", "QT_IM_MODULE=qtvirtualkeyboard",
             "QT_VIRTUALKEYBOARD_DESKTOP_DISABLE=1", "QT_PLUGIN_PATH=" + (stage / "plugins").string(),
             "QML_IMPORT_PATH=" + (stage / "qml").string(),
             "XDG_CONFIG_HOME=" + (output.path / "config").string(),
             "XDG_DATA_HOME=" + (output.path / "data").string(), runnable, "-input", fixtures,
             "tst_plugin::test_focusShowKeyboard", "tst_plugin::test_keyPress",
             "tst_plugin::test_keyPressNoPreviewForPasswordField", "tst_plugin::test_toggleShift",
             "tst_plugin::test_symbolMode", "tst_plugin::test_inputLocale",
             "tst_plugin::test_availableLocales", "tst_plugin::test_activeLocales"});
}

void Build::testVirtualKeyboardHandwriting() const
{
    const auto executable = compileExample(build / "port-tests/virtualkeyboard-handwriting/handwriting",
                                           {root / "tests/addons/virtualkeyboard-handwriting.cpp"}, {stage},
                                           {"QtVirtualKeyboard", "QtQml", "QtGui", "QtCore"});
    execute({"timeout", "12s", "env", "QT_QPA_PLATFORM=offscreen",
             "QML_IMPORT_PATH=" + (stage / "qml").string(),
             "QT_PLUGIN_PATH=" + (stage / "plugins").string(), executable});
}

void Build::testGrpcCodegen() const
{
    const fs::path fixtures = root / "tests/protobuf";
    const fs::path protoc = grpcDeps / "bin/protoc";
    const fs::path protobufGenerator = stage / "libexec/qtprotobufgen";
    const fs::path grpcGenerator = stage / "libexec/qtgrpcgen";
    if (!fs::is_regular_file(protoc))
        throw std::runtime_error("Run build-grpc-deps before testing Qt gRPC code generation");
    if (!fs::is_regular_file(protobufGenerator) || !fs::is_regular_file(grpcGenerator))
        throw std::runtime_error("Build Qt gRPC with --tools before testing code generation");

    const TemporaryDirectory output(build / "port-tests/grpc");
    const auto libraries = "LD_LIBRARY_PATH=" + runtimePath({grpcDeps, stage, desktop, prefix, deps, fil});
    const auto messageSwap = compileExample(output.path / "message-swap", {fixtures / "message-swap.cpp"},
                                            {grpcDeps}, {}, {"-DNDEBUG"},
                                            {"-lprotobuf", "-labsl_log_internal_check_op",
                                             "-labsl_log_internal_message"});
    execute({"env", libraries, messageSwap});

    const auto schema = output.path / "echo.proto";
    {
        std::ofstream file(schema);
        file.exceptions(std::ios::failbit | std::ios::badbit);
        file << R"(syntax = "proto3";
package portprobe;
option java_package = "org.qtproject.filc.portprobe";

message Request { string text = 1; }
message Reply { string text = 1; }

service Echo {
  rpc RoundTrip(Request) returns (Reply);
}
)";
        file.close();
    }
    const auto directory = output.path.string();
    execute({"env", libraries, protoc, "-I", output.path, "--cpp_out=" + directory,
             "--plugin=protoc-gen-qtprotobufgen=" + protobufGenerator.string(),
             "--qtprotobufgen_out=" + directory,
             "--plugin=protoc-gen-qtgrpcgen=" + grpcGenerator.string(),
             "--qtgrpcgen_out=" + directory, schema});
    if (!fs::is_regular_file(output.path / "echo.pb.cc") || !fs::is_regular_file(output.path / "echo.pb.h"))
        throw std::runtime_error("protoc did not emit the C++ message sources");

    const auto moc = hostQtTool("moc");
    const auto include = "-I" + (stage / "include").string();
    execute({moc, include, output.path / "echo.qpb.h", "-o", output.path / "moc_echo.qpb.cpp"});
    const auto clientMetaObject = output.path / "moc_echo_client.cpp";
    execute({moc, include, output.path / "echo_client.grpc.qpb.h", "-o", clientMetaObject});
    const auto generatedClient = compileExample(output.path / "generated-client",
                                               {fixtures / "generated-client.cpp", output.path / "echo.qpb.cpp",
                                                output.path / "echo_qtprotoreg.cpp",
                                                output.path / "echo_client.grpc.qpb.cpp", clientMetaObject},
                                               {stage}, {"QtGrpc", "QtProtobuf", "QtNetwork", "QtCore"});
    execute({"env", libraries, generatedClient});
}

void Build::testOpcUaLoopback() const
{
    const fs::path open62541 = build / ("qtopcua-everywhere-src-" + qtVersion) / "src/3rdparty/open62541";
    const fs::path source = open62541 / "open62541.c";
    if (!fs::is_regular_file(source))
        throw std::runtime_error("Prepare Qt OPC UA before running its loopback test");

    const fs::path output = build / "port-tests/addons";
    fs::create_directories(output);
    const fs::path server = output / "open62541-server.o";
    execute({tool("filcc"), "-std=gnu11", "-O0", "-g1", "-pthread", "-DUA_ENABLE_ENCRYPTION_OPENSSL",
             "-I" + (deps / "include").string(), "-c", source, "-o", server});
    const auto executable = compileExample(output / "opcua-loopback",
                                            {root / "tests/addons/opcua-loopback.cpp", server},
                                            {stage}, {"QtOpcUa", "QtNetwork", "QtCore"},
                                            {"-I" + open62541.string()},
                                            {"-lssl", "-lcrypto"});
    execute({"env", "QT_PLUGIN_PATH=" + (stage / "plugins").string(), "timeout", "25", executable});
    std::cout << "Qt OPC UA loopback read ServerStatus.CurrentTime\n";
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

void Build::buildMediaDependencies() const
{
    const fs::path work = build / "qt-media-deps";
    const fs::path projects = filSource / "projects";
    fs::create_directories(work / "tmp");
    setEnv("TMPDIR", (work / "tmp").string());
    setEnv("PKG_CONFIG_LIBDIR", pkgConfig(media) + ":" + pkgConfig(desktop) + ":" + env("PKG_CONFIG_LIBDIR"));
    const std::string link = "-Wl,-rpath," + runtimePath({media, desktop, deps, fil});
    setEnv("LDFLAGS", link + " " + env("LDFLAGS"));

    for (const std::string name : {"libsndfile", "pulseaudio"}) {
        if (fs::is_directory(work / name))
            continue;
        const auto recipe = name + ".projeny";
        fs::copy_file(projects / recipe, work / recipe, fs::copy_options::overwrite_existing);
        execute({filSource / "filc/projeny", "setup", work / recipe});
    }
    const fs::path sndfile = work / "libsndfile";
    execute({tool("bash"), "./configure", "--prefix=" + media.string(),
             "--libdir=" + (media / "lib").string(), "--disable-static", "--disable-external-libs",
             "--disable-mpeg", "--disable-alsa", "--disable-sqlite"}, sndfile);
    execute({tool("make"), "-j", jobs, "SHELL=" + tool("bash")}, sndfile);
    execute({tool("make"), "install", "SHELL=" + tool("bash")}, sndfile);

    const fs::path pulse = work / "pulse-build";
    setupMeson(work / "pulseaudio", pulse, media, {
        "--buildtype=release", "-Ddaemon=false", "-Dclient=true", "-Ddoxygen=false", "-Dman=false",
        "-Dtests=false", "-Dglib=enabled", "-Dc_link_args=" + link
    });
    execute({"meson", "compile", "-C", pulse, "-j", jobs});
    execute({"meson", "install", "-C", pulse, "--no-rebuild"});

    const fs::path ffmpeg = work / "ffmpeg-8.0.1";
    if (!fs::is_directory(ffmpeg)) {
        const TemporaryDirectory scratch(work);
        const fs::path original = projects / ffmpeg.filename();
        for (const auto &entry : fs::directory_iterator(original)) {
            const auto name = entry.path().filename();
            if (name == "extracted-source" || name == "build")
                continue;
            fs::copy(entry.path(), scratch.path / name,
                     fs::copy_options::recursive | fs::copy_options::copy_symlinks);
        }
        for (const auto &directory : fs::directory_iterator(scratch.path)) {
            if (!directory.is_directory() || !directory.path().filename().string().starts_with("lib"))
                continue;
            for (const auto &entry : fs::directory_iterator(directory)) {
                if (entry.path().extension() != ".v")
                    continue;
                bool global = false;
                rewriteLines(entry.path(), [&](std::string line) {
                    if (line.find("global:") != std::string::npos)
                        global = true;
                    if (line.find("local:") != std::string::npos)
                        global = false;
                    const auto symbol = line.find_first_not_of(" \t");
                    if (global && symbol != std::string::npos && line.ends_with(';'))
                        return line + "\n" + line.substr(0, symbol) + "pizlonated_" + line.substr(symbol);
                    return line;
                });
            }
        }
        fs::rename(scratch.path, ffmpeg);
    }
    const fs::path ffmpegObjects = work / "ffmpeg-shared";
    fs::create_directories(ffmpegObjects);
    execute({tool("bash"), ffmpeg / "configure", "--prefix=" + media.string(),
             "--libdir=" + (media / "lib").string(), "--cc=" + tool("filcc"),
             "--cxx=" + tool("fil++"), "--ar=" + tool("ar"), "--nm=" + tool("nm"),
             "--ranlib=" + tool("ranlib"), "--disable-asm", "--enable-shared", "--disable-static",
             "--disable-programs", "--disable-doc", "--disable-autodetect", "--disable-avdevice",
             "--disable-avfilter", "--extra-cflags=-D_XOPEN_SOURCE=600", "--extra-ldflags=" + link}, ffmpegObjects);
    execute({tool("make"), "-j", jobs}, ffmpegObjects);
    execute({tool("make"), "install"}, ffmpegObjects);
}

void Build::buildFlite() const
{
    const std::string name = "flite-2.2";
    const std::string archive = name + ".tar.gz";
    const fs::path work = build / "qt-addons";
    const fs::path tree = work / name;
    fetch(archive, "https://codeload.github.com/festvox/flite/tar.gz/refs/tags/v2.2", checksum(archive));
    if (!fs::is_directory(tree)) {
        const TemporaryDirectory scratch(work);
        extract(source / archive, scratch.path);
        fs::rename(scratch.path / name, tree);
    }

    setEnv("CFLAGS", "-O1 -g1");
    setEnv("AR", tool("ar"));
    setEnv("RANLIB", tool("ranlib"));
    execute({tool("bash"), "./configure", "--prefix=" + flite.string(), "--enable-shared",
             "--with-audio=none"}, tree);
    execute({tool("make"), "-j", jobs, "OTHER_BUILD_DIRS="}, tree);
    // Flite links shared libraries through a temporary directory shared by all targets.
    execute({tool("make"), "-C", "main", "-j1", "shared_libs"}, tree);

    const fs::path headers = flite / "include/flite";
    const fs::path libraries = flite / "lib";
    fs::create_directories(headers);
    fs::create_directories(libraries);
    const TemporaryDirectory scratch(flite);
    for (const auto &entry : fs::directory_iterator(tree / "include")) {
        const auto filename = entry.path().filename();
        if (filename.extension() == ".h") {
            fs::copy_file(entry.path(), scratch.path / filename);
            fs::rename(scratch.path / filename, headers / filename);
        }
    }
    for (const auto &entry : fs::directory_iterator(tree / "build/x86_64-linux-gnu/lib")) {
        const auto filename = entry.path().filename().string();
        if (filename.starts_with("libflite") && filename.find(".so") != std::string::npos) {
            fs::copy(entry.path(), scratch.path / filename, fs::copy_options::copy_symlinks);
            fs::rename(scratch.path / filename, libraries / filename);
        }
    }
}

void Build::buildQDocClang() const
{
    const fs::path llvm = filSource / "llvm";
    const fs::path clang = filSource / "clang";
    const fs::path llvmTablegen = env("LLVM_TABLEGEN", filSource / "build/bin/llvm-tblgen");
    const fs::path clangTablegen = env("CLANG_TABLEGEN", filSource / "build/bin/clang-tblgen");
    if (!fs::is_regular_file(llvm / "CMakeLists.txt") ||
        !fs::is_regular_file(clang / "CMakeLists.txt"))
        throw std::runtime_error("Set FILC_SOURCE_DIR to the Fil-C source checkout with LLVM and Clang");
    if (!fs::is_regular_file(llvmTablegen) || !fs::is_regular_file(clangTablegen))
        throw std::runtime_error("Set LLVM_TABLEGEN and CLANG_TABLEGEN to the matching host TableGen tools");

    const TemporaryDirectory scratch(qdocClang);
    const std::vector<fs::path> headers{
        "include/llvm/ADT/STLFunctionalExtras.h",
        "include/llvm/ADT/PointerIntPair.h",
        "include/llvm/Support/FileSystem.h",
        "include/llvm/Support/Allocator.h",
    };
    const std::vector<fs::path> unixImplementations{
        "lib/Support/Unix/Path.inc",
        "lib/Support/Unix/Signals.inc",
    };
    const std::vector<fs::path> clangSources{
        "include/clang/AST/DeclAccessPair.h",
        "include/clang/AST/DeclarationName.h",
        "include/clang/AST/ExternalASTSource.h",
        "include/clang/AST/Type.h",
        "include/clang/Sema/IdentifierResolver.h",
        "include/clang/Sema/Ownership.h",
        "include/clang/Serialization/ASTBitCodes.h",
        "lib/Sema/IdentifierResolver.cpp",
        "lib/Serialization/ASTReader.cpp",
    };
    const fs::path clangScratch = scratch.path / "clang";
    auto copySource = [](const fs::path &original, const fs::path &copy) {
        fs::create_directories(copy.parent_path());
        fs::copy_file(original, copy);
    };
    for (const auto &header : headers)
        copySource(llvm / header, scratch.path / header);
    for (const auto &source : unixImplementations)
        copySource(llvm / source, scratch.path / source);
    applyPatches(scratch.path, "llvm", true);
    for (const auto &file : clangSources)
        copySource(clang / file, clangScratch / file);
    applyPatches(clangScratch, "clang", true);

    auto changed = [](const fs::path &source, const fs::path &destination) {
        std::ifstream current(destination), replacement(source);
        return !current || !std::equal(std::istreambuf_iterator<char>(current), {},
                                       std::istreambuf_iterator<char>(replacement), {});
    };
    auto publish = [&](const fs::path &source, const fs::path &destination) {
        if (changed(source, destination)) {
            fs::create_directories(destination.parent_path());
            fs::rename(source, destination);
        }
    };
    // LLVM searches its generated include directory before its source headers.
    for (const auto &header : headers)
        publish(scratch.path / header, qdocClang / header);
    const fs::path llvmOverrides = qdocClang / "source-overrides";
    const fs::path overlay = qdocClang / "llvm-source-overlay.json";
    const fs::path clangOverrides = llvmOverrides / "clang";
    const fs::path clangOverlay = qdocClang / "clang-source-overlay.json";
    std::vector<std::string> changedDependencies;
    for (const auto &source : unixImplementations) {
        if (changed(scratch.path / source, llvmOverrides / source))
            changedDependencies.push_back(fs::weakly_canonical(llvm / source).string());
    }
    for (const auto &source : clangSources) {
        const auto replacement = clangOverrides / source;
        if (!fs::is_regular_file(replacement) ||
            (source.extension() == ".cpp" && changed(clangScratch / source, replacement)))
            changedDependencies.push_back(fs::weakly_canonical(clang / source).string());
    }
    // Ninja can record the original path for an overridden dependency.
    // Refresh the objects whose recorded inputs would miss an overlay change.
    for (const auto &objects : {qdocClang, build / "qt-addons/qttools-tools"}) {
        if (changedDependencies.empty() || !fs::is_regular_file(objects / ".ninja_deps"))
            continue;
        const auto dependencies = scratch.path / "ninja-dependencies";
        execute({"ninja", "-t", "deps"}, objects, dependencies);
        std::ifstream entries(dependencies);
        fs::path object;
        for (std::string line; std::getline(entries, line);) {
            if (const auto end = line.find(": #deps "); end != std::string::npos) {
                object = fs::path(line.substr(0, end)).lexically_normal();
            } else if (line.starts_with("    ") && object.extension() == ".o" &&
                       object.is_relative() && *object.begin() != ".." &&
                       std::find(changedDependencies.begin(), changedDependencies.end(),
                                 line.substr(4)) != changedDependencies.end()) {
                fs::remove(objects / object);
                object.clear();
            }
        }
    }
    {
        std::ofstream file(scratch.path / overlay.filename());
        file.exceptions(std::ios::failbit | std::ios::badbit);
        file << "{\"version\":0,\"use-external-names\":false,\"roots\":[";
        std::string_view separator;
        for (const auto &source : unixImplementations) {
            const auto replacement = llvmOverrides / source;
            publish(scratch.path / source, replacement);
            file << separator << "{\"type\":\"file\",\"name\":"
                 << std::quoted((llvm / source).string()) << ",\"external-contents\":"
                 << std::quoted(replacement.string()) << '}';
            separator = ",";
        }
        file << "]}\n";
        file.close();
    }
    publish(scratch.path / overlay.filename(), overlay);
    {
        std::ofstream file(scratch.path / clangOverlay.filename());
        file.exceptions(std::ios::failbit | std::ios::badbit);
        file << "{\"version\":0,\"roots\":[";
        std::string_view separator;
        for (const auto &source : clangSources) {
            const auto replacement = clangOverrides / source;
            publish(clangScratch / source, replacement);
            file << separator << "{\"type\":\"file\",\"name\":" << std::quoted((clang / source).string())
                 << ",\"external-contents\":" << std::quoted(replacement.string());
            if (source.extension() == ".cpp")
                file << ",\"use-external-name\":false";
            file << '}';
            separator = ",";
        }
        file << "]}\n";
        file.close();
    }
    publish(scratch.path / clangOverlay.filename(), clangOverlay);
    std::ostringstream compilerFlags;
    compilerFlags << "-DCMAKE_CXX_FLAGS=-ivfsoverlay " << std::quoted(overlay.string())
                  << " -ivfsoverlay " << std::quoted(clangOverlay.string());

    const fs::path launcher = qdocClang / "link-libclang";
    execute({tool("fil++"), "-std=c++23", "-O2", root / "scripts/link-libclang.cpp",
             "-o", scratch.path / "link-libclang"});
    fs::rename(scratch.path / "link-libclang", launcher);
    // LLVM's ELF backtrace symbolizer needs dl_iterate_phdr, which Fil-C does not export.
    execute({"cmake", "-S", llvm, "-B", qdocClang, "-G", "Ninja",
             "-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_C_COMPILER=" + tool("filcc"),
             "-DCMAKE_CXX_COMPILER=" + tool("fil++"), "-DCMAKE_CXX_LINKER_LAUNCHER=" + launcher.string(),
             "-DCMAKE_C_FLAGS_RELEASE=-O1 -DNDEBUG", "-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG",
             compilerFlags.str(),
             "-DLLVM_ENABLE_PROJECTS=clang", "-DLLVM_TARGETS_TO_BUILD=X86",
             "-DLLVM_TABLEGEN=" + llvmTablegen.string(), "-DCLANG_TABLEGEN=" + clangTablegen.string(),
             "-DLLVM_INCLUDE_TESTS=OFF", "-DCLANG_INCLUDE_TESTS=OFF", "-DCLANG_ENABLE_STATIC_ANALYZER=OFF",
             "-DLLVM_ENABLE_DUMP=ON", "-DLLVM_ENABLE_BACKTRACES=OFF",
             "-DLLVM_DISABLE_ASSEMBLY_FILES=ON", "-DLLVM_ENABLE_ZLIB=OFF",
             "-DLLVM_ENABLE_ZSTD=OFF", "-DLLVM_ENABLE_LIBXML2=OFF"});
    execute({"cmake", "--build", qdocClang, "--parallel", jobs, "--target", "libclang", "clangTooling"});
}

void Build::buildSpeechDispatcher() const
{
    if (!fs::is_regular_file(flite / "lib/libflite.so") ||
        !fs::is_regular_file(media / "lib/pkgconfig/libpulse.pc"))
        throw std::runtime_error("Run build-flite and build-media-deps before building Speech Dispatcher");

    const fs::path work = build / "qt-addons/speech-dispatcher";
    const std::string dotconfRevision = "7c3e0515c29efce45de6aae29befb2ab4396bd60";
    const std::string dotconfName = "dotconf-" + dotconfRevision;
    const std::string speechName = "speech-dispatcher-0.12.1";
    const std::string dotconfArchive = dotconfName + ".tar.gz";
    const std::string speechArchive = speechName + ".tar.gz";
    fetch(dotconfArchive, "https://codeload.github.com/williamh/dotconf/tar.gz/" + dotconfRevision,
          checksum(dotconfArchive));
    fetch(speechArchive, "https://github.com/brailcom/speechd/releases/download/0.12.1/" + speechArchive,
          checksum(speechArchive));

    const fs::path dotconf = work / dotconfName;
    const fs::path speech = work / speechName;
    if (!fs::is_directory(dotconf)) {
        const TemporaryDirectory scratch(work);
        extract(source / dotconfArchive, scratch.path);
        execute({"autoreconf", "-fi"}, scratch.path / dotconfName);
        fs::rename(scratch.path / dotconfName, dotconf);
    }
    if (!fs::is_directory(speech)) {
        const TemporaryDirectory scratch(work);
        extract(source / speechArchive, scratch.path);
        applyPatches(scratch.path / speechName, "speech-dispatcher");
        fs::rename(scratch.path / speechName, speech);
    } else {
        applyPatches(speech, "speech-dispatcher", true);
    }

    const std::vector<fs::path> dependencies{speechDispatcher, flite, media, deps, fil};
    const std::string link = "-Wl,-rpath," + runtimePath(dependencies);
    const std::string linkFlags = link + " -L" + (flite / "lib").string() + " " + env("LDFLAGS");
    setEnv("LDFLAGS", linkFlags);
    setEnv("PKG_CONFIG_LIBDIR", pkgConfig(speechDispatcher) + ":" + pkgConfig(media) + ":" +
           env("PKG_CONFIG_LIBDIR"));
    setEnv("CPPFLAGS", "-I" + (speechDispatcher / "include").string() + " -I" +
           (flite / "include").string() + " -I" + (media / "include").string() + " " + env("CPPFLAGS"));
    setEnv("CFLAGS", "-O2 -g1");

    const std::string installPrefix = "--prefix=" + speechDispatcher.string();
    const std::string installLibdir = "--libdir=" + (speechDispatcher / "lib").string();
    execute({tool("bash"), "./configure", installPrefix, installLibdir, "--disable-static"}, dotconf);
    execute({tool("make"), "-j", jobs}, dotconf);
    execute({tool("make"), "install"}, dotconf);
    execute({tool("bash"), "./configure", installPrefix, installLibdir, "--disable-static",
             "--disable-ltdl", "--disable-python", "--disable-doc", "--with-flite", "--with-pulse",
             "--without-pipewire", "--without-libao", "--without-alsa", "--without-oss",
             "--without-nas", "--without-espeak", "--without-espeak-ng"}, speech);
    // The upstream module Makefile resets LDFLAGS in its makefile body.
    execute({tool("make"), "-j", jobs, "LDFLAGS=" + linkFlags}, speech);
    execute({tool("make"), "install", "LDFLAGS=" + linkFlags}, speech);
}

void Build::buildNspr() const
{
    const std::string name = "nspr-4.41";
    const std::string archive = name + ".tar.gz";
    const fs::path work = build / "qt-addons";
    const fs::path install = work / "webengine-deps";
    const fs::path tree = work / name;
    const fs::path objects = work / "nspr-build";
    fetch(archive, "https://ftp.mozilla.org/pub/nspr/releases/v4.41/src/" + archive, checksum(archive));
    if (!fs::is_directory(tree)) {
        const TemporaryDirectory scratch(work);
        extract(source / archive, scratch.path);
        const auto extracted = scratch.path / name / "nspr";
        patch(extracted, root / "patches/nspr/0001-filc-linux-x64-atomics.patch");
        fs::rename(extracted, tree);
    }
    patch(tree, root / "patches/nspr/0002-preserve-arena-pointer-capabilities.patch", true);

    fs::create_directories(objects);
    execute({tool("bash"), tree / "configure", "--prefix=" + install.string(),
             "--enable-64bit", "--enable-optimize", "--disable-debug"}, objects);
    execute({tool("make"), "-j", jobs, "PR_MD_ASFILES=", "AR=" + tool("ar"),
             "RANLIB=" + tool("ranlib")}, objects);
    execute({tool("make"), "install", "PR_MD_ASFILES="}, objects);

    const auto lib = (install / "lib").string();
    const fs::path atomicTest = objects / "test-atomic";
    execute({tool("filcc"), tree / "pr/tests/atomic.c", "-I" + (install / "include/nspr").string(),
             "-L" + lib, "-Wl,-rpath," + lib, "-lnspr4", "-o", atomicTest});
    execute({atomicTest});

    const fs::path arenaTest = objects / "test-arena-capabilities";
    execute({tool("filcc"), root / "tests/nspr/arena.c", "-I" + (install / "include/nspr").string(),
             "-L" + lib, "-Wl,-rpath," + lib, "-lplds4", "-lnspr4", "-o", arenaTest});
    execute({arenaTest});
}

void Build::buildNss() const
{
    const std::string name = "nss-3.134";
    const std::string archive = name + "-with-nspr-4.41.tar.gz";
    const fs::path work = build / "qt-addons/webengine-tool-sources";
    const fs::path sourceTree = work / name;
    const fs::path nspr = build / "qt-addons/webengine-deps";
    const auto nsprLib = (nspr / "lib").string();
    if (!fs::is_regular_file(nspr / "include/nspr/plarena.h"))
        throw std::runtime_error("Run build-nspr before build-nss");

    fetch(archive, "https://ftp.mozilla.org/pub/security/nss/releases/NSS_3_134_RTM/src/" + archive,
          checksum(archive));
    if (!fs::is_directory(sourceTree)) {
        const TemporaryDirectory scratch(work);
        extract(source / archive, scratch.path);
        fs::rename(scratch.path / name, sourceTree);
    }
    const fs::path tree = sourceTree / "nss";
    for (const auto *name : {"0001-experimental-filc-freebl-and-exports.patch",
                             "0002-use-filc-safe-x86-feature-detection.patch",
                             "0003-preserve-arena-zeroing-capabilities.patch"})
        patch(tree, root / "patches/nss" / name, true);

    setEnv("AR", tool("ar"));
    setEnv("RANLIB", tool("ranlib"));
    setEnv("LDFLAGS", "-Wl,-rpath," + nsprLib);
    execute({tool("bash"), tree / "build.sh", "--dist=" + (sourceTree / "dist").string(), "--opt",
             "--with-nspr=" + (nspr / "include/nspr").string() + ":" + nsprLib, "--disable-tests",
             "-Duse_filc_aes_intrinsics=1", "-j", jobs}, tree);
    testNss();
}

void Build::testNss() const
{
    const fs::path work = build / "qt-addons";
    const fs::path sourceTree = work / "webengine-tool-sources/nss-3.134";
    const fs::path nss = sourceTree / "dist";
    const fs::path nspr = work / "webengine-deps";
    const fs::path output = build / "port-tests/nss";
    const auto nssLib = (nss / "Release/lib").string();
    const auto nsprLib = (nspr / "lib").string();
    const auto libraries = nssLib + ":" + nsprLib;
    const fs::path executable = output / "runtime";
    fs::create_directories(output);
    execute({tool("filcc"), "-std=c11", "-O2", root / "tests/nss/runtime.c",
             "-I" + (nss / "public/nss").string(), "-I" + (nspr / "include/nspr").string(),
             "-L" + nssLib, "-L" + nsprLib, "-Wl,-rpath-link," + libraries,
             "-lssl3", "-lnss3", "-lnspr4", "-o", executable});
    execute({"env", "-u", "NSS_DISABLE_HW_AES", "-u", "NSS_DISABLE_PCLMUL",
             "LD_LIBRARY_PATH=" + libraries, executable});
    execute({"env", "NSS_DISABLE_HW_AES=1", "NSS_DISABLE_PCLMUL=1", "LD_LIBRARY_PATH=" + libraries, executable});

    const fs::path nssSource = sourceTree / "nss";
    const fs::path arenaTest = output / "arena-regression";
    execute({tool("filcc"), "-std=c11", "-O2", "-DUSE_UTIL_DIRECTLY", root / "tests/nss/arena.c",
             "-I" + (nssSource / "lib/util").string(), "-I" + (nss / "public/nss").string(),
             "-I" + (nspr / "include/nspr").string(), "-L" + nsprLib,
             nssSource / "out/Release/libnssutil.a", "-lplds4", "-lplc4", "-lnspr4", "-o", arenaTest});
    execute({"env", "LD_LIBRARY_PATH=" + nsprLib, arenaTest});

    const TemporaryDirectory database(output);
    const fs::path certutil = nss / "Release/bin/certutil";
    const auto databaseSpec = "sql:" + database.path.string();
    execute({"env", "LD_LIBRARY_PATH=" + libraries, certutil, "-N", "--empty-password", "-d", databaseSpec});
    if (!fs::is_regular_file(database.path / "cert9.db") || !fs::is_regular_file(database.path / "key4.db"))
        throw std::runtime_error("NSS did not create the SQLite certificate and key databases");
    execute({"env", "LD_LIBRARY_PATH=" + libraries, certutil, "-L", "-d", databaseSpec});
}

void Build::buildGrpcDependencies() const
{
    const fs::path work = grpcDeps.parent_path();
    const fs::path abseil = work / "abseil-filc-20260107.1";
    if (!fs::is_directory(abseil)) {
        const fs::path abseilPort = filSource / "projects/abseil-cpp-20260107.1";
        if (!fs::is_regular_file(abseilPort / "CMakeLists.txt"))
            throw std::runtime_error("Set FILC_SOURCE_DIR to a Fil-C checkout with its Abseil 20260107.1 port");
        const TemporaryDirectory scratch(work);
        const fs::path copied = scratch.path / abseil.filename();
        fs::copy(abseilPort, copied, fs::copy_options::recursive | fs::copy_options::copy_symlinks);
        applyPatches(copied, "abseil", true);
        fs::rename(copied, abseil);
    } else {
        applyPatches(abseil, "abseil", true);
    }

    const std::string archive = "protobuf-v36.1.tar.gz";
    const fs::path protobuf = work / "protobuf-36.1";
    fetch(archive, "https://codeload.github.com/protocolbuffers/protobuf/tar.gz/refs/tags/v36.1",
          checksum(archive));
    if (!fs::is_directory(protobuf)) {
        const TemporaryDirectory scratch(work);
        extract(source / archive, scratch.path);
        const fs::path extracted = scratch.path / protobuf.filename();
        applyPatches(extracted, "protobuf");
        fs::rename(extracted, protobuf);
    } else {
        applyPatches(protobuf, "protobuf", true);
    }

    const auto buildPackage = [&](const fs::path &tree, const fs::path &objects, const Args &options) {
        Args configure{"cmake", "-S", tree, "-B", objects, "-G", "Ninja", cmakeToolchain(false),
                       "-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_CXX_STANDARD=20", "-DCMAKE_INSTALL_LIBDIR=lib",
                       "-DCMAKE_INSTALL_PREFIX=" + grpcDeps.string(),
                       "-DCMAKE_INSTALL_RPATH=" + (grpcDeps / "lib").string()};
        configure.insert(configure.end(), options.begin(), options.end());
        execute(configure);
        execute({"cmake", "--build", objects, "--parallel", jobs});
        execute({"cmake", "--install", objects});
    };
    buildPackage(abseil, work / "abseil-filc-build", {"-DBUILD_SHARED_LIBS=ON", "-DABSL_PROPAGATE_CXX_STD=ON"});
    buildPackage(protobuf, work / "protobuf",
                 {"-DCMAKE_FIND_ROOT_PATH=" + grpcDeps.string(), "-DCMAKE_PREFIX_PATH=" + grpcDeps.string(),
                  "-Dprotobuf_LOCAL_DEPENDENCIES_ONLY=ON", "-Dprotobuf_BUILD_TESTS=OFF",
                  "-Dprotobuf_BUILD_SHARED_LIBS=ON", "-Dprotobuf_WITH_ZLIB=OFF"});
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
    const fs::path install = iris;
    const fs::path work = install.parent_path();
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
    for (const auto *filename : {"0007-use-linear-buffers-for-legacy-wayland.patch",
                                "0008-decode-egl-device-handles-by-capability.patch"})
        patch(mesaTree, patches / filename, true);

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
                         "Commands: fetch-sources, fetch-qt <module>, build-deps, prepare-qt [module],\n"
                         "          configure-qt, configure-desktop-qt, configure-qtdeclarative,\n"
                         "          build-desktop-deps, build-intel-mesa, build-vulkan-loader, make-patch,\n"
                         "          cmake <configure arguments>, build-smoke, test-core,\n"
                         "          test-declarative [--quick] [--aot] [--modules], test-glx [--qt], test-vulkan,\n"
                         "          build-addon <module> [--tools] [configure options], prepare-webengine [--check],\n"
                         "          test-addon <module> [--speech-dispatcher for qtspeech]\n"
                         "            [--network, --wasm, --extensions, --webrtc, --webrtc-mdns or --webgpu for qtwebengine],\n"
                         "          test-qt3d-render [--iris], test-quick3d-render [--iris],\n"
                         "          test-virtualkeyboard-panel, test-virtualkeyboard-handwriting, test-wayland-gl [--iris],\n"
                         "          test-opcua-loopback, test-grpc-codegen,\n"
                         "          build-media-deps, build-flite, build-speech-dispatcher, build-grpc-deps,\n"
                         "          build-qdoc-clang, test-qdoc,\n"
                         "          build-nspr, build-nss, test-nss\n";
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
        else if (command == "fetch-qt" && arguments.size() == 1)
            project.fetchQt(arguments.front());
        else if (command == "build-addon" && !arguments.empty())
            project.buildAddon(arguments.front(), Args(arguments.begin() + 1, arguments.end()));
        else if (command == "test-addon" && !arguments.empty())
            project.testAddon(arguments.front(), Args(arguments.begin() + 1, arguments.end()));
        else if (command == "prepare-webengine" &&
                 (arguments.empty() || arguments == Args{"--check"}))
            project.prepareWebEngine(!arguments.empty());
        else if (command == "cmake") {
            Args args{"cmake", project.cmakeToolchain(!env("QT_FILC_DESKTOP_DEPS_PREFIX").empty()),
                      "-DQT_HOST_PATH=" + project.host.string()};
            args.insert(args.end(), arguments.begin(), arguments.end());
            execute(args);
        } else if (command == "test-declarative")
            project.testDeclarative(arguments);
        else if (command == "test-qt3d-render" || command == "test-quick3d-render")
            project.test3DRender(command == "test-quick3d-render", arguments);
        else if (command == "test-wayland-gl")
            project.testWaylandGl(arguments);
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
        else if (command == "build-media-deps")
            project.buildMediaDependencies();
        else if (command == "build-flite")
            project.buildFlite();
        else if (command == "build-speech-dispatcher")
            project.buildSpeechDispatcher();
        else if (command == "build-grpc-deps")
            project.buildGrpcDependencies();
        else if (command == "build-nspr")
            project.buildNspr();
        else if (command == "build-nss")
            project.buildNss();
        else if (command == "test-nss")
            project.testNss();
        else if (command == "build-intel-mesa")
            project.buildIntelMesa();
        else if (command == "build-qdoc-clang")
            project.buildQDocClang();
        else if (command == "test-qdoc")
            project.testQDoc();
        else if (command == "build-vulkan-loader")
            project.buildVulkan();
        else if (command == "build-smoke")
            project.buildSmoke();
        else if (command == "test-core")
            project.testCore();
        else if (command == "test-vulkan")
            project.testVulkan();
        else if (command == "test-opcua-loopback")
            project.testOpcUaLoopback();
        else if (command == "test-virtualkeyboard-panel")
            project.testVirtualKeyboardPanel();
        else if (command == "test-virtualkeyboard-handwriting")
            project.testVirtualKeyboardHandwriting();
        else if (command == "test-grpc-codegen")
            project.testGrpcCodegen();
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
