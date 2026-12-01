#!/usr/bin/env bash
set -euo pipefail

test_dir=$(cd -- "$(dirname -- "$0")" && pwd)
project_dir=$(cd -- "$test_dir/../../.." && pwd)
filc_root=${FILC_ROOT:-/opt/fil}
assembler=${FILC_SARCASM:-"$filc_root/bin/sarcasm"}
mkdir -p "$project_dir/build/port-tests"
out=$(mktemp -d "$project_dir/build/port-tests/sarcasm-stack-slot-restore.XXXXXXXX")
trap 'rm -r -- "$out"' EXIT

"$assembler" --x86_64 "$test_dir/fixture.s" -o "$out/fixture.o"
"$assembler" --x86_64 "$test_dir/reuse.s" -o "$out/reuse.o"
"$filc_root/bin/filcc" "$test_dir/fixture.c" "$out/fixture.o" "$out/reuse.o" -o "$out/fixture"
"$out/fixture"

expect_rejection() {
    local name=$1
    if "$assembler" --x86_64 "$out/$name.s" -o "$out/$name.o" > "$out/error" 2>&1; then
        printf 'Assembler accepted the %s stack-slot recovery\n' "$name" >&2
        exit 1
    fi
    grep -E 'restoring %rsp|stack access before a mid-function|stack access into a frame slot' "$out/error"
}

sed '/    movq (%rsp), %rsp/i\    movl $0, 4(%rsp)' "$test_dir/fixture.s" > "$out/overwritten.s"
expect_rejection overwritten

sed '/    movq (%rsp), %rsp/i\    subq $8, %rsp' "$test_dir/fixture.s" > "$out/moved.s"
expect_rejection moved

sed '/    call \*%rdi/i\    movl $0, -4(%r10)' "$test_dir/fixture.s" > "$out/aliased.s"
expect_rejection aliased

sed '/    movq (%rsp), %rsp/i\    testl %eax, %eax\n    je .Lrestore\n    movl $0, 4(%rsp)\n.Lrestore:' \
    "$test_dir/fixture.s" > "$out/overwritten-on-one-path.s"
expect_rejection overwritten-on-one-path

sed -e 's/movq %r10, (%rsp)/movq %r10, 8(%rsp)/' -e 's/movq (%rsp), %rsp/movq 8(%rsp), %rsp/' \
    "$test_dir/reuse.s" > "$out/outside-reservation.s"
expect_rejection outside-reservation
