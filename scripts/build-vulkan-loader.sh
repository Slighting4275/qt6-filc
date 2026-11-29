#!/usr/bin/env bash
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
. "$root/scripts/env.sh"
version=1.4.363
build="$root/build/vulkan-loader"
prefix=${QT_FILC_VULKAN_PREFIX:-$root/build/vulkan-deps}
export QT_FILC_DESKTOP_DEPS_PREFIX=${QT_FILC_DESKTOP_DEPS_PREFIX:-$root/build/desktop-deps}

mkdir -p "$build"
for project in Vulkan-Headers Vulkan-Loader; do
    source_dir="$project-$version"
    archive="$source_dir.tar.gz"
    awk -v archive="$archive" '$2 == archive { print }' "$root/SHA256SUMS" |
        (cd "$root/src" && sha256sum --check)
    if [[ ! -f "$build/$source_dir/CMakeLists.txt" ]]; then
        tar -xf "$root/src/$archive" -C "$build"
    fi
done

cmake -S "$build/Vulkan-Headers-$version" -B "$build/headers" -G Ninja \
    -DCMAKE_INSTALL_PREFIX="$prefix"
cmake --install "$build/headers"

cmake -S "$build/Vulkan-Loader-$version" -B "$build/loader" -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$root/scripts/filc-toolchain.cmake" \
    -DCMAKE_FIND_ROOT_PATH="$prefix;$QT_FILC_DESKTOP_DEPS_PREFIX" \
    -DCMAKE_PREFIX_PATH="$prefix;$QT_FILC_DESKTOP_DEPS_PREFIX" \
    -DCMAKE_INSTALL_PREFIX="$prefix" -DCMAKE_BUILD_TYPE=Release \
    -DUSE_GAS=OFF -DBUILD_TESTS=OFF
cmake --build "$build/loader" --parallel "$JOBS"
cmake --install "$build/loader"
