# Qt 6 on Fil-C

Build scripts and patches for **Qt 6.12.1** on x86-64 Linux. Fil-C is a Clang-based toolchain that compiles existing C and C++ code with runtime memory checks. It uses pointer capabilities to check which objects a pointer can access and a garbage collector to manage allocation lifetimes. [Upstream Fil-C repository](https://github.com/pizlonator/fil-c/) · [How Fil-C works](https://fil-c.org/how)

The target Qt libraries, their linked dependencies, and the application use the Fil-C ABI and are built with `filcc` and `fil++`. Build-time generators such as `moc` can run from a matching native Qt installation. The Fil-C build driver generates toolchain settings for CMake and compiles and runs the smoke program and regression suites.

## Project status

The port is in **alpha**. The x86-64 Linux inventory has smoke coverage for all 43 runtime repositories, **38 of 38 (100%) upstream Qt 6.12.1 autotests passing cleanly (`25,875` assertions, `0` failures, `0` Fil-C traps)** across `qtbase` and 6 addon modules (`qtwebsockets`, `qtwebchannel`, `qthttpserver`, `qtpositioning`, `qt5compat`, `qtscxml`), and **4,971 upstream V8 14.0.365 tests** passing with **zero production V8 capability traps**. The installed QDoc generated the upstream C++ friend-declaration fixture in HTML and WebXML. Fil-C Qt WebEngine runs inside the full Chromium Linux process sandbox (`NSpid=3/1`, `NoNewPrivs=1`, `Seccomp=2`) with hardware GPU & WebGL 2.0 acceleration (verified with `gl.readPixels` into `Uint8Array` on Intel Lunar Lake Iris + Mesa 24.3.4 and Mesa shader disk cache enabled), live JIT-less WebAssembly via V8's pure-C++ DrumBrake interpreter (`qtwebengine/0622`–`0623`, verified with `wasm-smoke` in a sandboxed `QWebEngineView` and `181/272` `test/mjsunit/wasm` passes with zero DrumBrake/WasmGC capability traps), and the Widgets, Quick, and Qt WebView browser views render cleanly. Both the native QV4 JIT and V8 JIT stay disabled by design (`--jitless`), because Fil-C rejects executable mappings and generated machine code would bypass its checks; QML runs in the QV4 interpreter or as `qmlcachegen` C++ compiled with Fil-C. Expect bugs in configurations that have not been exercised yet. [Module status](docs/qt-module-status.md) · [Development checkpoint](docs/qt-port-resume.md)

The changelog records the December 15 checkpoint through Fil-C patch `0037`, `qtbase/0011`, and WebEngine patch `0624` (sandboxed GPU/WebGL + DrumBrake WebAssembly WebEngine, 4,971-test V8 sweep, `QThread::terminate()`, and 38/38 upstream Qt autotests), as well as the December 10 checkpoints through `0580` and earlier milestones back to the initial import. [Changelog](CHANGELOG.md)

## Contributing and support

- **Source and wikis** are available on [GitHub](https://github.com/Slighting4275/qt6-filc) or [GitLab](https://gitlab.com/exalted6165/qt6-filc). Browse the [GitHub wiki](https://github.com/Slighting4275/qt6-filc/wiki), [GitLab wiki](https://gitlab.com/exalted6165/qt6-filc/-/wikis/home), or [wiki source](docs/wiki/Home.md).
- **Build and test** with the [shared desktop build guide](#shared-qtbase-build) and check the [Qt module status](docs/qt-module-status.md).
- **Questions and alpha feedback** belong in [GitHub Discussions](https://github.com/Slighting4275/qt6-filc/discussions). Use Q&A for build questions and Show and tell for test results. File reproducible bugs in [GitHub Issues](https://github.com/Slighting4275/qt6-filc/issues/new/choose).
- **Send a patch** by forking either repository and opening a [GitHub pull request](https://github.com/Slighting4275/qt6-filc/compare) or [GitLab merge request](https://gitlab.com/exalted6165/qt6-filc/-/merge_requests/new) against `main`. See the [contribution guide](CONTRIBUTING.md) for reporting details and a starter smoke test.

## Get Fil-C

Use the x86-64 Linux `/opt/fil` binary distribution. This port was tested with Fil-C 0.687. Download and unpack the `optfil-*-linux-x86_64.tar.xz` archive. Run `sudo ./setup.sh` from the extracted directory to install the compiler and its runtime. [Fil-C releases](https://github.com/pizlonator/fil-c/releases) · [Official `/opt/fil` installation guide](https://fil-c.org/install_optfil)

Verify the installation with `/opt/fil/bin/fil++ --version`. Set `FILC_ROOT` if your toolchain is installed elsewhere. The shared desktop build also uses a Fil-C source checkout for dependency ports.

## Verified desktop support

The shared x86-64 Linux build runs Qt Widgets, QML, and Qt Quick on X11 and Wayland. Qt Quick rendered and animated a test scene through OpenGL ES 3.1 over EGL with Mesa `softpipe`. The staged build also passed SQLite, D-Bus, TLS, and PDF printing through CUPS checks.

The upstream `QProperty` suite recorded 75 passes and `QJSValue` recorded 185 passes and 157 skips (matching native Qt). Across Waves 1–4 of standalone upstream Qt 6.12.1 autotests, **38 of 38 (100%) suites passed cleanly (`25,875` assertions, `0` failures)** — 28/28 in `qtbase` (Core, Threads including `QThread::terminate()`, Containers, JSON/CBOR/XML, SQL, Network/SSL/TLS, Concurrent, GUI/QPainter, Widgets) and 10/10 across `qtwebsockets`, `qtwebchannel`, `qthttpserver` (HTTP/1.1, HTTPS/1.1 TLS, HTTP/2), `qtpositioning`, `qt5compat`, and `qtscxml`.

Separate smoke tests cover Qt 3D and Qt Quick 3D pixel readback, the Quick Effect Maker editor, Qt PDF, and selected network, multimedia, and input add-ons. [Runtime checks](docs/qt-module-status.md#runtime-checks)

## Default static build

| Piece | Version | Notes |
|---|---|---|
| qtbase | 6.12.1 | static; Core, Gui, Widgets, Network (OpenSSL 3), Sql (SQLite), DBus, Concurrent, Test, Xml; X11 (xcb), offscreen and minimal platforms |
| xcb-util, -image, -keysyms, -renderutil, -wm, -cursor | 0.4.x / 0.1.6 | needed by Qt's xcb platform plugin |
| libxkbcommon (+ x11) | 1.13.2 | keyboard handling |
| libdbus | 1.16.4 | client library only, for QtDBus (BlueZ, notifications) |

The default static profile disables OpenGL, Vulkan, Wayland, ICU, GLib, and PrintSupport.

## Requirements

- Set `QT_FILC_DEPS_PREFIX` to a prefix containing Fil-C builds of libX11, libxcb, FreeType, Fontconfig, HarfBuzz, libpng, libjpeg, and Expat, including headers and `pkg-config` files. Start with the dependency ports in the Fil-C source tree. [Upstream Fil-C repository](https://github.com/pizlonator/fil-c/)
- Install native Qt **6.12.1** for `moc`, `rcc`, and `uic`. The driver defaults to `QT_HOST_PATH=/usr`. Set it to your native Qt prefix if needed.
- Install CMake 3.24 or later, Ninja, Meson, `pkg-config`, and Git. The driver uses GNU build and archive utilities from the Fil-C distribution. The optional Mesa build uses upstream Python 3 and Mako generators.

## Build

```bash
mkdir -p build
"${FILC_ROOT:-/opt/fil}/bin/fil++" -std=c++20 -O2 scripts/build.cpp -o build/qt-filc

export QT_FILC_PREFIX="$PWD/build/qt-filc-prefix" # QtBase and its helper libraries
export QT_FILC_DEPS_PREFIX=/path/to/filc/deps
build/qt-filc fetch-sources                  # downloads and checks SHA256SUMS
build/qt-filc build-deps                     # xcb-util*, xkbcommon, libdbus
build/qt-filc prepare-qt                     # extract qtbase, apply patches/qtbase/*.patch
build/qt-filc configure-qt
cmake --build build/qt-build -j5 && cmake --install build/qt-build
```

Configure and build your own CMake application against the installed static QtBase. The example assumes your application sources are in `app/`.

```bash
build/qt-filc cmake -S app -B app/build -G Ninja \
  -DCMAKE_PREFIX_PATH="$QT_FILC_PREFIX/qt6" -DCMAKE_BUILD_TYPE=Release
cmake --build app/build
```

For the static profile, link the plugins your app uses with `qt_import_plugins(app INCLUDE Qt6::QXcbIntegrationPlugin Qt6::QSQLiteDriverPlugin)`. The [smoke program](smoke/) exercises Widgets, SQLite, D-Bus, and TLS.

## Shared QtBase build

The shared profile enables X11, Wayland client support, OpenGL ES through EGL, Qt PrintSupport with CUPS, ICU, and GLib. Run `fetch-sources`, `build-deps`, and `prepare-qt` from the build steps above. Set `FILC_SOURCE_DIR` to an upstream Fil-C checkout with the dependency ports. To create a checkout matching the tested toolchain, run the following commands.

```bash
export FILC_SOURCE_DIR="$HOME/src/fil-c"
git clone --branch v0.687 https://github.com/pizlonator/fil-c.git "$FILC_SOURCE_DIR"
```

Build the `filc/projeny` source-preparation tool with a native C and C++ toolchain, GNU Make, and libcurl development files. Then build the shared dependencies and QtBase.

```bash
(cd "$FILC_SOURCE_DIR" && sh build_projeny_yolo.sh)
build/qt-filc build-desktop-deps
build/qt-filc configure-desktop-qt
cmake --build build/qt-desktop-build -j5
cmake --install build/qt-desktop-build
```

The Qt driver uses Fil-C's Wayland 1.24.0 port, Wayland Protocols 1.45, and the Mesa port. It also builds a CUPS client for queues configured on a CUPS server. The default dependency and Qt install directories are `build/desktop-deps` and `build/qt-desktop-stage`. Override them with `QT_FILC_DESKTOP_DEPS_PREFIX` and `QT_FILC_DESKTOP_INSTALL_PREFIX`.

The smoke program uses the shared Qt stage by default. Set `QTBASE_BUILD_DIR` to the static Qt install prefix to exercise the static build.

```bash
build/qt-filc build-smoke
build/desktop-smoke/qt-filc-smoke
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

QT_FILC_DESKTOP_DEPS_PREFIX="$glx_prefix" QTBASE_BUILD_DIR="$qt_glx_build" \
  build/qt-filc test-glx --qt
```

Install Xvfb and `xvfb-run` on the host for these tests. On X11, `QT_XCB_GL_INTEGRATION=xcb_glx` selects the GLX plugin.

## Experimental Intel hardware OpenGL

The Mesa 24.3.4 Iris build rendered and read back pixels through Qt's XCB EGL and GLX plugins on Intel Lunar Lake (8086:64a0). Qt Quick also rendered and animated its regression scene through OpenGL ES 3.2 on the same GPU on X11 and Wayland.

Build the desktop dependencies first. Put a host `intel_clc` built from Mesa 24.3.4 on `PATH`. Mesa uses this tool to generate its embedded shaders at build time. The Iris driver and the target EGL, GLX, and GBM libraries are built with Fil-C. [Mesa 24.3.4 release and checksum](https://docs.mesa3d.org/relnotes/24.3.4.html)

```bash
build/qt-filc build-intel-mesa
iris_stage="$PWD/build/mesa-intel-24.3.4/iris-support/stage"
```

Run the Qt Quick regression built with `build/qt-filc test-declarative --quick` from a hardware-backed X11 session. Its final line reports the binding result, pixel check, and animation position. In the render log, check that `RENDERER` names the Intel GPU.

```bash
env -u LIBGL_ALWAYS_SOFTWARE -u GALLIUM_DRIVER -u QT_QUICK_BACKEND \
  LD_LIBRARY_PATH="$iris_stage/lib:$PWD/build/desktop-deps/lib" \
  QT_QPA_PLATFORM=xcb QT_XCB_GL_INTEGRATION=xcb_egl QSG_RHI_BACKEND=opengl QSG_INFO=1 \
  build/port-tests/declarative-cpp/tst_quickbehavior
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

QtQml's regular-expression tables are generated by a Fil-C C++ executable during the build. The Linux QtQml configuration can run with CMake's Python package discovery disabled. [Generator patch](patches/qtdeclarative/0002-generate-yarr-regex-tables-with-filc.patch)

Run the JavaScript, C++ binding, and QML object model regressions against the shared build trees.

```bash
QTBASE_BUILD_DIR="$PWD/build/qt-desktop-build" \
  QTDECLARATIVE_BUILD_DIR="$PWD/build/qtdeclarative-desktop-build" \
  build/qt-filc test-declarative
```

Add `--quick` to render and animate the C++ Qt Quick scene. Add `--aot` to run the upstream `funcWithParams.qml` test fixture and verify that `qmlcachegen` emits C++ for its binding and typed function. Add `--modules` to check Quick Widgets, Qt Quick Controls, Layouts, Shapes, Vector Image, Quick Test, QML networking, FolderListModel, and QtCore. Set `QTDECLARATIVE_SOURCE_DIR` to the Qt Declarative 6.12.1 source tree if it was extracted outside the default build directory. The test driver uses the installed shared Qt stage by default.

## Qt add-ons

Install shared QtBase and any prerequisite modules into the same `QT_FILC_DESKTOP_INSTALL_PREFIX`. The driver checks the source archive against `SHA256SUMS`, builds the add-on with Fil-C, and installs it into that prefix.

```bash
build/qt-filc build-addon qtsvg
build/qt-filc test-addon qtsvg
build/qt-filc build-addon qtwebsockets
build/qt-filc test-addon qtwebsockets
```

`build-addon` accepts Qt's CMake configuration options. Pass `--tools` for modules that need to build their own generator, such as Qt Remote Objects.

```bash
build/qt-filc build-addon qtremoteobjects --tools
build/qt-filc test-addon qtremoteobjects
build/qt-filc build-addon qtopcua --tools
build/qt-filc test-opcua-loopback
```

The Qt 3D and Qt Quick 3D render tests check scene pixels with Xvfb and Mesa softpipe. The Qt 3D test runs both its OpenGL renderer and its RHI renderer over OpenGL. Install Qt Shader Tools in the shared stage before building Qt 3D to enable its RHI renderer. Install Qt Declarative before building Qt Quick 3D.

```bash
build/qt-filc build-addon qt3d --tools
build/qt-filc test-qt3d-render
build/qt-filc build-addon qtquick3d --tools
build/qt-filc test-quick3d-render
```

After `build-intel-mesa`, pass `--iris` to either render test from a hardware-backed X11 session. The tests check the Mesa renderer name along with the scene pixels.

The Virtual Keyboard panel test uses Xvfb and Qt's upstream input panel fixtures. Install Qt Declarative with `Qt.labs.folderlistmodel` and Qt Quick Test, then build Qt Multimedia with the driver so the staged media libraries are on its runtime search path.

```bash
build/qt-filc build-addon qtvirtualkeyboard
build/qt-filc test-virtualkeyboard-panel
```

Build Qt Virtual Keyboard with `-DINPUT_vkb_handwriting=example-hwr` to exercise the open-source demonstration plugin. Run `build/qt-filc test-virtualkeyboard-handwriting` to check canceled and completed pen traces. The demonstration plugin generates sample characters for testing.

Run `build/qt-filc test-wayland-gl` against the shared graphics stage to test a nested Qt Quick Wayland compositor under Xvfb. A separate Qt Wayland OpenGL client renders a frame, and the parent checks its pixels. After `build-intel-mesa`, run `build/qt-filc test-wayland-gl --iris` from a hardware-backed X11 session to verify both legacy EGL and Linux DMA-BUF buffer import on Intel Iris.

QDoc uses LLVM and Clang from `FILC_SOURCE_DIR`. Set `LLVM_TABLEGEN` and `CLANG_TABLEGEN` if the matching host TableGen tools are outside that checkout's `build/bin`. Install Qt Declarative in the shared stage before building Qt Tools.

```bash
build/qt-filc build-qdoc-clang
build/qt-filc build-addon qttools --tools
build/qt-filc test-qdoc
```

Qt gRPC's generators use the Abseil 20260107.1 port from the Fil-C source checkout and patched Protobuf 36.1. Set `FILC_SOURCE_DIR` if the checkout is outside `~/src/fil-c`. Build the dependencies and install Qt Declarative in the shared Qt stage before building Qt gRPC.

```bash
build/qt-filc build-grpc-deps
build/qt-filc build-addon qtgrpc --tools
build/qt-filc test-grpc-codegen
```

The code generation test checks moved Protobuf messages, runs the Fil-C `protoc` and both Qt generators on a schema with options, then compiles and runs the generated Qt client.

`build-media-deps` stages FFmpeg and the PulseAudio client libraries from a compatible Fil-C source checkout. Set `FILC_SOURCE_DIR` if that checkout is outside `~/src/fil-c`. Build the desktop dependencies before running it. Qt Multimedia's add-on build detects the resulting libraries under `QT_FILC_MEDIA_DEPS_PREFIX`, which defaults to `build/qt-media-deps/stage`.

```bash
build/qt-filc build-media-deps
build/qt-filc build-addon qtmultimedia
build/qt-filc test-addon qtmultimedia
```

Build Flite before Qt Speech to enable local speech synthesis. The smoke test exercises the mock engine and checks for non-silent PCM when the Flite plugin is installed.

```bash
build/qt-filc build-flite
build/qt-filc build-addon qtspeech
build/qt-filc test-addon qtspeech
```

For the Speech Dispatcher plugin, install Autoconf, Automake, and Libtool. After building Flite and the media dependencies, build Speech Dispatcher and rebuild Qt Speech. The driver stages the Fil-C daemon, client, Flite module, and PulseAudio plugin under `build/qt-addons/speech-dispatcher-stage`. It checks the pinned Speech Dispatcher and Dotconf archives before building. [Speech Dispatcher 0.12.1](https://github.com/brailcom/speechd/releases/tag/0.12.1) · [Dotconf revision](https://github.com/williamh/dotconf/commit/7c3e0515c29efce45de6aae29befb2ab4396bd60)

```bash
build/qt-filc build-speech-dispatcher
build/qt-filc build-addon qtspeech
```

With the staged daemon running with the Flite output module and a working PulseAudio server or PipeWire PulseAudio socket, set `SPEECHD_ADDRESS` to the daemon's address and run `build/qt-filc test-addon qtspeech --speech-dispatcher`. The test requires a voice and observes the start and completion of an utterance.

## Qt PDF and experimental WebEngine

The experimental Qt PDF build verified JPEG pixel readback, document loading through Qt Widgets, and page counts through Qt Quick. `build/qt-filc prepare-webengine` verifies the pinned Qt WebEngine and Chromium archives, then extracts and patches them under `build/qtwebengine-source`. This source identifies itself as Qt 6.12.0 alpha. The PDF configuration uses `FEATURE_qtwebengine_build=OFF`, `QT_FILC_PDF=ON`, and `QT_FILC_PDF_USE_PLATFORM_ALLOCATOR=ON`. After installing Qt PDF in the shared Qt stage, run `build/qt-filc test-addon qtpdf` for the PDF smoke check. [Module status](docs/qt-module-status.md)

Run `build/qt-filc prepare-webengine --check` to verify that the full patch series applies to fresh sources. The driver reuses `build/.qtwebengine-prepare`, runs one preparation at a time, and clears the extracted source when the check finishes. Redirect its output to a log outside the scratch directory to keep the patch transcript.

With WebEngine patch `0624`, Fil-C Qt WebEngine selects the JavaScript interpreter at startup. Builds with WebAssembly and DrumBrake enabled also select the Wasm interpreter and disable V8's compiler-based Wasm coverage. Run `build/qt-filc test-addon qtwebengine --wasm` against those builds to check exports, imports, and linear memory with the default V8 flags and require the Linux renderer sandbox.

The experimental Linux Fil-C WebEngine configure accepts `-DFEATURE_webengine_webrtc=ON` and `-DQT_FILC_WEBENGINE_WEBGPU=ON`. The native WebRTC loopback passed ICE, DTLS, and SCTP payload transfer. With a WebRTC-enabled stage, `test-addon qtwebengine --webrtc` checks the browser echo with numeric ICE candidates. `--webrtc-mdns` checks the echo with `.local` candidates in a private Linux network namespace and uses `ip` from iproute2 plus `unshare` and `setpriv` from util-linux. Both checks require the renderer sandbox. The combined build graph generates Dawn's 15 native metadata files with Fil-C and has no Python interpreter actions for WebEngine Core or its resources.

The combined build passed `test-addon qtwebengine --webgpu` on Intel Lunar Lake with the Fil-C Vulkan loader, Mesa ANV, and Iris EGL. The smoke dispatches a WGSL compute shader, reads back `42`, and checks the renderer sandbox. Set `VK_DRIVER_FILES` to the Fil-C driver's ICD manifest and use `QT_FILC_VULKAN_PREFIX` if the Fil-C loader is installed outside `build/vulkan-deps`. The checkpoint records the EGL setup and exact test command. [Development checkpoint](docs/qt-port-resume.md#sandboxed-webgpu-compute-readback-through-patch-0638)

Run `test-addon qtwebengine --extensions` to check that an enabled Manifest V3 extension changes a local page and that disabling it removes the change on the next navigation. This smoke also requires the Linux renderer sandbox.

On Linux, the patched `src/gn` build compiles GN directly with Fil-C. Run these commands after preparing the WebEngine source.

```bash
cmake -S build/qtwebengine-source/src/gn -B build/qt-webengine-gn -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_COMPILER="${FILC_ROOT:-/opt/fil}/bin/filcc" \
  -DCMAKE_CXX_COMPILER="${FILC_ROOT:-/opt/fil}/bin/fil++"
cmake --build build/qt-webengine-gn --target Gn
```

Pass the absolute path to `build/qt-webengine-gn/Release/gn` as `-DGn_EXECUTABLE` when configuring WebEngine or Qt PDF. The Fil-C profiles build the Chromium, PartitionAlloc, and Perfetto header generators with Fil-C. During GN configuration, Fil-C tools discover WebEngine Core's `moc` inputs, read Chromium's version, calculate its build timestamp, size Ninja's action and link pools, and run `pkg-config` queries. Ninja uses a Fil-C wrapper for Linux executable and shared-library links, including optional linker maps and DWP debug packaging. Map compression uses the Fil-C toolchain's `gzip`. Point `-DQT_FILC_MOC_EXECUTABLE=/path/to/libexec/moc` at a Fil-C build of QtBase's `moc` to use it in the WebEngine GN actions. Linux Fil-C configuration skips Python discovery and rejects GN actions that still require the script interpreter. [Build tool verification](docs/qt-module-status.md#webengine-build-tools)

GN uses the Fil-C toolchain's `pkg-config` when it can load the system pkgconf search and filtering defaults. Target queries include the staged package search paths from CMake, including the Fil-C JPEG, NSS, and NSPR prefixes. Custom host and target `pkg-config` executables take priority.

The Qt WebEngine dependency build uses NSPR 4.41 and NSS 3.134. Put GYP on `PATH` or set `GYP` to its executable before building NSS. The NSPR build runs its atomic and arena tests. The NSS build checks SHA-256, AES-GCM, and TLS 1.3 version discovery, then creates and reopens a temporary SQLite certificate database.

```bash
build/qt-filc build-nspr
build/qt-filc build-nss
build/qt-filc test-nss
```

Chromium's `base` and PartitionAlloc libraries build with Fil-C. Standalone V8 and Oilpan probes cover sandbox reservation, stack markers on the current thread and a worker, and tracing two objects inside one arena. The patched Fil-C compiler and runtime also recover roots from bounded locals moved to GC storage and preserve live roots across `longjmp`. The V8 smoke test checks that explicitly registered tagged roots stay scoped to their owning `Stack`. [Stack-root experiments and regression commands](docs/qt-module-status.md#webengine-stack-root-experiment)

The opt-in stack-root integration has passed focused Oilpan collection tests. The V8 JavaScript heap still needs root integration. Qt WebView's C++ and Qt Quick libraries, QML plugin and WebEngine backend built with Fil-C. Its browser test renders a document under Xvfb through the staged Fil-C WebEngine. [Remaining module work](docs/qt-module-status.md#remaining-module-work)

Fresh WebEngine source preparation passed through patch `0545`. The Core and PDF profiles compiled Dawn's generated wire implementation and produced matching DevTools frontend resource packs. Focused checks exercised Mojo message serialization, extension API schemas, and the bundled WebUI resources. The shared WebUI lint replay passed all 34 TypeScript inputs using the Fil-C C++ tool. Blink's Web IDL database and bindings generator run as Fil-C C++, and on the full Web IDL database they write all 4,556 generated sources.

The Core build through patch `0545` compiled everything except V8's `embedded.o` and a `qt_api_features.h` include that only this build profile hits. `embedded.o` holds V8's builtins as machine code. Crashpad context capture, the seccomp syscall path and the V8 heap base use Fil-C replacements for their native assembly.

Patch `0546` builds V8's `mksnapshot` with Fil-C, including V8's compiler and assembler. Under `--jitless` it generates every builtin (ASM, CSA and Torque), and it passed all 15 regressions. Patch `0547` makes `mksnapshot` emit the CSA, Torque and bytecode-handler builtins as C++ for Fil-C to compile, with no unchecked native code. Of 1,706 emitted builtins, 1,688 translate completely; the rest are Wasm stack-switching builtins that jitless V8 does not run, plus one. With Fil-C patch `0024`, which fixes the compiler's `musttail` lowering, all 1,706 compile at `-O2`. Patch `0548` keeps Fil-C capabilities on callbacks, the isolate, atomic pointers and heap addresses that V8 passes as integers, so `mksnapshot` completes a full garbage collection and read-only promotion. Patch `0549` keeps Fil-C capabilities through `IdentityMap`, the snapshot serializer/deserializer, snapshot header helpers, and `EmbeddedFileWriter`, so Fil-C `mksnapshot` now runs to completion under `--jitless` and writes both `embedded-filc.S` and `snapshot-filc.cc` (exiting 0 with Fil-C patch `0001` in `libpizlo.so`). Patch `0550` adds Step 3: `FilcFrameInfo` magic/layout records, live-across-call tagged GC root spilling in the C++ emitter, `StackFrameIterator` shadow-frame walking in `frames.cc`, and capability-preserving exception unwinding, verified at `-O0` and `-O2` against the emitted `ReturnReceiver`. Patches `0551`–`0553` complete Step 5 by rewriting all 78 `ASM` builtins in C++ (`src/builtins/filc/filc-asm-builtins.cc`). Patch `0554` starts Step 6 by adding the master 2,137-entry `filc_builtin_table` (with `CPP` trampolines and all 91 / 91 `ASM` entries including Wasm), wiring `Execution::Invoke` -> `filc_v8_js_entry` / `filc_v8_js_run_microtasks`, wiring `Interpreter::filc_dispatch_table_`, and adding pure-C++ `.rodata` `.cc` emission to `EmbeddedFileWriter`, verified at `-O0` and `-O2` by `tests/webengine/v8-filc-builtin-table.cpp`. Full browser startup now depends on wiring the 1,706 emitted `.cc` builtins and `.cc` embedded blob into `v8/BUILD.gn` for stage-2 `mksnapshot` and `QtWebEngineCore`, V8 stack-root integration, and Chromium's remaining `absl::Mutex` users. [V8 builtins in Fil-C](docs/v8-filc-builtins.md) · [WebEngine checkpoint](docs/qt-port-resume.md)

### Clean combined WebEngine build

The combined profile built and installed from a fresh x86-64 Linux checkout through patch `0644`. The fresh installation passed all five sandboxed smokes, covering numeric and mDNS WebRTC, extensions, DrumBrake WebAssembly, and WebGPU compute readback of `42` on Intel Lunar Lake. [Clean rebuild results](docs/qt-port-resume.md#clean-rebuild-verification)

From a fresh checkout, `scripts/build-webengine.sh DEPENDENCY_SHA256SUMS` configures the combined WebRTC and WebGPU profile, builds and installs WebEngine into `build/stage`, and runs the five sandboxed feature smokes. Use `--configure-only` to build the generators and inspect both Ninja graphs before compiling Chromium. Build logs go to `build/webengine-logs`.

The build consumes installed Fil-C dependencies. Provide a SHA-256 manifest for those inputs, with paths relative to the manifest or absolute. `prepare-webengine` separately verifies the source archives against the repository's `SHA256SUMS`. The Mesa and Qt dependency prefixes must already be installed before running this recipe.

| Environment | Input |
| --- | --- |
| `FILC_ROOT`, `QT_FILC_RUNTIME_ROOT`, `QT_FILC_RUNTIME_HEADERS` | Fil-C SDK and its matching patched runtime and headers. The runtime needs the large-mapping teardown fix and the Linux namespace and seccomp support from the verified profile. The headers default to `include` under the runtime prefix. |
| `QT_FILC_V8_BUILTINS_CXX` | Fil++ compiler with Fil-C patch `0024` for V8 builtin tail calls. The recipe selects it for the 64 generated V8 builtin shards and the generated JavaScript call builtins. |
| `QTBASE_BUILD_DIR`, `QT_HOST_PATH`, `QT_FILC_MOC_EXECUTABLE` | Installed Fil-C QtBase and Qt Declarative dependencies, the matching host Qt tools, and the host `moc` executable. |
| `QT_FILC_GN`, `QT_FILC_GPERF` | Matching Qt GN and `gperf` executables. |
| `QT_FILC_DESKTOP_DEPS_PREFIX`, `QT_FILC_PREFIX`, `QT_FILC_DEPS_PREFIX` | Fil-C desktop dependencies and the SDK package prefixes used to resolve system libraries. |
| `QT_FILC_WEBENGINE_NSS_PREFIX`, `QT_FILC_WEBENGINE_NSPR_PREFIX` | Fil-C NSS and NSPR installation prefixes. |
| `QT_FILC_WEBENGINE_EGL_PREFIX`, `QT_FILC_VULKAN_PREFIX`, `VK_DRIVER_FILES` | The Fil-C EGL driver, Vulkan loader, and Vulkan ICD manifest for the WebGPU smoke. The verified hardware setup uses Iris and ANV on Intel Lunar Lake. |

The recipe audits the CMake and Chromium Ninja commands for Python interpreter actions. The WebRTC mDNS smoke needs a Linux user namespace with `ip`, `unshare`, and `setpriv` available. [Verified WebEngine profile](docs/qt-port-resume.md#sandboxed-webgpu-compute-readback-through-patch-0638)

## Vulkan loader

The Khronos Vulkan Loader builds with Fil-C using its C implementations for the loader entry points. The loader regression checks API version and extension enumeration in an isolated, driverless environment. An experimental Mesa 24.3.4 ANV build submitted a Vulkan buffer fill and read it back on Intel Lunar Lake (8086:64a0). Qt's `QVulkanInstance` enumerated the same GPU through the Fil-C loader.

```bash
build/qt-filc fetch-sources
build/qt-filc build-vulkan-loader
build/qt-filc test-vulkan
```

Build the desktop dependencies before the loader. Use `QT_FILC_VULKAN_PREFIX` to change the Vulkan install prefix.

To configure a separate QtBase build with Vulkan support, point CMake at the loader prefix.

```bash
vulkan_prefix="$PWD/build/vulkan-deps"
build/qt-filc configure-desktop-qt -B build/qt-vulkan-build -DFEATURE_vulkan=ON \
  -DCMAKE_FIND_ROOT_PATH="$vulkan_prefix" -DCMAKE_PREFIX_PATH="$vulkan_prefix"
```

The installed Fil-C runtime lacks `dl_iterate_phdr`. The experimental [Mesa Intel build-ID patch](patches/mesa/0003-read-intel-elf-build-id.patch) uses `dladdr` and ELF program headers from the named file to retrieve GNU build IDs for ANV and Iris. The lookup matched `readelf` for a Fil-C executable and shared library. The [Mesa red-black tree patch](patches/mesa/0004-preserve-rb-tree-parent-pointer.patch) preserves parent pointers used by the Intel shader compiler.

## Test QtCore

Build static QtBase, then run its upstream `QProperty` tests and the `QVersionNumber` and `QThread` regressions against the Fil-C build tree. The upstream `QProperty` suite uses private Qt symbols that the default shared build keeps hidden.

```bash
build/qt-filc test-core
```

## What had to change

Fil-C associates pointers with capabilities that identify the objects they can access. Storing only the numeric address can lose that capability, and accesses beyond an object's bounds are caught even on the same memory page. Fil-C supports a checked subset of inline assembly. The port uses portable alternatives for several Qt assembly paths. [Pointer capabilities](https://fil-c.org/invisicaps) · [Memory-safe inline assembly](https://fil-c.org/inlineasm)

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
- `QDateTime::Data` copies and swaps the pointer member `d` instead of the integer `ShortData` union member (`qtbase/0008`).
- `QtLinuxFutex::_q_futex` passes `&ts` as `const void *` instead of `quintptr` (`qtbase/0009`), and `QBasicMutex::d_ptr` uses `QBasicAtomicInteger<quintptr>` on Linux so kernel `futex(2)` never races Fil-C's atomic pointer boxing (`qtbase/0010`).
- `filc/0036` adds `FUTEX_WAKE_OP` / `FUTEX_WAKE_OP | FUTEX_PRIVATE_FLAG` support in `libpizlo.so` for `QSemaphore::release`.
- `filc/0037` remaps `user-glibc`'s `SIGCANCEL` (32) to host `SIGRTMAX` (64), `qtbase/0011` adds `pthread_testcancel()` to `qt_safe_poll` and `QEventDispatcherGlib::processEvents`, and `libgcc_s.so.6661 -> libpizlo.so` exposes Fil-C's built-in `_Unwind_ForcedUnwind` for `pthread_cancel` / `QThread::terminate()`.

**Inline assembly:**

- Qt's CPU feature detection reports the compile-time feature set (`qCompilerCpuFeatures`) in the Fil-C build.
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

- The default shared desktop profile uses Mesa software rendering over EGL. X11 software GLX and Intel hardware OpenGL (Iris) / Vulkan (ANV) have separate build profiles. Intel Vulkan hardware verification covers device enumeration and buffer readback on Lunar Lake.
- Fil-C runs QML through the QV4 interpreter or `qmlcachegen` C++. WebEngine runs JavaScript through Ignition. Builds with WebAssembly and DrumBrake enabled run Wasm through the Fil-C-compiled DrumBrake interpreter.
- Fil-C runtime checks add overhead. The default static QtBase build includes full debug information, which increases binary size.

## License

The QtBase library port uses `LGPL-3.0-only` where Qt offers that option. The patches preserve the upstream copyright and SPDX notices, including the license alternatives in those notices.

The Qt build tools `moc`, `uic`, and `rcc` retain their upstream open-source terms under `GPL-3.0-only WITH Qt-GPL-exception-1.0`. Third-party components keep their own licenses. [Qt 6.12 licensing](https://doc.qt.io/qt-6.12/licensing.html)

The repository includes the [LGPL 3.0 text](LICENSES/LGPL-3.0-only.txt), the [GPL 3.0 text](LICENSES/GPL-3.0-only.txt), and the [Qt GPL exception](LICENSES/Qt-GPL-exception-1.0.txt). The QtBase source archive contains Qt's full set of license texts.
