#!/bin/bash
# Extract a Qt source module and apply its Fil-C patches.
ROOT=$(cd "$(dirname "$0")/.." && pwd)
module=${1:-qtbase}
case "$module" in
    qtbase|qtdeclarative) ;;
    *)
        echo "Usage: $0 [qtbase|qtdeclarative]" >&2
        exit 1
        ;;
esac
source_dir="$module-everywhere-src-6.12.1"
mkdir -p "$ROOT/build"
cd "$ROOT/build" || exit 1
if [ -d "$source_dir" ]; then
    echo "build/$source_dir already exists. Move it aside to prepare a fresh source tree." >&2
    exit 1
fi
tar -xf "$ROOT/src/$source_dir.tar.xz" || exit 1
for p in "$ROOT/patches/$module"/*.patch; do
    echo "apply $(basename "$p")"
    patch -d "$source_dir" -p1 --forward < "$p" || exit 1
done
