#!/bin/bash
set -euo pipefail
ulimit -c 0

test_dir=$(cd -- "$(dirname -- "$0")" && pwd)
project_dir=$(cd -- "$test_dir/../../.." && pwd)
filc_root=${FILC_ROOT:-/opt/fil}
stock_cc="$filc_root/bin/filcc"
compiler=${FILC_PROBE_CC:?Set FILC_PROBE_CC to the compiler built with branch root retention}
runtime_lib=${FILC_RUNTIME_LIBDIR:?Set FILC_RUNTIME_LIBDIR to the directory containing the patched libpizlo.so}
runtime_include=${FILC_RUNTIME_INCLUDE:?Set FILC_RUNTIME_INCLUDE to the directory containing the patched stdfil.h}
loader="$filc_root/lib/ld-fil1-$(uname -m).so"
library_path="$runtime_lib:$filc_root/lib"

mkdir -p "$project_dir/build/port-tests"
out=$(mktemp -d "$project_dir/build/port-tests/stack-root-rematerialization.XXXXXXXX")
trap 'rm -r -- "$out"' EXIT

"$stock_cc" -I "$runtime_include" -O2 -c "$test_dir/fixture.c" -o "$out/fixture.o"

build_holder() {
    local cc=$1 optimization=$2 output=$3
    "$cc" "-$optimization" -isystem "$filc_root/include" -mllvm -filc-probe-root-addresses \
        -c "$test_dir/holder.c" -o "$out/holder.o"
    "$stock_cc" -L"$runtime_lib" "$out/fixture.o" "$out/holder.o" -o "$output"
}

check_result() {
    local executable=$1 scenario=$2 expected_status=$3 expected_output=$4
    local status=0 result
    result=$("$loader" --library-path "$library_path" "$executable" "$scenario") || status=$?
    if [[ "$status" != "$expected_status" || "$result" != "$expected_output" ]]; then
        printf '%s\n' "Unexpected $scenario exit $status: $result" >&2
        exit 1
    fi
}

if [[ -n ${FILC_PRE_HOIST_CC:-} ]]; then
    build_holder "$FILC_PRE_HOIST_CC" O2 "$out/before"
    check_result "$out/before" optional 1 'interior root missing'
    check_result "$out/before" two-arms 1 'interior root missing'
    check_result "$out/before" straight 0 'interior root captured'
    printf '%s\n' 'O2 control: both branch shapes lose the root, while the straight-line call retains it'
fi

for optimization in O0 O2; do
    build_holder "$compiler" "$optimization" "$out/experiment"
    for ((run = 0; run < 20; ++run)); do
        for scenario in optional two-arms straight; do
            check_result "$out/experiment" "$scenario" 0 'interior root captured'
        done
        for scenario in reload other-path loop; do
            check_result "$out/experiment" "$scenario" 1 'interior root missing'
        done
    done
    printf '%s\n' "$optimization: 20 passes per scenario across three root cases and three controls"
done
