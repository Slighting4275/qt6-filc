#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 1 || $# -gt 2 || ( $# == 2 && $2 != --configure-only ) ]]; then
    printf 'Usage: %s DEPENDENCY_SHA256SUMS [--configure-only]\n' "$0" >&2
    exit 2
fi

manifest=$(realpath -e -- "$1")
source_root=$(cd -- "$(dirname -- "$0")/.." && pwd -P)
cd "$source_root"

: "${FILC_ROOT:=/opt/fil}"
: "${QT_FILC_PREFIX:=/opt/qt6-filc}"
: "${QT_FILC_DEPS_PREFIX:=/opt/synthshorts-filc-gtk4}"
: "${QT_HOST_PATH:=/usr}"
: "${JOBS:=5}"
: "${QTBASE_BUILD_DIR:?Set QTBASE_BUILD_DIR to the installed Fil-C Qt dependencies}"
: "${QT_FILC_DESKTOP_DEPS_PREFIX:?Set QT_FILC_DESKTOP_DEPS_PREFIX to the Fil-C desktop dependencies}"
: "${QT_FILC_WEBENGINE_NSS_PREFIX:?Set QT_FILC_WEBENGINE_NSS_PREFIX to the Fil-C NSS prefix}"
: "${QT_FILC_WEBENGINE_NSPR_PREFIX:?Set QT_FILC_WEBENGINE_NSPR_PREFIX to the Fil-C NSPR prefix}"
: "${QT_FILC_RUNTIME_ROOT:?Set QT_FILC_RUNTIME_ROOT to the patched Fil-C runtime prefix}"
: "${QT_FILC_RUNTIME_HEADERS:=$QT_FILC_RUNTIME_ROOT/include}"
: "${QT_FILC_V8_BUILTINS_CXX:?Set QT_FILC_V8_BUILTINS_CXX to the Fil++ compiler with the musttail fix}"
: "${QT_FILC_GN:?Set QT_FILC_GN to the matching GN executable}"
: "${QT_FILC_GPERF:?Set QT_FILC_GPERF to the gperf executable}"
: "${QT_FILC_MOC_EXECUTABLE:?Set QT_FILC_MOC_EXECUTABLE to the matching host moc}"
if [[ ! $JOBS =~ ^[1-9][0-9]*$ ]]; then
    printf 'JOBS must be a positive integer.\n' >&2
    exit 2
fi
if [[ ${2:-} != --configure-only ]]; then
    : "${QT_FILC_WEBENGINE_EGL_PREFIX:?Set QT_FILC_WEBENGINE_EGL_PREFIX to the EGL driver prefix}"
    : "${QT_FILC_VULKAN_PREFIX:?Set QT_FILC_VULKAN_PREFIX to the Fil-C Vulkan loader prefix}"
    : "${VK_DRIVER_FILES:?Set VK_DRIVER_FILES to the Fil-C Vulkan ICD manifest}"
fi

output=$source_root/build/webengine
stage=$source_root/build/stage
logs=$source_root/build/webengine-logs
source_tree=$source_root/build/qtwebengine-source
gn_output=$output/src/core/Release/x86_64
driver=$source_root/build/qt-filc
test_toolchain=$source_root/build/webengine-test-toolchain
mkdir -p "$logs"
exec 9>"$source_root/build/.webengine-build.lock"
if ! flock -n 9; then
    printf 'A WebEngine build is already using %s\n' "$output" >&2
    exit 1
fi

run_logged() {
    local log=$1
    shift
    printf '%s\n' "$logs/$log.log"
    if "$@" >"$logs/$log.log" 2>&1; then
        return
    else
        local status=$?
        tail -25 "$logs/$log.log" >&2
        return "$status"
    fi
}

audit_ninja() {
    local log=$1
    shift
    run_logged "$log" ninja "$@"
    if rg -in -e '(^|[[:space:];&|])([[:graph:]]*/)?(python[0-9.]*|pypy[0-9.]*)([[:space:]]|$)' \
        -e '(^|[;&|][[:space:]]*)[^[:space:];&|]+[.]py([[:space:]]|$)' \
        "$logs/$log.log"; then
        printf 'Found a Python interpreter command in %s\n' "$logs/$log.log" >&2
        return 1
    fi
}

