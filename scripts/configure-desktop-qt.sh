#!/usr/bin/env bash
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
export QT_FILC_DESKTOP_DEPS_PREFIX=${QT_FILC_DESKTOP_DEPS_PREFIX:-$root/build/desktop-deps}
install_prefix=${QT_FILC_DESKTOP_INSTALL_PREFIX:-$root/build/qt-desktop-stage}

exec "$root/scripts/configure-qt.sh" \
    -B "$root/build/qt-desktop-build" \
    -DCMAKE_INSTALL_PREFIX="$install_prefix" \
    -DCMAKE_C_FLAGS=-g1 -DCMAKE_CXX_FLAGS=-g1 \
    -DBUILD_SHARED_LIBS=ON \
    -DFEATURE_wayland=ON -DFEATURE_printsupport=ON -DFEATURE_cups=ON \
    -DFEATURE_glib=ON -DFEATURE_icu=ON \
    -DINPUT_opengl=es2 -DFEATURE_opengl=ON -DFEATURE_egl=ON \
    "$@"
