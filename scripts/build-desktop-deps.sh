#!/usr/bin/env bash
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
. "$root/scripts/env.sh"

filc_source=${FILC_SOURCE_DIR:-$HOME/src/fil-c}
prefix=${QT_FILC_DESKTOP_DEPS_PREFIX:-$root/build/desktop-deps}
export PKG_CONFIG_LIBDIR="$prefix/lib/pkgconfig:$prefix/share/pkgconfig:$PKG_CONFIG_LIBDIR"

fetch_cups() {
    local archive="$root/src/cups-2.4.20-source.tar.gz"
    local sha256=ab4d9cd7f3e58060091d2b24972223d6401675f11c49b65abf4f6ef31dea22ff
    if [ ! -f "$archive" ]; then
        curl -fL --retry 3 -o "$archive.part" \
            https://github.com/OpenPrinting/cups/releases/download/v2.4.20/cups-2.4.20-source.tar.gz
        printf '%s  %s\n' "$sha256" "$archive.part" | sha256sum -c
        mv "$archive.part" "$archive"
    fi
    printf '%s  %s\n' "$sha256" "$archive" | sha256sum -c
}

build_meson() {
    local source=$1
    local build=$2
    shift 2
    local setup_options=()
    if [ -f "$build/meson-private/coredata.dat" ]; then
        setup_options+=(--reconfigure)
    fi
    meson setup "${setup_options[@]}" "$build" "$source" \
        --prefix "$prefix" --libdir lib --buildtype release "$@"
    meson compile -C "$build" -j "$JOBS"
    meson install -C "$build" --no-rebuild
}

mkdir -p "$root/src" "$root/build"
build_meson "$filc_source/projects/wayland-1.24.0" "$root/build/wayland-build" \
    -Ddocumentation=false -Ddtd_validation=false -Dtests=false -Dicon_directory=/usr/share/icons

protocols_source="$root/build/wayland-protocols-source"
if [ ! -d "$protocols_source/wayland-protocols-1.45" ]; then
    mkdir -p "$protocols_source"
    tar -xf "$filc_source/pizlix/wayland-protocols-1.45.tar.xz" -C "$protocols_source"
fi
build_meson "$protocols_source/wayland-protocols-1.45" "$root/build/wayland-protocols-build" \
    -Dtests=false

fetch_cups
cups_source="$root/build/cups-2.4.20"
if [ ! -d "$cups_source" ]; then
    tar -xf "$root/src/cups-2.4.20-source.tar.gz" -C "$root/build"
fi
cups_patch="$root/patches/cups/0001-no-dnssd-local-queues.patch"
if ! patch --batch --reverse --dry-run -s -p1 -d "$cups_source" -i "$cups_patch"; then
    patch --batch --forward -p1 -d "$cups_source" -i "$cups_patch"
fi
cd "$cups_source"
./configure --prefix="$prefix" --libdir="$prefix/lib" --with-tls=openssl \
    --without-dnssd --disable-libusb --disable-pam --disable-gssapi
make -C cups -j "$JOBS"
make -C cups install-headers install-libs
