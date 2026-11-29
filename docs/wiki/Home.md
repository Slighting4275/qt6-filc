# Qt 6 on Fil-C

This project provides the patches and scripts to build Qt 6.12.1 for x86-64 Linux with Fil-C. Start with the shared desktop build for Qt Widgets, QML, or Qt Quick applications. [GitHub build guide](https://github.com/Slighting4275/qt6-filc/blob/main/README.md#shared-qtbase-build) · [GitLab build guide](https://gitlab.com/exalted6165/qt6-filc/-/blob/main/README.md#shared-qtbase-build)

## Verified features

- Qt Widgets, QML, and Qt Quick run on X11 and Wayland. Qt Quick bindings, object models, and animations passed the rendering regression with Mesa `softpipe` and OpenGL ES 3.1 over EGL.
- The shared build passed a SQLite query, a D-Bus connection, and a local TLS handshake. Qt PrintSupport generated a PDF and submitted a PDF job to an isolated CUPS server.
- The upstream `QProperty` suite recorded 75 passes. The `QJSValue` suite recorded 185 passes and 157 skips, matching native Qt's results.

## Build and test

Use matching native Qt 6.12.1 build tools and a Fil-C dependency prefix. Build shared QtBase first, then build Qt Declarative against the QtBase build tree and install both into the same prefix. [Qt Declarative build and regression tests](https://gitlab.com/exalted6165/qt6-filc/-/blob/main/README.md#qt-declarative-build)

## Current limits

The graphics configuration uses Mesa software rendering. GPU acceleration, GLX, and Vulkan remain unfinished. QML and JavaScript use the QV4 interpreter.

## Licensing

The QtBase library port uses `LGPL-3.0-only` where upstream offers it. `moc`, `uic`, and `rcc` retain `GPL-3.0-only WITH Qt-GPL-exception-1.0`. The patches preserve upstream SPDX notices. [License files](https://gitlab.com/exalted6165/qt6-filc/-/tree/main/LICENSES)
