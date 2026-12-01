#!/usr/bin/env bash
set -euo pipefail
ulimit -c 0

test_dir=$(cd -- "$(dirname -- "$0")" && pwd)
project_dir=$(cd -- "$test_dir/../../.." && pwd)
filc_root=${FILC_ROOT:-/opt/fil}
assembler=${FILC_SARCASM:-"$filc_root/bin/sarcasm"}
mkdir -p "$project_dir/build/port-tests"
out=$(mktemp -d "$project_dir/build/port-tests/sarcasm-pop-memory.XXXXXXXX")
trap 'rm -r -- "$out"' EXIT

"$assembler" --x86_64 "$test_dir/fixture.s" -o "$out/fixture.o"
"$filc_root/bin/filcc" "$test_dir/fixture.c" "$out/fixture.o" -o "$out/fixture"
"$out/fixture"

expect_rejection() {
    local name=$1
    if "$assembler" --x86_64 "$out/$name.s" -o "$out/$name.o" > "$out/error" 2>&1; then
        printf 'Assembler accepted a memory pop with %s\n' "$name" >&2
        exit 1
    fi
    grep -F 'memory pop requires a proven spill and a non-stack destination' "$out/error"
}

sed '/pushq %rdx/d' "$test_dir/fixture.s" > "$out/no-spill.s"
expect_rejection no-spill

sed 's/0x8f, 0x02/0x8f, 0x04, 0x24/' "$test_dir/fixture.s" > "$out/stack-destination.s"
expect_rejection stack-destination

sed 's/0x8f, 0x02/0x66, 0x8f, 0x02/' "$test_dir/fixture.s" > "$out/narrow-pop.s"
expect_rejection narrow-pop

status=0
(
    "$out/fixture" bounds > "$out/bounds.log" 2>&1
    exit "$?"
) 2>/dev/null || status=$?
if [[ $status == 0 ]]; then
    printf '%s\n' 'An out-of-bounds memory pop passed the store check' >&2
    exit 1
fi
grep -F 'filc safety error: cannot write pointer with ptr >= upper' "$out/bounds.log"
grep -F 'expected 8 writable bytes' "$out/bounds.log"