prepare_shard_rules() {
    local stock_cxx=$FILC_ROOT/bin/fil++
    cd "$gn_output"
    local shards=obj/v8/v8_filc_builtins.ninja
    local js_calls=obj/v8/v8_filc_js_call_builtins.ninja
    local shard_pattern='^build obj/v8/v8_filc_builtins/filc_builtins_shard_[0-9]{2}[.]o: cxx '
    local js_call_pattern='^build obj/v8/v8_filc_js_call_builtins/filc_js_call_builtins[.]o: cxx '
    local count
    count=$(rg -c "$shard_pattern" "$shards")
    [[ $count == 64 ]]
    count=$(rg -c "$js_call_pattern" "$js_calls")
    [[ $count == 1 ]]
    rg -qx 'subninja toolchain\.ninja' build.ninja
    rg -qx 'subninja obj/v8/v8_filc_builtins\.ninja' toolchain.ninja
    rg -qx 'subninja obj/v8/v8_filc_js_call_builtins\.ninja' toolchain.ninja
    for path in "$stock_cxx" "$QT_FILC_V8_BUILTINS_CXX" "$resources"; do
        if [[ $path =~ [^[:alnum:]/._+-] ]]; then
            printf 'Unsupported character in compiler path %s\n' "$path" >&2
            return 2
        fi
    done
    local compiler="$QT_FILC_V8_BUILTINS_CXX -resource-dir=$resources -nostdlibinc -isystem $FILC_ROOT/include"
    awk -v stock="$stock_cxx" -v replacement="$compiler" '
        /^rule / && copying { exit }
        /^rule cxx$/ { copying = 1; print "rule cxx_filc_v8_builtins"; next }
        copying && /^  command =/ {
            start = index($0, stock)
            if (!start) exit 1
            $0 = substr($0, 1, start - 1) replacement substr($0, start + length(stock))
            replaced = 1
        }
        copying { print }
        END { if (!replaced) exit 1 }
    ' toolchain.ninja > toolchain.filc-v8.ninja.tmp
    sed -e 's|^subninja obj/v8/v8_filc_builtins.ninja$|subninja obj/v8/v8_filc_builtins.filc-v8.ninja|' \
        -e 's|^subninja obj/v8/v8_filc_js_call_builtins.ninja$|subninja obj/v8/v8_filc_js_call_builtins.filc-v8.ninja|' \
        toolchain.ninja >> toolchain.filc-v8.ninja.tmp
    awk -v pattern="$shard_pattern" '$0 ~ pattern { sub(": cxx ", ": cxx_filc_v8_builtins ") } 1' \
        "$shards" > obj/v8/v8_filc_builtins.filc-v8.ninja.tmp
    awk -v pattern="$js_call_pattern" '$0 ~ pattern { sub(": cxx ", ": cxx_filc_v8_builtins ") } 1' \
        "$js_calls" > obj/v8/v8_filc_js_call_builtins.filc-v8.ninja.tmp
    sed 's|^subninja toolchain.ninja$|subninja toolchain.filc-v8.ninja|' build.ninja > build.filc-v8.ninja.tmp
    mv -- toolchain.filc-v8.ninja.tmp toolchain.filc-v8.ninja
    mv -- obj/v8/v8_filc_builtins.filc-v8.ninja.tmp obj/v8/v8_filc_builtins.filc-v8.ninja
    mv -- obj/v8/v8_filc_js_call_builtins.filc-v8.ninja.tmp obj/v8/v8_filc_js_call_builtins.filc-v8.ninja
    mv -- build.filc-v8.ninja.tmp build.filc-v8.ninja
}

