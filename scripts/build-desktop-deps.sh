#!/usr/bin/env bash
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
. "$root/scripts/env.sh"

filc_source=${FILC_SOURCE_DIR:-$HOME/src/fil-c}
prefix=${QT_FILC_DESKTOP_DEPS_PREFIX:-$root/build/desktop-deps}
export PKG_CONFIG_LIBDIR="$prefix/lib/pkgconfig:$prefix/share/pkgconfig:$PKG_CONFIG_LIBDIR"
export LDFLAGS="-Wl,-rpath,$prefix/lib $LDFLAGS"

fetch_archive() {
    local archive="$root/src/$1"
    local url=$2
    local sha256=$3
    if [ ! -f "$archive" ]; then
        curl -fL --retry 3 -o "$archive.part" "$url"
        printf '%s  %s\n' "$sha256" "$archive.part" | sha256sum -c
        mv "$archive.part" "$archive"
    fi
    printf '%s  %s\n' "$sha256" "$archive" | sha256sum -c
}

apply_dependency_patch() {
    local source=$1
    local patch_file=$2
    if ! patch --batch --reverse --dry-run -s -p1 -d "$source" -i "$patch_file"; then
        patch --batch --forward -p1 -d "$source" -i "$patch_file"
    fi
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
        --prefix "$prefix" --libdir lib --buildtype release \
        "-Dc_link_args=$LDFLAGS" "-Dcpp_link_args=$LDFLAGS" "$@"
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

fetch_archive cups-2.4.20-source.tar.gz \
    https://github.com/OpenPrinting/cups/releases/download/v2.4.20/cups-2.4.20-source.tar.gz \
    ab4d9cd7f3e58060091d2b24972223d6401675f11c49b65abf4f6ef31dea22ff
cups_source="$root/build/cups-2.4.20"
if [ ! -d "$cups_source" ]; then
    tar -xf "$root/src/cups-2.4.20-source.tar.gz" -C "$root/build"
fi
apply_dependency_patch "$cups_source" "$root/patches/cups/0001-no-dnssd-local-queues.patch"
(
    cd "$cups_source"
    ./configure --prefix="$prefix" --libdir="$prefix/lib" --with-tls=openssl \
        --without-dnssd --disable-libusb --disable-pam --disable-gssapi
    make -C cups -j "$JOBS"
    make -C cups install-headers install-libs
)

fetch_archive libxshmfence-1.3.3.tar.xz \
    https://xorg.freedesktop.org/archive/individual/lib/libxshmfence-1.3.3.tar.xz \
    d4a4df096aba96fea02c029ee3a44e11a47eb7f7213c1a729be83e85ec3fde10
xshmfence_source="$root/build/libxshmfence-1.3.3"
if [ ! -d "$xshmfence_source" ]; then
    tar -xf "$root/src/libxshmfence-1.3.3.tar.xz" -C "$root/build"
fi
(
    cd "$xshmfence_source"
    ./configure --prefix="$prefix" --libdir="$prefix/lib"
    make -j "$JOBS"
    make install
)

mesa_port="$root/build/mesa-port"
if [ ! -f "$mesa_port/mesa/meson.build" ]; then
    mkdir -p "$mesa_port"
    cp "$filc_source/projects/mesa.projeny" "$mesa_port/mesa.projeny"
    "$filc_source/filc/projeny" setup "$mesa_port/mesa.projeny"
fi
apply_dependency_patch "$mesa_port/mesa" "$root/patches/mesa/0001-align-freelist-pointers.patch"
build_meson "$mesa_port/mesa" "$root/build/mesa-build" \
    -Dplatforms=x11,wayland -Dgallium-drivers=swrast -Dvulkan-drivers= \
    -Dllvm=disabled -Dlmsensors=disabled -Dvalgrind=disabled -Dlibunwind=disabled \
    -Dglx=disabled -Dglvnd=false -Dcpp_rtti=false -Dbuild-tests=false

if [[ ${QT_FILC_BUILD_GLX:-0} == 1 ]]; then
    apply_dependency_patch "$mesa_port/mesa" "$root/patches/mesa/0002-export-xlib-glx-filc-symbols.patch"
    (
        prefix=${QT_FILC_GLX_PREFIX:-$root/build/glx-deps}
        export LDFLAGS="-Wl,-rpath,$prefix/lib $LDFLAGS"
        build_meson "$mesa_port/mesa" "$root/build/mesa-glx-build" \
            -Dplatforms=x11 -Dgallium-drivers=swrast -Dvulkan-drivers= \
            -Dllvm=disabled -Dlmsensors=disabled -Dvalgrind=disabled -Dlibunwind=disabled \
            -Dglx=xlib -Degl=disabled -Dglvnd=false -Dcpp_rtti=false -Dbuild-tests=false
    )
fi
