#!/usr/bin/env bash
set -euo pipefail

test_dir=$(cd -- "$(dirname -- "$0")" && pwd)
project_dir=$(cd -- "$test_dir/../../.." && pwd)
filc_root=${FILC_ROOT:-/opt/fil}
assembler=${FILC_SARCASM:-"$filc_root/bin/sarcasm"}
mkdir -p "$project_dir/build/port-tests"
out=$(mktemp -d "$project_dir/build/port-tests/sarcasm-rip-relative-lea.XXXXXXXX")
trap 'rm -r -- "$out"' EXIT

"$assembler" --x86_64 "$test_dir/fixture.s" -o "$out/fixture.o"
"$filc_root/bin/filcc" "$test_dir/fixture.c" "$out/fixture.o" -o "$out/fixture"
"$out/fixture"

for displacement in 0x12 0x7f; do
    sed "s/0x15, 0x10,/0x15, $displacement,/" "$test_dir/fixture.s" > "$out/invalid.s"
    if "$assembler" --x86_64 "$out/invalid.s" -o "$out/invalid.o" > "$out/error" 2>&1; then
        printf 'Assembler accepted an invalid LEA target at displacement %s\n' "$displacement" >&2
        exit 1
    fi
    grep -F -- 'data in a function body is not supported' "$out/error"
done
