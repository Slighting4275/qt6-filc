#!/bin/bash
set -euo pipefail

test_dir=$(cd -- "$(dirname -- "$0")" && pwd)
project_dir=$(cd -- "$test_dir/../../.." && pwd)
runtime_build=${FILC_RUNTIME_PROBE_BUILD:-"$project_dir/build/port-tests/filc-large-reservation"}
baseline_cc=${FILC_CC:-/opt/fil/bin/filcc}
native_cc=${NATIVE_CC:-clang}
experiment_cc=${FILC_PROBE_CC:?Set FILC_PROBE_CC to the compiler built with the experimental root-address patch}
filc_include=${FILC_INCLUDE:-/opt/fil/include}
mkdir -p "$project_dir/build/port-tests"
out=$(mktemp -d "$project_dir/build/port-tests/stack-root-snapshot.XXXXXXXX")

cleanup() {
    rm -r -- "$out"
}
trap cleanup EXIT

"$native_cc" -fPIC -pthread -nostdinc \
    -isystem "$runtime_build/yolo/include" -isystem "$runtime_build/os-include" \
    -isystem "$runtime_build/source/filc/include" \
    -isystem "$("$native_cc" -print-resource-dir)/include" \
    -I "$runtime_build/source/libpas/src/libpas" -DPAS_FILC=1 -O2 \
    -c "$test_dir/observer.c" -o "$out/observer.o"
"$baseline_cc" -O2 -c "$test_dir/use.c" -o "$out/use.o"

build_fixture() {
    local compiler=$1 optimization=$2 has_addresses=$3 output=$4
    shift 4
    "$compiler" "-$optimization" -isystem "$filc_include" \
        "-DV8_PROBE_HAS_ROOT_ADDRESSES=$has_addresses" -mllvm -yolo-assembler \
        "$@" -c "$test_dir/fixture.c" -o "$out/fixture.o"
    "$baseline_cc" -pthread "$out/fixture.o" "$out/use.o" "$out/observer.o" -o "$output"
}

for optimization in O0 O2; do
    baseline="$out/baseline-$optimization"
    experiment="$out/experiment-$optimization"
    build_fixture "$baseline_cc" "$optimization" 0 "$baseline"
    status=0
    result=$("$baseline") || status=$?
    if [[ $status != 1 || $result != 'current frame returned root mask 0, expected 3' ]]; then
        printf '%s\n' "Unexpected $optimization baseline result ($status): $result" >&2
        exit 1
    fi
    printf '%s baseline: %s\n' "$optimization" "$result"

    build_fixture "$experiment_cc" "$optimization" 1 "$experiment" -mllvm -filc-probe-root-addresses
    for ((run = 0; run < 20; ++run)); do
        "$experiment" > "$out/result"
    done
    printf '%s experiment: 20 passes. %s\n' "$optimization" "$(<"$out/result")"
done