check_toolchain() {
    local checks=$logs/toolchain
    mkdir -p "$checks" || return
    "$FILC_ROOT/bin/filcc" -std=c23 -I"$QT_FILC_RUNTIME_HEADERS" -L"$QT_FILC_RUNTIME_ROOT/lib" \
        tests/filc/namespace-worker-pause.c -o "$checks/namespace-worker-pause" || return
    "$FILC_ROOT/bin/filcc" -std=c23 -D_GNU_SOURCE -I"$QT_FILC_RUNTIME_HEADERS" -O2 tests/filc/large-mapping-lifetime.c \
        -o "$checks/large-mapping-lifetime" || return
    "$checks/large-mapping-lifetime" || return

    local -a flags=(-resource-dir="$resources" -nostdlibinc -isystem "$FILC_ROOT/include" -std=c++20 -O2)
    "$QT_FILC_V8_BUILTINS_CXX" "${flags[@]}" -DCALLEE_TU -c tests/filc/musttail-after-call.cc \
        -o "$checks/callee.o" || return
    "$QT_FILC_V8_BUILTINS_CXX" "${flags[@]}" -c tests/filc/musttail-after-call.cc \
        -o "$checks/caller.o" || return
    "$FILC_ROOT/bin/fil++" "$checks/caller.o" "$checks/callee.o" -o "$checks/musttail" || return
    "$checks/musttail"
}

export FILC_ROOT QTBASE_BUILD_DIR QT_FILC_PREFIX QT_FILC_DEPS_PREFIX QT_HOST_PATH QT_FILC_DESKTOP_DEPS_PREFIX
export QT_FILC_WEBENGINE_NSS_PREFIX QT_FILC_WEBENGINE_NSPR_PREFIX
export LD_LIBRARY_PATH="$QT_FILC_RUNTIME_ROOT/lib"
gperf_directory=$(dirname -- "$QT_FILC_GPERF")
export PATH="$gperf_directory:$PATH"
export NINJAFLAGS="-j$JOBS -f build.filc-v8.ninja"
ulimit -c 0

(cd -- "$(dirname -- "$manifest")" && run_logged inputs sha256sum --strict -c -- "$(basename -- "$manifest")")
git rev-parse HEAD > "$logs/revision.log"
sha256sum -- "$manifest" scripts/build-webengine.sh scripts/build.cpp > "$logs/recipe.sha256"
resources=$("$FILC_ROOT/bin/fil++" -print-resource-dir)
run_logged toolchain check_toolchain
run_logged driver "$FILC_ROOT/bin/fil++" -std=c++20 -O0 scripts/build.cpp -o "$driver"
if [[ ! -d $source_tree ]]; then
    run_logged source "$driver" prepare-webengine
fi

packages="$QTBASE_BUILD_DIR;$QT_FILC_WEBENGINE_NSS_PREFIX;$QT_FILC_WEBENGINE_NSPR_PREFIX"
dependency_libraries="$QT_FILC_RUNTIME_ROOT/lib;$QT_FILC_WEBENGINE_NSS_PREFIX/lib;$QT_FILC_WEBENGINE_NSPR_PREFIX/lib"
run_logged configure "$driver" cmake -S "$source_tree" -B "$output" -G Ninja \
    -DCMAKE_INSTALL_PREFIX="$stage" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_FIND_ROOT_PATH="$packages" -DCMAKE_PREFIX_PATH="$packages" \
    -DQT_FILC_RUNTIME_HEADERS="$QT_FILC_RUNTIME_HEADERS" \
    -DQT_FILC_RUNTIME_LIBRARY_DIR="$QT_FILC_RUNTIME_ROOT/lib" \
    -DQT_FILC_WEBENGINE_DEPENDENCY_LIBRARY_DIRS="$dependency_libraries" \
    -DCMAKE_C_FLAGS="-O2 -g -isystem $QT_FILC_DESKTOP_DEPS_PREFIX/include" \
    -DCMAKE_CXX_FLAGS="-g1 -isystem $QT_FILC_DESKTOP_DEPS_PREFIX/include" \
    -DGn_EXECUTABLE="$QT_FILC_GN" -DGPerf_EXECUTABLE="$QT_FILC_GPERF" \
    -DQT_FILC_MOC_EXECUTABLE="$QT_FILC_MOC_EXECUTABLE" -DCMAKE_DISABLE_FIND_PACKAGE_Python3=ON \
    -DBUILD_SHARED_LIBS=ON -DQT_BUILD_TESTS=OFF -DQT_BUILD_EXAMPLES=OFF \
    -DQT_BUILD_BENCHMARKS=OFF -DQT_GENERATE_SBOM=OFF \
    -DQT_FILC_WEBENGINE=ON -DFEATURE_qtpdf_build=OFF -DFEATURE_qtwebengine_build=ON \
    -DFEATURE_webengine_build_gn=OFF -DFEATURE_webengine_embedded_build=ON \
    -DFEATURE_webengine_printing_and_pdf=OFF -DFEATURE_webengine_webrtc=ON -DQT_FILC_WEBENGINE_WEBGPU=ON
