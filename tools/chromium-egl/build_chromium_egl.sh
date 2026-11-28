#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
OUT_DIR="$REPO_ROOT/overlay/system/usr/local/lib/chromium-egl"

mkdir -p "$OUT_DIR"

zig cc -target aarch64-linux-gnu.2.39 \
    -shared -fPIC -O3 -s \
    -Wl,-soname,libEGL.so.1 \
    "$SCRIPT_DIR/chromium_hybris_egl.c" \
    -o "$OUT_DIR/libEGL.so.1" \
    -ldl -lpthread

echo "Built $OUT_DIR/libEGL.so.1 ($(stat -c%s "$OUT_DIR/libEGL.so.1") bytes)"
