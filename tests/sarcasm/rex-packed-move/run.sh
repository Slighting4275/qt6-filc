#!/usr/bin/env bash
set -euo pipefail

test_dir=$(cd -- "$(dirname -- "$0")" && pwd)
project_dir=$(cd -- "$test_dir/../../.." && pwd)
filc_root=${FILC_ROOT:-/opt/fil}
assembler=${FILC_SARCASM:-"$filc_root/bin/sarcasm"}
mkdir -p "$project_dir/build/port-tests"
out=$(mktemp -d "$project_dir/build/port-tests/sarcasm-rex-packed-move.XXXXXXXX")
trap 'rm -r -- "$out"' EXIT

"$assembler" --x86_64 "$test_dir/fixture.s" -o "$out/fixture.o"
"$filc_root/bin/filcc" "$test_dir/fixture.c" "$out/fixture.o" -o "$out/fixture"
"$out/fixture"

sed 's/0xf3, 0x48, 0x0f/0x48, 0xf3, 0x0f/' "$test_dir/fixture.s" > "$out/misplaced-rex.s"
if "$assembler" --x86_64 "$out/misplaced-rex.s" -o "$out/misplaced-rex.o" > "$out/error" 2>&1; then
    printf '%s\n' 'Assembler accepted a REX prefix before the mandatory F3 prefix' >&2
    exit 1
fi
grep -F -- 'data in a function body is not supported' "$out/error"
