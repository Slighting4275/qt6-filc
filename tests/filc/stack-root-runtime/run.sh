#!/bin/bash
set -euo pipefail
ulimit -c 0

test_dir=$(cd -- "$(dirname -- "$0")" && pwd)
project_dir=$(cd -- "$test_dir/../../.." && pwd)
filc_root=${FILC_ROOT:-/opt/fil}
baseline_cc="$filc_root/bin/filcc"
experiment_cc=${FILC_PROBE_CC:?Set FILC_PROBE_CC to the compiler built with the stack-root offsets patch}
runtime_lib=${FILC_RUNTIME_LIBDIR:?Set FILC_RUNTIME_LIBDIR to the directory containing the patched libpizlo.so}
runtime_include=${FILC_RUNTIME_INCLUDE:?Set FILC_RUNTIME_INCLUDE to the directory containing the patched stdfil.h}
loader="$filc_root/lib/ld-fil1-$(uname -m).so"
library_path="$runtime_lib:$filc_root/lib"

mkdir -p "$project_dir/build/port-tests"
out=$(mktemp -d "$project_dir/build/port-tests/stack-root-runtime.XXXXXXXX")
trap 'rm -r -- "$out"' EXIT

compile_fixture() {
    local compiler=$1 optimization=$2 output=$3
    "$compiler" "-$optimization" -isystem "$filc_root/include" -I "$runtime_include" \
        -mllvm -filc-probe-root-addresses -c "$test_dir/fixture.c" -o "$out/fixture.o"
    "$baseline_cc" -pthread -L"$runtime_lib" "$out/fixture.o" "$out/legacy.o" "$out/use.o" -o "$output"
}

expect_failure() {
    local executable=$1 diagnostic=$2
    shift 2
    local status=0
    (
        "$loader" --library-path "$library_path" "$executable" "$@" > "$out/failure.log" 2>&1
        exit "$?"
    ) 2>/dev/null || status=$?
    if [[ $status == 0 ]] || ! grep -Fq -- "$diagnostic" "$out/failure.log"; then
        printf '%s\n' "Unexpected exit $status for $executable $*" >&2
        sed -n '1,3p' "$out/failure.log" >&2
        exit 1
    fi
}

for optimization in O0 O2; do
    "$baseline_cc" "-$optimization" -c "$test_dir/legacy.c" -o "$out/legacy.o"
    "$baseline_cc" "-$optimization" -c "$test_dir/../stack-root-snapshot/use.c" -o "$out/use.o"

    if [[ -n ${FILC_PRE_MARKER_CC:-} ]]; then
        compile_fixture "$FILC_PRE_MARKER_CC" "$optimization" "$out/before-marker"
        expect_failure "$out/before-marker" 'mixed stack root mask 0, expected 3'
        printf '%s\n' "$optimization untagged control: both interior roots missed"
    fi

    compile_fixture "$experiment_cc" "$optimization" "$out/fixture"
    for ((run = 0; run < 20; ++run)); do
        "$loader" --library-path "$library_path" "$out/fixture" > "$out/result"
    done
    printf '%s: 20 passes. %s\n' "$optimization" "$(<"$out/result")"

    expect_failure "$out/fixture" 'cannot read 128 bytes when upper - ptr = 111' invalid-range
    expect_failure "$out/fixture" 'cannot write 16 bytes when upper - ptr = 8' invalid-output
    expect_failure "$out/fixture" 'cannot write 32 bytes when upper - ptr = 16' invalid-record-output
    expect_failure "$out/fixture" 'stack root output capacity overflows' overflow-record-output
    expect_failure "$out/fixture" 'cannot read arena pointer with null object' invalid-capability
    printf '%s\n' "$optimization: invalid arena range, output range, capacity, and capability rejected"
done
