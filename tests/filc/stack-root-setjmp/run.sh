#!/bin/bash
set -euo pipefail
ulimit -c 0

test_dir=$(cd -- "$(dirname -- "$0")" && pwd)
project_dir=$(cd -- "$test_dir/../../.." && pwd)
filc_root=${FILC_ROOT:-/opt/fil}
stock_cc="$filc_root/bin/filcc"
compiler=${FILC_PROBE_CC:?Set FILC_PROBE_CC to the compiler with tagged setjmp frames}
runtime_lib=${FILC_RUNTIME_LIBDIR:?Set FILC_RUNTIME_LIBDIR to the patched runtime library directory}
runtime_include=${FILC_RUNTIME_INCLUDE:?Set FILC_RUNTIME_INCLUDE to the patched stdfil.h directory}
loader="$filc_root/lib/ld-fil1-$(uname -m).so"

mkdir -p "$project_dir/build/port-tests"
out=$(mktemp -d "$project_dir/build/port-tests/stack-root-setjmp.XXXXXXXX")
trap 'rm -r -- "$out"' EXIT

"$stock_cc" -I "$runtime_include" -O2 -c "$test_dir/fixture.c" -o "$out/fixture.o"

build() {
    local cc=$1 optimization=$2 executable=$3
    shift 3
    "$cc" "-$optimization" -isystem "$filc_root/include" "$@" \
        -c "$test_dir/jump.c" -o "$out/jump.o"
    "$stock_cc" -L"$runtime_lib" "$out/fixture.o" "$out/jump.o" -o "$executable"
}

check() {
    local libdir=$1 executable=$2 scenario=$3 expected=$4
    local result
    result=$("$loader" --library-path "$libdir:$filc_root/lib" "$executable" "$scenario")
    if [[ "$result" != "$expected" ]]; then
        printf '%s\n' "Unexpected $scenario result: $result (expected $expected)" >&2
        exit 1
    fi
}

for optimization in O0 O1 O2; do
    if [[ -n ${FILC_BEFORE_SETJMP_CC:-} ]]; then
        build "$FILC_BEFORE_SETJMP_CC" "$optimization" "$out/before" -mllvm -filc-probe-root-addresses
        check "$runtime_lib" "$out/before" plain 'plain root mask 1'
        check "$runtime_lib" "$out/before" setjmp 'setjmp root mask 0'
        check "$runtime_lib" "$out/before" setjmp-at-call 'setjmp root mask 0'
        check "$runtime_lib" "$out/before" longjmp 'saved 0, changed 0, child 4, resumed 0'
    fi

    build "$compiler" "$optimization" "$out/experiment" -mllvm -filc-probe-root-addresses
    for ((run = 0; run < 20; ++run)); do
        check "$runtime_lib" "$out/experiment" plain 'plain root mask 1'
        check "$runtime_lib" "$out/experiment" setjmp-at-call 'setjmp root mask 1'
        if [[ "$optimization" != O0 ]]; then
            check "$runtime_lib" "$out/experiment" setjmp 'setjmp root mask 1'
            check "$runtime_lib" "$out/experiment" longjmp 'saved 1, changed 2, child 6, resumed 1'
        fi
    done
    printf '%s\n' "$optimization: 20 passes each for plain frames and setjmp at a call"

    if [[ -n ${FILC_BEFORE_SETJMP_LIBDIR:-} ]]; then
        check "$FILC_BEFORE_SETJMP_LIBDIR" "$out/experiment" plain 'plain root mask 1'
        check "$FILC_BEFORE_SETJMP_LIBDIR" "$out/experiment" setjmp 'setjmp root mask 0'
        check "$FILC_BEFORE_SETJMP_LIBDIR" "$out/experiment" setjmp-at-call 'setjmp root mask 0'
        check "$FILC_BEFORE_SETJMP_LIBDIR" "$out/experiment" longjmp 'saved 0, changed 0, child 4, resumed 0'
    fi

    build "$stock_cc" "$optimization" "$out/stock"
    check "$runtime_lib" "$out/stock" longjmp 'saved 0, changed 0, child 0, resumed 0'
done
printf '%s\n' 'O1 and O2: 20 passes each for setjmp and siglongjmp restoration'
