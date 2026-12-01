#!/usr/bin/env bash
set -euo pipefail

embedded_source=${1:?Pass the Linux x86-64 mksnapshot output embedded.S}
filc_root=${FILC_ROOT:-/opt/fil}
native_cc=${NATIVE_CC:-clang}
out=$(mktemp -d)
trap 'rm -r -- "$out"' EXIT

awk '/^\.section \.text$/ { emit = 1 } emit { print } emit && /^\.balign / { exit }' \
    "$embedded_source" > "$out/marker.S"
grep -Fxq '.section .text' "$out/marker.S"
"$filc_root/bin/filcc" -c "$out/marker.S" -o "$out/marker.o"

"$native_cc" -E -P "$embedded_source" -o "$out/native.s"
"$filc_root/bin/filcc" -E -P "$embedded_source" -o "$out/filc.s"
grep -Fxq 'v8_code_start_for_profiler_:' "$out/native.s"
if grep -Fq 'v8_code_start_for_profiler_' "$out/filc.s"; then
    printf '%s\n' 'The Fil-C assembly still contains the native profiler marker' >&2
    exit 1
fi

# Assemble both preprocessed streams natively to compare their raw blob layout.
for mode in native filc; do
    "$native_cc" -c "$out/$mode.s" -o "$out/$mode.o"
    nm --defined-only "$out/$mode.o" |
        awk '$3 == "v8_Default_embedded_blob_code_" { print $1 }' > "$out/$mode.offset"
    objcopy --dump-section .text="$out/$mode.text" --dump-section .rodata="$out/$mode.rodata" \
        "$out/$mode.o"
done

python3 - "$out" <<'PY'
from pathlib import Path
import sys

out = Path(sys.argv[1])

def code(mode):
    offset = int((out / f'{mode}.offset').read_text(), 16)
    data = (out / f'{mode}.text').read_bytes()
    assert offset % 4096 == 0 and offset < len(data), (mode, offset, len(data))
    return data[offset:]

assert code('native') == code('filc'), 'Embedded builtin bytes changed'
assert (out / 'native.rodata').read_bytes() == (out / 'filc.rodata').read_bytes(), 'Metadata changed'
print('Profiler marker stayed native-only and builtin bytes retained page alignment')
PY
