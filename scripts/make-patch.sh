#!/bin/bash
# Regenerate patches/qtbase/0001-fil-c.patch from the edited tree in build/.
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
tar -C "$WORK" -xf "$ROOT/src/qtbase-everywhere-src-6.12.1.tar.xz"
cd "$ROOT/build" || exit 1
mkdir -p "$ROOT/patches/qtbase"
diff -ruN -x '*.orig' "$WORK/qtbase-everywhere-src-6.12.1" qtbase-everywhere-src-6.12.1 \
    | sed -e "s#^--- $WORK/qtbase-everywhere-src-6.12.1/#--- a/#" -e 's#^+++ qtbase-everywhere-src-6.12.1/#+++ b/#' \
    > "$ROOT/patches/qtbase/0001-fil-c.patch"
grep -c '^+++ ' "$ROOT/patches/qtbase/0001-fil-c.patch"
