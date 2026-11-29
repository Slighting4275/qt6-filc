#!/bin/bash
# Extract qtbase into build/ and apply the Fil-C patches.
ROOT=$(cd "$(dirname "$0")/.." && pwd)
mkdir -p "$ROOT/build"
cd "$ROOT/build" || exit 1
if [ -d qtbase-everywhere-src-6.12.1 ]; then
    echo "build/qtbase-everywhere-src-6.12.1 already exists; remove it to start over." >&2
    exit 1
fi
tar -xf "$ROOT/src/qtbase-everywhere-src-6.12.1.tar.xz" || exit 1
for p in "$ROOT"/patches/qtbase/*.patch; do
    echo "apply $(basename "$p")"
    patch -d qtbase-everywhere-src-6.12.1 -p1 --forward < "$p" || exit 1
done
