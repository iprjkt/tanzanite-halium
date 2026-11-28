#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
OUT_DIR="$REPO_ROOT/overlay/system/usr/local/lib"
ICD_DIR="$REPO_ROOT/overlay/system/usr/share/vulkan/icd.d"

mkdir -p "$OUT_DIR" "$ICD_DIR"

zig cc -target aarch64-linux-gnu.2.39 \
    -shared -fPIC -O3 -s \
    -Wl,-soname,libvulkan_mali_hybris.so \
    "$SCRIPT_DIR/vulkan_mali_hybris.c" \
    -o "$OUT_DIR/libvulkan_mali_hybris.so" \
    -ldl -lpthread

cat << 'EOF' > "$ICD_DIR/mali_hybris_icd.json"
{
    "file_format_version": "1.0.0",
    "ICD": {
        "library_path": "/usr/local/lib/libvulkan_mali_hybris.so",
        "api_version": "1.1.177"
    }
}
EOF

echo "Built $OUT_DIR/libvulkan_mali_hybris.so ($(stat -c%s "$OUT_DIR/libvulkan_mali_hybris.so") bytes)"
