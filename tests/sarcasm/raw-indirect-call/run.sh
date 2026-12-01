#!/usr/bin/env bash
set -euo pipefail
ulimit -c 0

test_dir=$(cd -- "$(dirname -- "$0")" && pwd)
project_dir=$(cd -- "$test_dir/../../.." && pwd)
filc_root=${FILC_ROOT:-/opt/fil}
assembler=${FILC_SARCASM:-"$filc_root/bin/sarcasm"}
mkdir -p "$project_dir/build/port-tests"
out=$(mktemp -d "$project_dir/build/port-tests/sarcasm-raw-indirect-call.XXXXXXXX")
trap 'rm -r -- "$out"' EXIT

"$assembler" --x86_64 "$test_dir/fixture.s" -o "$out/fixture.o"
"$filc_root/bin/filcc" "$test_dir/fixture.c" "$out/fixture.o" -o "$out/fixture"
"$out/fixture"

expect_rejection() {
    local name=$1 pattern=$2
    if "$assembler" --x86_64 "$out/$name.s" -o "$out/$name.o" > "$out/error" 2>&1; then
        printf 'Assembler accepted the %s control\n' "$name" >&2
        exit 1
    fi
    grep -F -- "$pattern" "$out/error"
}

sed 's/ ;! int(int)$//' "$test_dir/fixture.s" > "$out/missing-signature.s"
expect_rejection missing-signature 'indirect call has no signature annotation'

sed 's/\.byte 0xff, 0xd0 ;! int(int)/.byte 0xff\n    .byte 0xd0 ;! int(int)/' \
    "$test_dir/fixture.s" > "$out/misplaced-signature.s"
expect_rejection misplaced-signature 'data in a function body is not supported'

sed 's/0xff, 0xd0 ;! int(int)/0xff, 0x10 ;! int(int)/' \
    "$test_dir/fixture.s" > "$out/memory-call.s"
expect_rejection memory-call 'data in a function body is not supported'

sed 's/;! int(ptr, int)$/;! int(long, int)/' "$test_dir/fixture.s" > "$out/scalar-target.s"
expect_rejection scalar-target 'indirect call target must be a function pointer value'

status=0
(
    "$out/fixture" null > "$out/null.log" 2>&1
    exit "$?"
) 2>/dev/null || status=$?
if [[ $status == 0 ]]; then
    printf '%s\n' 'A null function pointer passed the indirect call check' >&2
    exit 1
fi
grep -F -- 'cannot access pointer with null object' "$out/null.log"
