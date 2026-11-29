#!/bin/bash
# Configure a static Qt 6.12.1 qtbase build with Fil-C.
. "$(dirname "$0")/env.sh"
ROOT=$(cd "$(dirname "$0")/.." && pwd)
QS=$ROOT/build/qtbase-everywhere-src-6.12.1
QB=$ROOT/build/qt-build
mkdir -p "$QB"
cmake -S "$QS" -B "$QB" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$ROOT/scripts/filc-toolchain.cmake" \
  -DQT_HOST_PATH=/usr \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS="-g" -DCMAKE_CXX_FLAGS="-g" \
  -DCMAKE_INSTALL_PREFIX="$QT_FILC_PREFIX/qt6" \
  -DBUILD_SHARED_LIBS=OFF \
  -DQT_BUILD_EXAMPLES=OFF -DQT_BUILD_TESTS=OFF -DQT_BUILD_BENCHMARKS=OFF \
  -DQT_GENERATE_SBOM=OFF \
  -DINPUT_opengl=no -DFEATURE_opengl=OFF -DFEATURE_vulkan=OFF -DFEATURE_egl=OFF \
  -DFEATURE_wayland=OFF -DFEATURE_xcb=ON -DFEATURE_xcb_xlib=ON -DFEATURE_xlib=ON \
  -DFEATURE_xkbcommon=ON -DFEATURE_xkbcommon_x11=ON \
  -DFEATURE_fontconfig=ON -DFEATURE_freetype=ON -DFEATURE_system_freetype=ON \
  -DFEATURE_harfbuzz=ON -DFEATURE_system_harfbuzz=ON \
  -DFEATURE_system_pcre2=ON -DFEATURE_system_zlib=ON -DFEATURE_system_png=ON \
  -DFEATURE_system_jpeg=ON -DFEATURE_glib=OFF -DFEATURE_icu=OFF \
  -DFEATURE_dbus=ON -DFEATURE_dbus_linked=ON \
  -DFEATURE_openssl=ON -DFEATURE_openssl_linked=ON \
  -DFEATURE_sql=ON -DFEATURE_sql_sqlite=ON -DFEATURE_system_sqlite=OFF \
  -DFEATURE_sql_psql=OFF -DFEATURE_sql_mysql=OFF -DFEATURE_sql_odbc=OFF -DFEATURE_sql_ibase=OFF \
  -DFEATURE_printsupport=OFF -DFEATURE_concurrent=ON -DFEATURE_testlib=ON \
  -DFEATURE_libudev=OFF -DFEATURE_evdev=OFF -DFEATURE_libinput=OFF -DFEATURE_tslib=OFF \
  -DFEATURE_mtdev=OFF -DFEATURE_linuxfb=OFF -DFEATURE_vnc=OFF -DFEATURE_eglfs=OFF \
  -DFEATURE_journald=OFF -DFEATURE_backtrace=OFF -DFEATURE_gssapi=OFF \
  -DFEATURE_reduce_relocations=OFF -DFEATURE_version_tagging=OFF \
  -DFEATURE_valgrind=OFF -DFEATURE_intelcet=OFF -DFEATURE_stack_protector=OFF -DFEATURE_stack_clash_protection=OFF \
  "$@"
