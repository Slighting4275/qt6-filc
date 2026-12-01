#!/usr/bin/env bash
set -euo pipefail

test_dir=$(cd -- "$(dirname -- "$0")" && pwd)
project_dir=$(cd -- "$test_dir/../../.." && pwd)
filc_root=${FILC_ROOT:-/opt/fil}
cc="$filc_root/bin/filcc"
assembler=${FILC_SARCASM:-"$filc_root/bin/sarcasm"}
mkdir -p "$project_dir/build/port-tests"
out=$(mktemp -d "$project_dir/build/port-tests/sarcasm-octa.XXXXXXXX")
trap 'rm -r -- "$out"' EXIT

check_fixture() {
    local name=$1
    shift
    "$cc" "$@" -E -P "$test_dir/fixture.S" -o "$out/$name.s"
    "$assembler" --x86_64 "$out/$name.s" -o "$out/$name.o"
    "$cc" "$@" "$test_dir/fixture.c" "$out/$name.o" -o "$out/$name"
    "$out/$name"
}

check_fixture code
check_fixture data -DTEST_DATA

sed 's/0x90909090909090909090900000002ab8/0x100000000000000000000000000000000/' \
    "$out/code.s" > "$out/overflow.s"
if "$assembler" --x86_64 "$out/overflow.s" -o "$out/overflow.o" > "$out/error" 2>&1; then
    printf '%s\n' 'Assembler accepted a .octa operand wider than 128 bits' >&2
    exit 1
fi
grep -F -- 'expected unsigned hexadecimal .octa literals of at most 128 bits' "$out/error"
