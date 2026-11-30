#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

# 1. Build unified static aarch64 /init (bootmenu + xz-embedded ARM64 BCJ + cpio + finit_module)
zig cc -target aarch64-linux-musl \
    -static -Os -s \
    -I"$SCRIPT_DIR/xz" \
    "$SCRIPT_DIR/bootmenu_init.c" \
    "$SCRIPT_DIR/xz/xz_crc32.c" \
    "$SCRIPT_DIR/xz/xz_dec_bcj.c" \
    "$SCRIPT_DIR/xz/xz_dec_lzma2.c" \
    "$SCRIPT_DIR/xz/xz_dec_stream.c" \
    -o "$SCRIPT_DIR/bootmenu_init"

# 2. Build minimal zero-dep libm-2.24.so (log10 + lround @ GLIBC_2.17 for libdevmapper)
zig cc -target aarch64-linux-gnu \
    -shared -fPIC -nostdlib -Os -s \
    -Wl,-soname,libm.so.6 \
    -Wl,--version-script="$SCRIPT_DIR/libm_min.ver" \
    -Wl,--hash-style=both \
    "$SCRIPT_DIR/libm_min.c" \
    -o "$SCRIPT_DIR/libm-2.24.so"

echo "Built $SCRIPT_DIR/bootmenu_init ($(stat -c%s "$SCRIPT_DIR/bootmenu_init") bytes)"
echo "Built $SCRIPT_DIR/libm-2.24.so ($(stat -c%s "$SCRIPT_DIR/libm-2.24.so") bytes)"
file "$SCRIPT_DIR/bootmenu_init" "$SCRIPT_DIR/libm-2.24.so"
