#!/bin/bash
# Build Qt's missing X11 and D-Bus dependencies with Fil-C into $HV_PREFIX.
# Each package is skipped once its .done marker exists.
. "$(dirname "$0")/env.sh"
SRC=$(cd "$(dirname "$0")/.." && pwd)/src
B=$(cd "$(dirname "$0")/.." && pwd)/build
mkdir -p "$B" "$HV_PREFIX"
set -e

# Fil-C exports C functions as pizlonated_<name>. Linker version scripts and
# libtool export filters that list plain names must also list the Fil-C names.

for p in xcb-util-0.4.1 xcb-util-renderutil-0.3.10 xcb-util-image-0.4.1 xcb-util-keysyms-0.4.1 \
         xcb-util-wm-0.4.2 xcb-util-cursor-0.1.6; do
  [ -f "$HV_PREFIX/.done-$p" ] && continue
  echo "=== $p"; rm -rf "$B/$p"; tar -C "$B" -xf "$SRC/$p.tar.xz"; cd "$B/$p"
  [ -f cursor/Makefile.in ] && sed -i "s/ -export-symbols-regex .^xcb_cursor_.//" cursor/Makefile.in
  NM=/opt/fil/bin/nm ./configure --prefix="$HV_PREFIX" --disable-static >/dev/null
  nice -n 19 make -j"$JOBS" >/dev/null; make install >/dev/null; touch "$HV_PREFIX/.done-$p"
done

p=libxkbcommon-xkbcommon-1.13.2
if [ ! -f "$HV_PREFIX/.done-$p" ]; then
  echo "=== $p"; rm -rf "$B/$p"; tar -C "$B" -xf "$SRC/$p.tar.gz"; cd "$B/$p"
  sed -i -E 's/^([[:space:]]*)(xkb_[A-Za-z0-9_]+;)/\1pizlonated_\2/' ./*.map
  meson setup _b --prefix="$HV_PREFIX" --libdir=lib -Denable-wayland=false -Denable-docs=false -Denable-tools=false \
    -Denable-xkbregistry=false -Denable-bash-completion=false -Dxkb-config-root=/usr/share/X11/xkb \
    -Dx-locale-root=/usr/share/X11/locale >/dev/null
  # The test programs rely on __start_/__stop_ section symbols; build the libraries only.
  nice -n 19 ninja -C _b -j"$JOBS" libxkbcommon.so.0.13.2 libxkbcommon-x11.so.0.13.2 >/dev/null
  meson install -C _b --no-rebuild >/dev/null; touch "$HV_PREFIX/.done-$p"
fi

p=dbus-1.16.4
if [ ! -f "$HV_PREFIX/.done-$p" ]; then
  echo "=== $p"; rm -rf "$B/$p"; tar -C "$B" -xf "$SRC/$p.tar.xz"; cd "$B/$p"
  sed -i -E 's/^([[:space:]]*)(_?dbus_\*;)/\1\2 pizlonated_\2/' dbus/Version.in
  # -fvisibility=hidden hides the pizlonated_ symbols; the version script controls exports instead.
  sed -i "s/^if cc.has_argument('-fvisibility=hidden') and not platform_windows/if false/" meson.build
  meson setup _b --prefix="$HV_PREFIX" --libdir=lib -Dsystemd=disabled -Dselinux=disabled -Dapparmor=disabled \
    -Dlibaudit=disabled -Dx11_autolaunch=disabled -Dmodular_tests=disabled -Ddoxygen_docs=disabled \
    -Dxml_docs=disabled -Dducktype_docs=disabled -Dqt_help=disabled -Dmessage_bus=false -Dtools=false \
    -Dinotify=disabled -Dkqueue=disabled -Dlaunchd=disabled -Dinstalled_tests=false \
    -Dsystem_socket=/run/dbus/system_bus_socket >/dev/null
  nice -n 19 ninja -C _b -j"$JOBS" >/dev/null; ninja -C _b install >/dev/null; touch "$HV_PREFIX/.done-$p"
fi
echo ALL-DEPS-OK
