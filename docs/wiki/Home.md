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
- The upstream `QProperty` suite recorded 75 passes. The `QJSValue` suite recorded 185 passes and 157 skips, matching native Qt's results.

## Qt add-ons

- Qt 3D and Qt Quick 3D rendered scenes and checked pixel readback on Mesa `softpipe` and Intel Iris. [Qt add-on build and tests](https://github.com/Slighting4275/qt6-filc/blob/main/README.md#qt-add-ons)
- Qt gRPC's generated client made loopback calls over cleartext HTTP/2 and TLS. Other checks exercised multimedia decoding, local speech synthesis, and the Qt Virtual Keyboard input panel. [Module inventory](https://github.com/Slighting4275/qt6-filc/blob/main/docs/qt-module-status.md#runtime-checks)
- The experimental Qt PDF build verified JPEG pixel readback, loading a document in Qt Widgets, and reading a page count in Qt Quick. [Qt PDF build notes](https://github.com/Slighting4275/qt6-filc/blob/main/README.md#qt-pdf-and-experimental-webengine)

## WebEngine progress

Chromium's `base` and PartitionAlloc libraries build with Fil-C. Standalone V8 and Oilpan probes verified stack roots on the current thread and a worker. Fil-C regressions also recovered pointers from fixed-size locals moved to GC storage, and the V8 smoke test verified that explicitly registered tagged roots stay scoped to their owning `Stack`. Full WebEngine linking and browser startup remain unverified. [WebEngine stack-root experiment](https://github.com/Slighting4275/qt6-filc/blob/main/docs/qt-module-status.md#webengine-stack-root-experiment)

## Build and test

Use Fil-C 0.687, matching native Qt 6.12.1 build tools, and a Fil-C dependency prefix. Build shared QtBase first, then build Qt Declarative against the QtBase build tree and install both into the same prefix. [Fil-C setup](https://github.com/Slighting4275/qt6-filc/blob/main/README.md#get-fil-c) · [Qt Declarative build and regression tests](https://github.com/Slighting4275/qt6-filc/blob/main/README.md#qt-declarative-build)

## Current limits

The default desktop graphics profiles use Mesa software rendering. The Intel Vulkan hardware test covers device enumeration and buffer readback. JavaScript that runs at runtime uses the QV4 interpreter. The native QV4 JIT is disabled.

## Licensing

The QtBase library port uses `LGPL-3.0-only` where upstream offers it. `moc`, `uic`, and `rcc` retain `GPL-3.0-only WITH Qt-GPL-exception-1.0`. The patches preserve upstream SPDX notices. [License files](https://github.com/Slighting4275/qt6-filc/tree/main/LICENSES)
