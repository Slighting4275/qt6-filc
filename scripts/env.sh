# Fil-C toolchain environment, sourced by the build scripts.
#
#   FILC_ROOT            Fil-C installation (filcc, fil++, its libc and libc++)
#   QT_FILC_PREFIX       where the dependencies and Qt are installed
#   QT_FILC_DEPS_PREFIX  an existing Fil-C prefix with X11/xcb, freetype,
#                        fontconfig, harfbuzz, libpng, libjpeg and expat
export FILC_ROOT=${FILC_ROOT:-/opt/fil}
export QT_FILC_PREFIX=${QT_FILC_PREFIX:-/opt/qt6-filc}
export QT_FILC_DEPS_PREFIX=${QT_FILC_DEPS_PREFIX:-/opt/synthshorts-filc-gtk4}
export HV_PREFIX=$QT_FILC_PREFIX
export GTKP=$QT_FILC_DEPS_PREFIX
export CC=$FILC_ROOT/bin/filcc
export CXX=$FILC_ROOT/bin/fil++
export PKG_CONFIG_LIBDIR=$QT_FILC_PREFIX/lib/pkgconfig:$QT_FILC_PREFIX/share/pkgconfig:$QT_FILC_DEPS_PREFIX/lib/pkgconfig:$QT_FILC_DEPS_PREFIX/share/pkgconfig:$FILC_ROOT/lib/pkgconfig
export PKG_CONFIG_PATH=
export LDFLAGS="-Wl,-rpath,$QT_FILC_PREFIX/lib:$QT_FILC_DEPS_PREFIX/lib:$FILC_ROOT/lib -L$QT_FILC_PREFIX/lib -L$QT_FILC_DEPS_PREFIX/lib"
export CPPFLAGS="-I$QT_FILC_PREFIX/include"
export CFLAGS="-O2 -g"
export CXXFLAGS="-O2 -g"
export JOBS=${JOBS:-5}
