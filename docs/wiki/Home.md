# Qt 6 on Fil-C

This project provides the patches and scripts to build Qt 6.12.1 for x86-64 Linux with Fil-C. Start with the shared desktop build for Qt Widgets, QML, or Qt Quick applications. [Shared desktop build guide](https://github.com/Slighting4275/qt6-filc/blob/main/README.md#shared-qtbase-build)

## Verified features

- Qt Widgets, QML, and Qt Quick run on X11 and Wayland. The Qt Quick regression renders and animates a scene written in C++ and compiled with `fil++`. The QML regression separately exercises bindings and object models.
- The separate X11 software GLX profile passed desktop OpenGL pixel readback through the Qt XCB GLX plugin. [GLX build and tests](https://github.com/Slighting4275/qt6-filc/blob/main/README.md#x11-software-glx)
- The experimental Fil-C Mesa Iris build passed hardware pixel readback through Qt's XCB EGL and GLX plugins on Lunar Lake. Qt Quick rendered and animated a scene through OpenGL ES 3.2 on X11 and Wayland. [Intel hardware OpenGL build and test](https://github.com/Slighting4275/qt6-filc/blob/main/README.md#experimental-intel-hardware-opengl)
- `qmlcachegen` generated C++ for a QML binding and a typed function. The binding updated correctly in the Fil-C application. [Qt Declarative build and tests](https://github.com/Slighting4275/qt6-filc/blob/main/README.md#qt-declarative-build)
- The Fil-C Vulkan loader reported Vulkan 1.4 and enumerated instance extensions. [Vulkan loader build and test](https://github.com/Slighting4275/qt6-filc/blob/main/README.md#vulkan-loader)
- An experimental Fil-C Mesa ANV build submitted a buffer fill and read it back on Intel Lunar Lake. Qt enumerated that GPU through the Fil-C loader.
- The shared build passed a SQLite query, a D-Bus connection, and a local TLS handshake. Qt PrintSupport generated a PDF and submitted a PDF job to an isolated CUPS server.
- The upstream `QProperty` suite recorded 75 passes. The `QJSValue` suite recorded 185 passes and 157 skips, matching native Qt's results.

## Build and test

Use matching native Qt 6.12.1 build tools and a Fil-C dependency prefix. Build shared QtBase first, then build Qt Declarative against the QtBase build tree and install both into the same prefix. [Qt Declarative build and regression tests](https://github.com/Slighting4275/qt6-filc/blob/main/README.md#qt-declarative-build)

## Current limits

The default desktop graphics profiles use Mesa software rendering. The Intel Vulkan hardware test covers device enumeration and buffer readback. JavaScript that runs at runtime uses the QV4 interpreter. The native QV4 JIT is disabled.

## Licensing

The QtBase library port uses `LGPL-3.0-only` where upstream offers it. `moc`, `uic`, and `rcc` retain `GPL-3.0-only WITH Qt-GPL-exception-1.0`. The patches preserve upstream SPDX notices. [License files](https://github.com/Slighting4275/qt6-filc/tree/main/LICENSES)
