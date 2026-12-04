#!/usr/bin/env python3
"""
Assemble a compact dual-boot GRUB-style Android header v4 boot.img for tanzanite.

Fits cleanly under MTK LK's 64 MB combined initrd ceiling (OrangeFox vendor_boot
uses 61,925 KB, leaving <= 3,611 KB for boot.img ramdisk; target <= 3,200 KB).

Combines:
  - Evernight GKI 5.10 kernel
  - Standalone static aarch64 /init (framebuffer bootmenu + xz-embedded ARM64 BCJ + cpio + finit_module)
  - /halium_rootfs.cpio.xz (Ubuntu Touch 24.04 Halium 12, with /bin/busybox inside + minimal libm-2.24.so)
  - /android_ramdisk.cpio.xz (clean Android first-stage init for HyperOS)
"""
import argparse
import os
import struct
import subprocess
import tempfile

PAGE = 4096
MAX_SAFE_RAMDISK = 3350 * 1024  # keep comfortable margin below 3,611 KB LK ceiling


def pad(b: bytes) -> bytes:
    rem = len(b) % PAGE
    return b + (b"\x00" * (PAGE - rem) if rem else b"")


def extract_lz4_cpio(boot_img_path: str) -> bytes:
    d = open(boot_img_path, "rb").read()
    ksize, rsize = struct.unpack_from("<II", d, 8)
    roff = (1 + (ksize + PAGE - 1) // PAGE) * PAGE
    rdata = d[roff : roff + rsize]
    if rdata[:4] == b"\x02\x21\x4c\x18":
        return subprocess.run(["lz4", "-dc"], input=rdata, capture_output=True, check=True).stdout
    return subprocess.run(["gzip", "-dc"], input=rdata, capture_output=True, check=True).stdout


def pack_cpio_dir(root_dir: str) -> bytes:
    entries = []
    for root, dirs, files in os.walk(root_dir):
        rel_root = os.path.relpath(root, root_dir)
        for d in sorted(dirs):
            p = os.path.join(rel_root, d) if rel_root != "." else d
            entries.append(p)
        for f in sorted(files):
            p = os.path.join(rel_root, f) if rel_root != "." else f
            entries.append(p)
    entries.sort()
    return subprocess.run(
        ["cpio", "-o", "-H", "newc", "--reproducible"],
        input=("\n".join(entries) + "\n").encode(),
        cwd=root_dir,
        capture_output=True,
        check=True,
    ).stdout


def xz_arm64(raw: bytes) -> bytes:
    return subprocess.run(
        ["xz", "--check=crc32", "--arm64", "--lzma2=preset=9e", "-c"],
        input=raw,
        capture_output=True,
        check=True,
    ).stdout


def main() -> None:
    script_dir = os.path.dirname(os.path.abspath(__file__))
    ap = argparse.ArgumentParser()
    ap.add_argument("--kernel", required=True, help="Path to Image.gz kernel")
    ap.add_argument("--halium-boot", required=True, help="Existing Halium boot.img (source for busybox + halium_rootfs)")
    ap.add_argument("--stock-boot", required=True, help="Stock Android boot.img (source for Android first-stage init)")
    ap.add_argument("--init-bin", default=os.path.join(script_dir, "bootmenu_init"), help="Compiled static aarch64 bootmenu_init binary")
    ap.add_argument("--libm-min", default=os.path.join(script_dir, "libm-2.24.so"), help="Minimal libm-2.24.so for libdevmapper")
    ap.add_argument("--output", required=True, help="Output dual-boot boot.img path")
    args = ap.parse_args()

    kernel = open(args.kernel, "rb").read()
    hd = open(args.halium_boot, "rb").read(PAGE)
    _, _, h_osv, _ = struct.unpack_from("<IIII", hd, 8)

    hcpio = extract_lz4_cpio(args.halium_boot)
    scpio = extract_lz4_cpio(args.stock_boot)

    with tempfile.TemporaryDirectory() as td_h_outer, \
         tempfile.TemporaryDirectory() as td_h, \
         tempfile.TemporaryDirectory() as td_a, \
         tempfile.TemporaryDirectory() as td_out:

        # 1. Extract Halium rootfs + move outer busybox inside /bin/busybox
        subprocess.run(["cpio", "-idm"], input=hcpio, cwd=td_h_outer, capture_output=True, check=True)
        hraw = subprocess.run(
            ["xz", "-dc", os.path.join(td_h_outer, "halium_rootfs.cpio.xz")],
            capture_output=True,
            check=True,
        ).stdout
        subprocess.run(["cpio", "-idm"], input=hraw, cwd=td_h, capture_output=True, check=True)

        os.makedirs(os.path.join(td_h, "bin"), exist_ok=True)
        bb_dst = os.path.join(td_h, "bin", "busybox")
        os.rename(os.path.join(td_h_outer, "busybox"), bb_dst)
        os.chmod(bb_dst, 0o755)

        # Replace 634 KB libm-2.24.so with 2.4 KB minimal libm (log10 + lround @ GLIBC_2.17)
        libm_dst = os.path.join(td_h, "lib", "aarch64-linux-gnu", "libm-2.24.so")
        if os.path.exists(libm_dst) and os.path.exists(args.libm_min):
            with open(args.libm_min, "rb") as src, open(libm_dst, "wb") as dst:
                dst.write(src.read())
            os.chmod(libm_dst, 0o644)

        # Drop unused mke2fs (0 references in Halium initramfs)
        mke2fs = os.path.join(td_h, "sbin", "mke2fs")
        if os.path.exists(mke2fs):
            os.remove(mke2fs)

        # Harden scripts/halium process_bind_mounts: flush transition copies with sync
        # and self-heal 0-byte /var/lib/extrausers/passwd caused by ext4 delayed allocation
        halium_script = os.path.join(td_h, "scripts", "halium")
        if os.path.exists(halium_script):
            hs = open(halium_script, "r").read()
            old_blk = (
                '\t\t\t\t\tif [ "$4" = "transition" ] || [ "$3" = "synced" ]; then\n'
                '\t\t\t\t\t\tcp -aR $dstpath $srcpath\n'
                '\t\t\t\t\telse'
            )
            new_blk = (
                '\t\t\t\t\tif [ "$4" = "transition" ] || [ "$3" = "synced" ]; then\n'
                '\t\t\t\t\t\tcp -aR $dstpath $srcpath\n'
                '\t\t\t\t\t\tsync\n'
                '\t\t\t\t\telse'
            )
            if old_blk in hs:
                hs = hs.replace(old_blk, new_blk, 1)
            old_sync = (
                '\t\t\telif [ "$3" = "synced" ]; then\n'
                '\t\t\t\t# Process existing synced paths\n'
                '\t\t\t\tsync_dirs $dstpath . $srcpath\n'
                '\t\t\tfi'
            )
            new_sync = (
                '\t\t\telif [ "$3" = "synced" ]; then\n'
                '\t\t\t\t# Process existing synced paths\n'
                '\t\t\t\tsync_dirs $dstpath . $srcpath\n'
                '\t\t\telif [ "$1" = "/var/lib/extrausers" ] && [ ! -s "$srcpath/passwd" ]; then\n'
                '\t\t\t\ttell_kmsg "Healing empty/missing $srcpath from $dstpath"\n'
                '\t\t\t\tcp -af "$dstpath"/. "$srcpath"/\n'
                '\t\t\t\tsync\n'
                '\t\t\tfi'
            )
            if old_sync in hs:
                hs = hs.replace(old_sync, new_sync, 1)
            open(halium_script, "w").write(hs)

        hxz = xz_arm64(pack_cpio_dir(td_h))

        # 2. Extract and clean Android stage-1 ramdisk (prefer init.real if stock was KSU-LKM patched)
        subprocess.run(["cpio", "-idm"], input=scpio, cwd=td_a, capture_output=True, check=True)
        init_real = os.path.join(td_a, "init.real")
        if os.path.exists(init_real):
            os.replace(init_real, os.path.join(td_a, "init"))
        os.chmod(os.path.join(td_a, "init"), 0o750)
        for drop in ("kernelsu.ko", "ksu_block_modules", "ksu_config"):
            p = os.path.join(td_a, drop)
            if os.path.exists(p):
                os.remove(p)

        axz = xz_arm64(pack_cpio_dir(td_a))

        # 3. Stage compact outer LZ4 ramdisk (only /init + 2 XZ archives!)
        init_dst = os.path.join(td_out, "init")
        with open(args.init_bin, "rb") as src, open(init_dst, "wb") as dst:
            dst.write(src.read())
        os.chmod(init_dst, 0o755)
        open(os.path.join(td_out, "halium_rootfs.cpio.xz"), "wb").write(hxz)
        open(os.path.join(td_out, "android_ramdisk.cpio.xz"), "wb").write(axz)

        ocpio = subprocess.run(
            ["cpio", "-o", "-H", "newc", "--reproducible"],
            input=b"android_ramdisk.cpio.xz\nhalium_rootfs.cpio.xz\ninit\n",
            cwd=td_out,
            capture_output=True,
            check=True,
        ).stdout
        ord_lz4 = subprocess.run(["lz4", "-l", "-9"], input=ocpio, capture_output=True, check=True).stdout

    if len(ord_lz4) > MAX_SAFE_RAMDISK:
        raise SystemExit(
            f"ERROR: ramdisk size {len(ord_lz4)} ({len(ord_lz4)/1024:.1f} KB) exceeds safe limit "
            f"{MAX_SAFE_RAMDISK/1024:.1f} KB (MTK LK 64 MB initrd budget with OrangeFox vendor_boot)!"
        )

    hdr = bytearray(PAGE)
    hdr[0:8] = b"ANDROID!"
    struct.pack_into("<IIII", hdr, 8, len(kernel), len(ord_lz4), h_osv, 1584)
    struct.pack_into("<I", hdr, 40, 4)

    img = bytes(hdr) + pad(kernel) + pad(ord_lz4)
    open(args.output, "wb").write(img)
    print(
        f"Built {args.output}: total={len(img)} bytes "
        f"(kernel={len(kernel)/1024:.1f} KB, ramdisk={len(ord_lz4)/1024:.1f} KB, "
        f"halium_xz={len(hxz)/1024:.1f} KB, android_xz={len(axz)/1024:.1f} KB)"
    )


if __name__ == "__main__":
    main()
