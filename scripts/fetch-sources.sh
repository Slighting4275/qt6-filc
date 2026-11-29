#!/bin/bash
# Download the pinned source archives into src/ and verify them against SHA256SUMS.
ROOT=$(cd "$(dirname "$0")/.." && pwd)
mkdir -p "$ROOT/src"
cd "$ROOT/src" || exit 1
X=https://xorg.freedesktop.org/archive/individual/lib
URLS="https://download.qt.io/official_releases/qt/6.12/6.12.1/submodules/qtbase-everywhere-src-6.12.1.tar.xz
https://download.qt.io/official_releases/qt/6.12/6.12.1/submodules/qtdeclarative-everywhere-src-6.12.1.tar.xz
https://codeload.github.com/KhronosGroup/Vulkan-Headers/tar.gz/refs/tags/v1.4.363
https://codeload.github.com/KhronosGroup/Vulkan-Loader/tar.gz/refs/tags/v1.4.363
https://dbus.freedesktop.org/releases/dbus/dbus-1.16.4.tar.xz
https://github.com/xkbcommon/libxkbcommon/archive/refs/tags/xkbcommon-1.13.2.tar.gz
$X/xcb-util-0.4.1.tar.xz
$X/xcb-util-cursor-0.1.6.tar.xz
$X/xcb-util-image-0.4.1.tar.xz
$X/xcb-util-keysyms-0.4.1.tar.xz
$X/xcb-util-renderutil-0.3.10.tar.xz
$X/xcb-util-wm-0.4.2.tar.xz"
for url in $URLS; do
    name=$(basename "$url")
    case "$url" in
        */Vulkan-Headers/*) name="Vulkan-Headers-${name#v}.tar.gz" ;;
        */Vulkan-Loader/*) name="Vulkan-Loader-${name#v}.tar.gz" ;;
        */xkbcommon-1.13.2.tar.gz) name=libxkbcommon-xkbcommon-1.13.2.tar.gz ;;
    esac
    [ -f "$name" ] && continue
    echo "fetch $name"
    if command -v aria2c >/dev/null; then
        aria2c -q -x4 -o "$name" "$url" || exit 1
    else
        curl -fL --retry 3 -o "$name" "$url" || exit 1
    fi
done
sha256sum -c "$ROOT/SHA256SUMS" || { echo "checksum mismatch" >&2; exit 1; }