audit_ninja cmake-commands -C "$output" -t commands all
# GN's response files can be older than a regenerated target toolchain.
rm -f -- "$gn_output/QtWebEngineCore_objects.rsp"
run_logged gn cmake --build "$output" --target runGn_core_Release_x86_64 --parallel "$JOBS"
if ! rg -qF -- "-I$QT_FILC_RUNTIME_HEADERS" "$output/src/core/target_toolchain/BUILD.gn"; then
    printf 'The GN target toolchain is missing its patched runtime header path.\n' >&2
    exit 1
fi
(prepare_shard_rules)
audit_ninja chromium-commands -C "$gn_output" -f build.filc-v8.ninja -t commands QtWebEngineCore qtwebengine_resources
if ! rg -qF -- "-I$QT_FILC_RUNTIME_HEADERS " "$logs/chromium-commands.log"; then
    printf 'The generated Chromium commands are missing the patched runtime headers.\n' >&2
    exit 1
fi
if rg -n '^(/usr/bin/false|false)[[:space:]]' "$logs/chromium-commands.log"; then
    printf 'The combined graph still needs a script interpreter action.\n' >&2
    exit 1
fi
rg -qx 'enable_webrtc=true' "$gn_output/args.gn"
rg -qx 'use_dawn=true' "$gn_output/args.gn"
builtin_commands=$(rg -Fc -- "$QT_FILC_V8_BUILTINS_CXX " "$logs/chromium-commands.log")
if [[ $builtin_commands != 65 ]]; then
    printf 'Expected the patched compiler on 65 builtin commands, found %s.\n' "$builtin_commands" >&2
    exit 1
fi
if [[ ${2:-} == --configure-only ]]; then
    printf 'Combined WebEngine configured. Both Ninja graphs passed the interpreter audit.\n'
    exit 0
fi

run_logged build cmake --build "$output" --parallel "$JOBS"
run_logged install cmake --install "$output"
mkdir -p "$test_toolchain"
ln -sfnT "$FILC_ROOT/bin" "$test_toolchain/bin"
ln -sfnT "$QT_FILC_RUNTIME_ROOT/lib" "$test_toolchain/lib"
export FILC_ROOT="$test_toolchain" QT_FILC_DESKTOP_INSTALL_PREFIX="$stage"
export QT_FILC_VULKAN_PREFIX VK_DRIVER_FILES
unset QTWEBENGINE_DISABLE_SANDBOX
for smoke in webrtc webrtc-mdns extensions wasm; do
    run_logged "$smoke" "$driver" test-addon qtwebengine --"$smoke"
done
run_logged webgpu env QT_FILC_DESKTOP_DEPS_PREFIX="$QT_FILC_WEBENGINE_EGL_PREFIX" \
    LIBGL_DRIVERS_PATH="$QT_FILC_WEBENGINE_EGL_PREFIX/lib/dri" \
    "$driver" test-addon qtwebengine --webgpu
printf 'All five sandboxed Qt WebEngine smokes passed.\n'
