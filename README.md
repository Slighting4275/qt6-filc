# Qt 6 on Fil-C

Build scripts and patches for **Qt 6.12.1** on Linux with [Fil-C](https://fil-c.org), the memory-safe implementation of C and C++. The QtBase builds run Qt Widgets programs on X11 and Wayland.

The project wiki gives a desktop support overview. [GitHub Wiki](https://github.com/Slighting4275/qt6-filc/wiki) · [GitLab Wiki](https://gitlab.com/exalted6165/qt6-filc/-/wikis/home) · [Wiki source](docs/wiki/Home.md)

The target Qt libraries, their X11 and D-Bus helpers, and the application are compiled with `filcc` and `fil++`. The build driver and linker helper in this repository also run under Fil-C. CMake describes the build and invokes external build tools. The QML compiler and interpreter tests supply short QML inputs to exercise those Qt features.

## Verified desktop support

The shared x86-64 Linux build runs Qt Widgets, QML, and Qt Quick on X11 and Wayland. Qt Quick rendered and animated a test scene through OpenGL ES 3.1 over EGL with Mesa `softpipe`. The staged build also passed SQLite, D-Bus, TLS, and PDF printing through CUPS checks.

The upstream `QProperty` suite recorded 75 passes. The `QJSValue` suite recorded 185 passes and 157 skips, matching native Qt's results for that suite.

## Default static build

| Piece | Version | Notes |
|---|---|---|
| qtbase | 6.12.1 | static; Core, Gui, Widgets, Network (OpenSSL 3), Sql (SQLite), DBus, Concurrent, Test, Xml; X11 (xcb), offscreen and minimal platforms |
| xcb-util, -image, -keysyms, -renderutil, -wm, -cursor | 0.4.x / 0.1.6 | needed by Qt's xcb platform plugin |
| libxkbcommon (+ x11) | 1.13.2 | keyboard handling |
| libdbus | 1.16.4 | client library only, for QtDBus (BlueZ, notifications) |

The default static profile disables OpenGL, Vulkan, Wayland, ICU, GLib, and PrintSupport.

## Requirements

- Fil-C 0.687 or later at `/opt/fil` (`FILC_ROOT`), from the [Fil-C releases](https://github.com/pizlonator/fil-c/releases).
- A Fil-C prefix with libX11/xcb, freetype, fontconfig, harfbuzz, libpng, libjpeg and expat (`QT_FILC_DEPS_PREFIX`). Fil-C's own ports under `projects/` build these.
- The host's Qt **6.12.1** (`qt6-base`) for `moc`, `rcc` and `uic`; Qt is cross-built with `QT_HOST_PATH=/usr`.
- CMake 3.24+, Ninja, Meson, Python 3, GNU binutils, and a POSIX shell.

## Build

```bash
mkdir -p build
"${FILC_ROOT:-/opt/fil}/bin/fil++" -std=c++20 -O2 scripts/build.cpp -o build/qt-filc

export QT_FILC_PREFIX=/opt/qt6-filc          # where everything is installed
export QT_FILC_DEPS_PREFIX=/path/to/filc/deps
build/qt-filc fetch-sources                  # downloads and checks SHA256SUMS
build/qt-filc build-deps                     # xcb-util*, xkbcommon, libdbus
build/qt-filc prepare-qt                     # extract qtbase, apply patches/qtbase/*.patch
build/qt-filc configure-qt
cmake --build build/qt-build -j5 && cmake --install build/qt-build
```

Build an application against it:

```bash
cmake -S app -B app/build -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=$PWD/scripts/filc-toolchain.cmake \
  -DCMAKE_PREFIX_PATH=$QT_FILC_PREFIX/qt6 -DQT_HOST_PATH=/usr -DCMAKE_BUILD_TYPE=Release
```

For the static profile, link the plugins your app uses with `qt_import_plugins(app INCLUDE Qt6::QXcbIntegrationPlugin Qt6::QSQLiteDriverPlugin)`. The [smoke program](smoke/) exercises Widgets, SQLite, D-Bus, and TLS.

## Shared QtBase build

The shared profile enables X11, Wayland client support, OpenGL ES through EGL, Qt PrintSupport with CUPS, ICU, and GLib. It uses the same Fil-C QtBase patches as the static build. Run the source and dependency steps above before configuring this profile.

```bash
export FILC_SOURCE_DIR="$HOME/src/fil-c"
build/qt-filc build-desktop-deps
build/qt-filc configure-desktop-qt
cmake --build build/qt-desktop-build -j5
cmake --install build/qt-desktop-build
```

The dependency script uses Fil-C's Wayland 1.24.0 port, Wayland Protocols 1.45, and the Mesa port from the Fil-C source checkout. Build `filc/projeny` in that checkout and install Python Mako for Mesa's generators. The script also builds a CUPS client for queues configured on a CUPS server. The default dependency and Qt install directories are `build/desktop-deps` and `build/qt-desktop-stage`. Override them with `QT_FILC_DESKTOP_DEPS_PREFIX` and `QT_FILC_DESKTOP_INSTALL_PREFIX`.

Point the Fil-C toolchain at the shared install when configuring an application. This example builds the Widgets smoke program.

```bash
qt_stage="$PWD/build/qt-desktop-stage"
QT_FILC_PREFIX="$qt_stage" QT_FILC_DESKTOP_DEPS_PREFIX="$PWD/build/desktop-deps" \
  cmake -S smoke -B build/desktop-smoke -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/scripts/filc-toolchain.cmake" \
  -DCMAKE_PREFIX_PATH="$qt_stage" -DQT_HOST_PATH=/usr -DCMAKE_BUILD_TYPE=Release
cmake --build build/desktop-smoke
```

When linking shared plugins, the Fil-C toolchain restores Qt's on-disk metadata section. Qt can then identify the plugin before loading its library.

The Fil-C Mesa build provides software rendering through `softpipe`. To select it explicitly, set `LIBGL_ALWAYS_SOFTWARE=1` and `GALLIUM_DRIVER=softpipe`. On X11, `QT_XCB_GL_INTEGRATION=xcb_egl` selects the EGL integration.

## X11 software GLX

The Mesa Xlib GLX profile and Qt's XCB GLX plugin both rendered and read back a pixel through desktop OpenGL on Xvfb. Mesa installs this profile in its own prefix because the Xlib GLX build disables EGL. Use `QT_FILC_GLX_PREFIX` to change the default `build/glx-deps` location.

```bash
QT_FILC_BUILD_GLX=1 build/qt-filc build-desktop-deps
glx_prefix="$PWD/build/glx-deps"
qt_glx_build="$PWD/build/qt-glx-build"
QT_FILC_DESKTOP_DEPS_PREFIX="$glx_prefix" build/qt-filc configure-qt \
  -B "$qt_glx_build" -DBUILD_SHARED_LIBS=ON -DINPUT_opengl=desktop \
  -DFEATURE_opengl=ON -DFEATURE_glx=ON
cmake --build "$qt_glx_build" --target Gui QXcbIntegrationPlugin QXcbGlxIntegrationPlugin -j5

QT_FILC_DESKTOP_DEPS_PREFIX="$glx_prefix" \
  cmake -S tests/glx -B build/port-tests/glx -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/scripts/filc-toolchain.cmake" \
  -DCMAKE_FIND_ROOT_PATH="$qt_glx_build" -DCMAKE_PREFIX_PATH="$qt_glx_build" \
  -DQT_HOST_PATH=/usr -DQT_FILC_TEST_QT_GLX=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/port-tests/glx
ctest --test-dir build/port-tests/glx --output-on-failure
```

Install Xvfb and `xvfb-run` on the host for these tests. On X11, `QT_XCB_GL_INTEGRATION=xcb_glx` selects the GLX plugin.

## Experimental Intel hardware OpenGL

The Mesa 24.3.4 Iris build rendered and read back pixels through Qt's XCB EGL and GLX plugins on Intel Lunar Lake (8086:64a0). Qt Quick also rendered and animated its regression scene through OpenGL ES 3.2 on the same GPU on X11 and Wayland.

Build the desktop dependencies first. Put a host `intel_clc` built from Mesa 24.3.4 on `PATH`. Mesa uses this tool to generate its embedded shaders at build time. The Iris driver and the target EGL, GLX, and GBM libraries are built with Fil-C. [Mesa 24.3.4 release and checksum](https://docs.mesa3d.org/relnotes/24.3.4.html)

```bash
build/qt-filc build-intel-mesa
iris_stage="$PWD/build/mesa-intel-24.3.4/iris-support/stage"
```

Run the Qt Quick regression built with `QT_FILC_TEST_QUICK=ON` from a hardware-backed X11 session. Its final line reports the binding result, pixel check, and animation position. In the render log, check that `RENDERER` names the Intel GPU.

```bash
env -u LIBGL_ALWAYS_SOFTWARE -u GALLIUM_DRIVER -u QT_QUICK_BACKEND \
  LD_LIBRARY_PATH="$iris_stage/lib:$PWD/build/desktop-deps/lib" \
  QT_QPA_PLATFORM=xcb QT_XCB_GL_INTEGRATION=xcb_egl QSG_RHI_BACKEND=opengl QSG_INFO=1 \
  build/port-tests/declarative/tst_quickbehavior
```

Gallium's export list includes Fil-C's DRI entry point names. The shader compiler also uses the shared patches for aligned freelist pointers, red-black tree parent pointers, and ELF build IDs. [Gallium export patch](patches/mesa/0005-export-gallium-dri-filc-symbols.patch)

The Intel performance-counter library builds at `-O0` to keep compile time down for its generated metrics source. [Intel metrics build patch](patches/mesa/0006-use-o0-for-intel-perf-with-filc.patch)

## Qt Declarative build

Build shared QtBase first. Install the matching native Qt Declarative and Qt Shader Tools packages for build-time tools such as `qmlcachegen` and `qsb`.

```bash
build/qt-filc prepare-qt qtdeclarative
build/qt-filc configure-qtdeclarative
cmake --build build/qtdeclarative-desktop-build -j5
cmake --install build/qtdeclarative-desktop-build
```

`QTBASE_BUILD_DIR` selects an alternate shared QtBase build tree. Keep `QT_FILC_DESKTOP_INSTALL_PREFIX` the same for both modules to install them together. The QV4 interpreter runs JavaScript at runtime. Qt's `qmlcachegen` can generate C++ ahead of time for eligible QML bindings and typed functions, and Fil-C compiles that C++ with the application. The QV4 native JIT is disabled.

Run the JavaScript and QML binding regression tests against the shared build trees.

```bash
cmake -S tests/declarative -B build/port-tests/declarative -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/scripts/filc-toolchain.cmake" \
  -DQTBASE_BUILD_DIR="$PWD/build/qt-desktop-build" \
  -DQTDECLARATIVE_BUILD_DIR="$PWD/build/qtdeclarative-desktop-build" \
  -DQT_HOST_PATH=/usr -DCMAKE_BUILD_TYPE=Release
cmake --build build/port-tests/declarative
ctest --test-dir build/port-tests/declarative --output-on-failure
```

The QML binding regression also checks the QML object model. Add `-DQT_FILC_TEST_QUICK=ON` to render and animate a Qt Quick scene written in C++ and compiled with `fil++`. Add `-DQT_FILC_TEST_QML_AOT=ON` to generate QML test input, check that `qmlcachegen` emits C++ for the binding and typed function, and compare the result with the Fil-C-compiled C++ binding.

## Vulkan loader

The Khronos Vulkan Loader builds with Fil-C using its C implementations for the loader entry points. The loader regression checks API version and extension enumeration in an isolated, driverless environment. An experimental Mesa 24.3.4 ANV build submitted a Vulkan buffer fill and read it back on Intel Lunar Lake (8086:64a0). Qt's `QVulkanInstance` enumerated the same GPU through the Fil-C loader.

```bash
build/qt-filc fetch-sources
build/qt-filc build-vulkan-loader
vulkan_prefix="$PWD/build/vulkan-deps"
cmake -S tests/vulkan-loader -B build/port-tests/vulkan -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/scripts/filc-toolchain.cmake" \
  -DCMAKE_FIND_ROOT_PATH="$vulkan_prefix" -DCMAKE_PREFIX_PATH="$vulkan_prefix" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build/port-tests/vulkan
ctest --test-dir build/port-tests/vulkan --output-on-failure
```

Build the desktop dependencies before the loader. Use `QT_FILC_VULKAN_PREFIX` to change the Vulkan install prefix.

To configure a separate QtBase build with Vulkan support, point CMake at the loader prefix.

```bash
build/qt-filc configure-desktop-qt -B build/qt-vulkan-build -DFEATURE_vulkan=ON \
  -DCMAKE_FIND_ROOT_PATH="$vulkan_prefix" -DCMAKE_PREFIX_PATH="$vulkan_prefix"
```

The installed Fil-C runtime lacks `dl_iterate_phdr`. The experimental [Mesa Intel build-ID patch](patches/mesa/0003-read-intel-elf-build-id.patch) uses `dladdr` and ELF program headers from the named file to retrieve GNU build IDs for ANV and Iris. The lookup matched `readelf` for a Fil-C executable and shared library. The [Mesa red-black tree patch](patches/mesa/0004-preserve-rb-tree-parent-pointer.patch) preserves parent pointers used by the Intel shader compiler.

## Test QtCore

Build QtBase, then run its upstream `QProperty` tests and the `QVersionNumber` storage regression against the Fil-C build tree.

```bash
cmake -S tests -B build/port-tests/property -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/scripts/filc-toolchain.cmake" \
  -DQTBASE_BUILD_DIR="$PWD/build/qt-build" -DQT_HOST_PATH=/usr -DCMAKE_BUILD_TYPE=Release
cmake --build build/port-tests/property
ctest --test-dir build/port-tests/property --output-on-failure
```

## What had to change

Fil-C gives every pointer an invisible capability. A pointer turned into an integer and later back into a pointer has no capability and cannot be used; inline assembly is not allowed; and reads past the end of an object are caught even when they stay on the same page. Each patch below fixes one of these, under `#ifdef __FILC__` so normal builds are unchanged.

**Pointers kept in integers** (each would stop with "cannot read pointer with null object"):

- `QTaggedPointer` stores a real `char *` and adds the tag with pointer arithmetic.
- `QVariant::Private` packs the type-interface pointer into a 62-bit bit-field; a real pointer is kept beside it.
- `QModelIndex` keeps `internalPointer()` in a union with the integer id, so models that pass pointers (including `QComboBox`'s built-in model) keep them.
- `QObjectPrivate::TaggedSignalVector` (orphaned-connection list) keeps a tagged `char *`, held in an `std::atomic<char *>` wrapper, because `std::atomic` of a struct is lowered to integer atomics.
- `QEventLoopLocker` stores a tagged `char *`.
- `QReadLocker` / `QWriteLocker` keep the lock pointer and the "locked" flag separately.
- `QtPrivate::BindingStatusOrList` (per-thread binding status, touched by every new `QObject`) keeps a tagged `char *` in an `std::atomic<char *>`.
- `QPropertyBindingData`, its delayed-notification proxies, and observer backlinks preserve the pointer capability when updating a binding or changing its observer list.
- `QVersionNumber` moves heap-backed segments as a real pointer, preserving the compact storage for small versions.
- `qReallocAligned()` rounds to the alignment with pointer arithmetic instead of integer masking.
- `qt_initial_random_value()` and the seed code read `getauxval(AT_RANDOM)`, an address returned as an integer; Qt's `getrandom()` path is used instead.

**Inline assembly:**

- CPU feature detection (`cpuid`) reports the compile-time feature set (`qCompilerCpuFeatures`; Fil-C targets SSE4.2).
- The Valgrind client request in `qsimd.cpp` is left out, and `FEATURE_valgrind` is off.
- `QThread::currentThreadId()` reads `%fs` directly; the portable `pthread_self()` path is used.
- `convertDoubleTo<float>()` checks for overflow with `ldmxcsr`/`cvtsd2ss`; the portable range check is used.

**Reads past the end of an object** (the SIMD tricks Qt already turns off under AddressSanitizer):

- `qstricmp`'s 16-byte compare loop, `qustrlen`'s SSE2 path and the AES hash.

**libc differences:**

- Fil-C's libc has no `vfork()`; `QProcess` uses `fork()`.
- The Fil-C runtime panics on `sigaltstack()`, so QtTest's crash handler runs its signal handlers on the normal stack. Fil-C reports memory errors itself.

**Linking:** a static link against the Fil-C Qt with `-g` takes 4 to 8 GB of RAM in GNU ld. Parallel links ran a 30 GB machine out of memory. The toolchain file therefore puts every link in a Ninja job pool of depth 1 (`filc_link`) and passes `-Wl,--no-keep-memory`; compiles stay parallel.

The `build-deps` command adjusts linker version scripts and libtool export filters for Fil-C's `pizlonated_<name>` C symbols. It also drops `-fvisibility=hidden` for libdbus so its version script controls exports.

## Known limits

- The default shared desktop profile uses Mesa software rendering over EGL. X11 software GLX and experimental Intel hardware OpenGL have separate build profiles. Intel Vulkan hardware verification covers device enumeration and buffer readback on Lunar Lake.
- Fil-C programs run slower than normal builds (Fil-C's own figure is 1.5x to 5x), and the static binaries are large because they carry full debug info.

## License

The QtBase library port uses `LGPL-3.0-only` where Qt offers that option. The patches preserve the upstream copyright and SPDX notices, including the license alternatives in those notices.

The Qt build tools `moc`, `uic`, and `rcc` retain their upstream open-source terms under `GPL-3.0-only WITH Qt-GPL-exception-1.0`. Third-party components keep their own licenses. [Qt 6.12 licensing](https://doc.qt.io/qt-6.12/licensing.html)

The repository includes the [LGPL 3.0 text](LICENSES/LGPL-3.0-only.txt), the [GPL 3.0 text](LICENSES/GPL-3.0-only.txt), and the [Qt GPL exception](LICENSES/Qt-GPL-exception-1.0.txt). The QtBase source archive contains Qt's full set of license texts.
