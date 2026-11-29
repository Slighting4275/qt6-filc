#!/usr/bin/env bash
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
. "$root/scripts/env.sh"
export QT_FILC_DESKTOP_DEPS_PREFIX=${QT_FILC_DESKTOP_DEPS_PREFIX:-$root/build/desktop-deps}
qtbase_build=${QTBASE_BUILD_DIR:-$root/build/qt-desktop-build}
install_prefix=${QT_FILC_DESKTOP_INSTALL_PREFIX:-$root/build/qt-desktop-stage}

cmake -S "$root/build/qtdeclarative-everywhere-src-6.12.1" \
    -B "$root/build/qtdeclarative-desktop-build" -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$root/scripts/filc-toolchain.cmake" \
    -DCMAKE_FIND_ROOT_PATH="$qtbase_build" -DCMAKE_PREFIX_PATH="$qtbase_build" \
    -DCMAKE_INSTALL_PREFIX="$install_prefix" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_FLAGS=-g1 -DCMAKE_CXX_FLAGS=-g1 \
    -DBUILD_SHARED_LIBS=ON -DQT_HOST_PATH=/usr \
    -DQT_BUILD_TESTS=OFF -DQT_BUILD_EXAMPLES=OFF -DQT_GENERATE_SBOM=OFF \
    -DFEATURE_qml_jit=OFF \
    "$@"
