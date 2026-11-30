#!/bin/bash
set -euo pipefail
ulimit -c 0

test_dir=$(cd -- "$(dirname -- "$0")" && pwd)
project_dir=$(cd -- "$test_dir/../../.." && pwd)
filc_root=${FILC_ROOT:-/opt/fil}
stock_cc="$filc_root/bin/filcc"
compiler=${FILC_PROBE_CC:?Set FILC_PROBE_CC to the compiler that records copied roots}
runtime_lib=${FILC_RUNTIME_LIBDIR:?Set FILC_RUNTIME_LIBDIR to the directory containing the patched libpizlo.so}
runtime_include=${FILC_RUNTIME_INCLUDE:?Set FILC_RUNTIME_INCLUDE to the directory containing the patched stdfil.h}
loader="$filc_root/lib/ld-fil1-$(uname -m).so"
library_path="$runtime_lib:$filc_root/lib"

mkdir -p "$project_dir/build/port-tests"
out=$(mktemp -d "$project_dir/build/port-tests/stack-root-copies.XXXXXXXX")
trap 'rm -r -- "$out"' EXIT

"$stock_cc" -I "$runtime_include" -O2 -c "$test_dir/fixture.c" -o "$out/fixture.o"

build_copy() {
    local cc=$1 optimization=$2 output=$3
    "$cc" "-$optimization" -isystem "$filc_root/include" -mllvm -filc-probe-root-addresses \
        -c "$test_dir/copy.c" -o "$out/copy.o"
    "$stock_cc" -L"$runtime_lib" "$out/fixture.o" "$out/copy.o" -o "$output"
}

check_result() {
    local executable=$1 scenario=$2 expected_mask=$3 expected_observed=${4:-$3}
    local status=0 result expected_status=0
    if [[ "$expected_observed" != "$expected_mask" ]]; then
        expected_status=1
    fi
    result=$("$loader" --library-path "$library_path" "$executable" "$scenario") || status=$?
    if [[ "$status" != "$expected_status" ||
          "$result" != "$scenario root mask $expected_observed, expected $expected_mask" ]]; then
        printf '%s\n' "Unexpected $scenario exit $status: $result" >&2
        exit 1
    fi
}

if [[ -n ${FILC_BEFORE_COPIES_CC:-} ]]; then
    build_copy "$FILC_BEFORE_COPIES_CC" O0 "$out/before-O0"
    check_result "$out/before-O0" single 1 0
    check_result "$out/before-O0" pair 3 0
    check_result "$out/before-O0" overlap 3 0
    check_result "$out/before-O0" integer 0
    check_result "$out/before-O0" partial 0
    build_copy "$FILC_BEFORE_COPIES_CC" O2 "$out/before-O2"
    check_result "$out/before-O2" single 1
    check_result "$out/before-O2" pair 3
    check_result "$out/before-O2" overlap 3 0
    check_result "$out/before-O2" integer 0
    printf '%s\n' 'Baseline misses single, paired, and overlapping copies at O0 and the overlap at O2'
fi

if [[ -n ${FILC_BEFORE_SCALAR_CC:-} ]]; then
    for optimization in O0 O2; do
        build_copy "$FILC_BEFORE_SCALAR_CC" "$optimization" "$out/before-scalar"
        check_result "$out/before-scalar" byte-store 4 0
        check_result "$out/before-scalar" word-store 4 0
        check_result "$out/before-scalar" capless-store 0
    done
    printf '%s\n' 'Baseline misses addresses modified by byte and full-word stores at O0 and O2'
fi

if [[ -n ${FILC_BEFORE_LIFETIME_CC:-} ]]; then
    for optimization in O1 O2; do
        build_copy "$FILC_BEFORE_LIFETIME_CC" "$optimization" "$out/before-lifetime"
        check_result "$out/before-lifetime" scope "$((7 | (4 << 3)))" "$((3 | (3 << 3)))"
    done
    printf '%s\n' 'Baseline loses the live argument and retains expired stack roots at O1 and O2'
fi

if [[ -n ${FILC_BEFORE_PROMOTED_CC:-} ]]; then
    for optimization in O0 O2; do
        build_copy "$FILC_BEFORE_PROMOTED_CC" "$optimization" "$out/before-promoted"
        check_result "$out/before-promoted" promoted 1 0
        check_result "$out/before-promoted" promoted-atomic 1 0
        check_result "$out/before-promoted" promoted-overlap 3 0
        check_result "$out/before-promoted" promoted-integer 0
        check_result "$out/before-promoted" ordinary-heap 0
    done
    printf '%s\n' 'Baseline misses roots in promoted locals at O0 and O2'
fi

if [[ -n ${FILC_BEFORE_PROMOTED_LIFETIME_CC:-} ]]; then
    for optimization in O1 O2; do
        build_copy "$FILC_BEFORE_PROMOTED_LIFETIME_CC" "$optimization" "$out/before-promoted-scope"
        check_result "$out/before-promoted-scope" promoted-scope "$((1 | (2 << 6)))" \
            "$((1 | (1 << 3) | (2 << 6) | (2 << 9)))"
    done
    printf '%s\n' 'Baseline retains both expired promoted-local roots at O1 and O2'
fi

if [[ -n ${FILC_BEFORE_DIRECT_ROOT_LIVENESS_CC:-} ]]; then
    for optimization in O1 O2; do
        build_copy "$FILC_BEFORE_DIRECT_ROOT_LIVENESS_CC" "$optimization" "$out/before-direct-roots"
        check_result "$out/before-direct-roots" loaded-roots "$((3 | (2 << 3)))" "$((3 | (3 << 3)))"
    done
    printf '%s\n' 'Baseline retains a direct pointer after its last use at O1 and O2'
fi

for optimization in O0 O1 O2; do
    build_copy "$compiler" "$optimization" "$out/experiment"
    for ((run = 0; run < 20; ++run)); do
        check_result "$out/experiment" single 1
        check_result "$out/experiment" pair 3
        check_result "$out/experiment" overlap 3
        check_result "$out/experiment" integer 0
        check_result "$out/experiment" byte-store 4
        check_result "$out/experiment" word-store 4
        check_result "$out/experiment" capless-store 0
        check_result "$out/experiment" promoted 1
        check_result "$out/experiment" promoted-atomic 1
        check_result "$out/experiment" promoted-overlap 3
        check_result "$out/experiment" promoted-integer 0
        check_result "$out/experiment" ordinary-heap 0
        if [[ "$optimization" == O0 ]]; then
            # Exercise the partial memcpy where the frontend keeps it as a copy.
            check_result "$out/experiment" partial 0
        else
            # These builds emit a lifetime marker for the inner block.
            check_result "$out/experiment" scope "$((7 | (4 << 3)))"
            check_result "$out/experiment" promoted-scope "$((1 | (2 << 6)))"
            check_result "$out/experiment" loaded-roots "$((3 | (2 << 3)))"
        fi
    done
    printf '%s\n' "$optimization: 20 passes each for single, paired, and overlapping copies and the integer control"
    printf '%s\n' "$optimization: 20 passes each for byte stores, full-word stores, and the capless control"
    printf '%s\n' "$optimization: 20 passes each for promoted pointer slots, overlapping copies, and heap controls"
done
printf '%s\n' 'O0: 20 passes for the partial-copy control'
printf '%s\n' 'O1 and O2: 20 passes each for scoped roots and the surviving root'
printf '%s\n' 'O1 and O2: 20 passes for two consecutive promoted-local lifetimes'
printf '%s\n' 'O1 and O2: 20 passes for a temporary and a root that survives it'
