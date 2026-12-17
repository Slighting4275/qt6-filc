# Qt 6 on Fil-C

This project provides the patches and scripts to build Qt 6.12.1 for x86-64 Linux with Fil-C. The entire port is in **alpha**. Expect bugs, including in configurations that have passed smoke tests.

## Contributing and support

- **GitHub** has the [repository](https://github.com/Slighting4275/qt6-filc), [wiki](https://github.com/Slighting4275/qt6-filc/wiki), [shared desktop build guide](https://github.com/Slighting4275/qt6-filc/blob/main/README.md#shared-qtbase-build), [module status](https://github.com/Slighting4275/qt6-filc/blob/main/docs/qt-module-status.md), and [contribution guide](https://github.com/Slighting4275/qt6-filc/blob/main/CONTRIBUTING.md).
- **GitLab** has the [repository](https://gitlab.com/exalted6165/qt6-filc), [wiki](https://gitlab.com/exalted6165/qt6-filc/-/wikis/home), [shared desktop build guide](https://gitlab.com/exalted6165/qt6-filc/-/blob/main/README.md#shared-qtbase-build), [module status](https://gitlab.com/exalted6165/qt6-filc/-/blob/main/docs/qt-module-status.md), and [contribution guide](https://gitlab.com/exalted6165/qt6-filc/-/blob/main/CONTRIBUTING.md).
- Ask build questions in [Q&A](https://github.com/Slighting4275/qt6-filc/discussions/categories/q-a) and share alpha test results in [Show and tell](https://github.com/Slighting4275/qt6-filc/discussions/categories/show-and-tell). File reproducible bugs in [GitHub Issues](https://github.com/Slighting4275/qt6-filc/issues/new/choose).
- Fork either repository to send a patch against `main` through a [GitHub pull request](https://github.com/Slighting4275/qt6-filc/compare) or [GitLab merge request](https://gitlab.com/exalted6165/qt6-filc/-/merge_requests/new).

## Verified features

- Qt Widgets, QML, and Qt Quick run on X11 and Wayland. The C++ regressions exercise property bindings, the QML object model, and Qt Quick rendering and animation with Mesa `softpipe` over EGL.
- The separate X11 software GLX profile passed desktop OpenGL pixel readback through the Qt XCB GLX plugin. [GLX build and tests](https://github.com/Slighting4275/qt6-filc/blob/main/README.md#x11-software-glx)
- The experimental Fil-C Mesa Iris build passed hardware pixel readback through Qt's XCB EGL and GLX plugins on Lunar Lake. Qt Quick rendered and animated a scene through OpenGL ES 3.2 on X11 and Wayland. [Intel hardware OpenGL build and test](https://github.com/Slighting4275/qt6-filc/blob/main/README.md#experimental-intel-hardware-opengl)
- `qmlcachegen` generated C++ for a binding and typed function in an upstream Qt fixture. The Fil-C application verified both results. [Qt Declarative build and tests](https://github.com/Slighting4275/qt6-filc/blob/main/README.md#qt-declarative-build)
- The Fil-C Vulkan loader reported Vulkan 1.4 and enumerated instance extensions. [Vulkan loader build and test](https://github.com/Slighting4275/qt6-filc/blob/main/README.md#vulkan-loader)
- An experimental Fil-C Mesa ANV build submitted a buffer fill and read it back on Intel Lunar Lake. Qt enumerated that GPU through the Fil-C loader.
- The shared build passed a SQLite query, a D-Bus connection, and a local TLS handshake. Qt PrintSupport generated a PDF and submitted a PDF job to an isolated CUPS server.
- The upstream `QProperty` suite recorded 75 passes and `QJSValue` recorded 185 passes and 157 skips (matching native Qt). Across standalone upstream Qt 6.12.1 autotests, **38 of 38 (100%) suites passed cleanly (`25,875` assertions, `0` failures, `0` Fil-C traps)** across `qtbase` (Core, Threads including `QThread::terminate()`, JSON/CBOR/XML, SQL, Network/SSL/TLS, Concurrent, GUI/QPainter, Widgets) and 6 addon modules (`qtwebsockets`, `qtwebchannel`, `qthttpserver` [HTTP/1.1, HTTPS/1.1 TLS, HTTP/2], `qtpositioning`, `qt5compat`, `qtscxml`).

## Qt add-ons

- Qt 3D and Qt Quick 3D rendered scenes and checked pixel readback on Mesa `softpipe` and Intel Iris. [Qt add-on build and tests](https://github.com/Slighting4275/qt6-filc/blob/main/README.md#qt-add-ons)
- Qt gRPC's generated client made loopback calls over cleartext HTTP/2 and TLS. Other checks exercised multimedia decoding, local speech synthesis, and the Qt Virtual Keyboard input panel. [Module inventory](https://github.com/Slighting4275/qt6-filc/blob/main/docs/qt-module-status.md#runtime-checks)
- The experimental Qt PDF build verified JPEG pixel readback, loading a document in Qt Widgets, and reading a page count in Qt Quick. [Qt PDF build notes](https://github.com/Slighting4275/qt6-filc/blob/main/README.md#qt-pdf-and-experimental-webengine)

## WebEngine progress

`libQt6WebEngineCore.so.6.12.1` (2.4 GB), Qt WebEngine Widgets, Qt WebEngine Quick, and Qt WebView all build and run with Fil-C using Fil-C-compiled C++ V8 builtins (`--jitless`, zero executable JIT, zero assembly builtins).

- **Full Chromium Linux process sandbox:** `page-smoke --require-sandbox` passes 3/3 consecutive runs (`NSpid=3/1 NoNewPrivs=1 Seccomp=2 filters=1/0`), completing all 33 JS/DOM/fetch/navigation checks inside the sandboxed renderer (`filc/0025`–`0034`, `qtwebengine/0608`–`0614`).
- **Hardware GPU & WebGL 2.0:** `webgl-smoke` passes on Intel Lunar Lake Iris (Mesa 24.3.4) with both the full Chromium sandbox and Mesa shader disk cache enabled, including `gl.readPixels` into a JS `Uint8Array` (`rgba=64,128,191,255`, `filc/0035`, `qtwebengine/0615`–`0619`).
- **Upstream V8 14.0.365 verification:** Post-`0621` `d8` passed **4,971 upstream V8 tests** across `es6`–`es9`, `harmony`, `shared-memory` (`853/863` executed PASS = 98.8%, `0` timeouts), `test/intl` (`291/301` PASS), `protector-cell` (`84/84`), `ignition` (`12/12`), `async-hooks` (`8/8`), `decorators` (`1/1`), `temporal`, `bugs`, and `regress` (`2,559/2,594` non-Wasm/non-asm JS executed PASS = 98.7%) with **zero production V8 capability traps**. [Development checkpoint](https://github.com/Slighting4275/qt6-filc/blob/main/docs/qt-port-resume.md)
- **DrumBrake WebAssembly interpreter (`qtwebengine/0622`–`0624`)** starts automatically in Fil-C builds of `QtWebEngineCore` with WebAssembly and DrumBrake enabled. Run `test-addon qtwebengine --wasm` to verify arithmetic, JavaScript calls from WebAssembly, memory readback, and the renderer sandbox in a `QWebEngineView`. The standalone interpreter checkpoint passed **181 of 272** upstream V8 `test/mjsunit/wasm` tests with zero DrumBrake or WasmGC capability traps.
- The combined WebRTC and WebGPU build passed the sandboxed WebRTC data-channel echo with numeric ICE and mDNS candidates. The extension smoke verified that a Manifest V3 content script changes a loopback page only while the extension is enabled. [Tests and results](https://github.com/Slighting4275/qt6-filc/blob/main/docs/qt-port-resume.md#sandboxed-webgpu-compute-readback-through-patch-0638)
- WebGPU dispatched a WGSL compute shader and read back `42` on Intel Lunar Lake using the Fil-C Vulkan loader, Mesa ANV, and Iris EGL. The smoke verified the renderer sandbox on X11 and offscreen. [WebGPU setup and test](https://github.com/Slighting4275/qt6-filc/blob/main/README.md#qt-pdf-and-experimental-webengine)
- A fresh x86-64 Linux checkout built and installed WebEngine through patch `0644` using checksum-verified dependency prefixes. The fresh installation passed all five sandboxed smokes. The CMake and Chromium command audits found zero Python interpreter actions. [Clean build instructions](https://github.com/Slighting4275/qt6-filc/blob/main/README.md#clean-combined-webengine-build) · [Verification results](https://github.com/Slighting4275/qt6-filc/blob/main/docs/qt-port-resume.md#clean-rebuild-verification)

## Build and test

Use Fil-C 0.687, matching native Qt 6.12.1 build tools, and a Fil-C dependency prefix. Build shared QtBase first, then build Qt Declarative against the QtBase build tree and install both into the same prefix. [Fil-C setup](https://github.com/Slighting4275/qt6-filc/blob/main/README.md#get-fil-c) · [Qt Declarative build and regression tests](https://github.com/Slighting4275/qt6-filc/blob/main/README.md#qt-declarative-build)

## Current limits

The default desktop graphics profiles use Mesa software rendering. Intel Iris hardware OpenGL/WebGL and ANV Vulkan have separate build profiles. WebGPU shared mappings require a fully reserved V8 sandbox in this port. QML runs through the QV4 interpreter or ahead-of-time compiled C++. WebEngine runs JavaScript through Ignition. Builds with WebAssembly and DrumBrake enabled run Wasm through DrumBrake.

## Licensing

The QtBase library port uses `LGPL-3.0-only` where upstream offers it. `moc`, `uic`, and `rcc` retain `GPL-3.0-only WITH Qt-GPL-exception-1.0`. The patches preserve upstream SPDX notices. [License files](https://github.com/Slighting4275/qt6-filc/tree/main/LICENSES)
