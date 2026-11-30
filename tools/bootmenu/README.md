# Tanzanite GNU GRUB Dual-Boot Menu

Compact framebuffer boot menu (classic PC GNU GRUB 2 monochrome style) embedded directly inside the stage-1 `/init` of `boot.img` for zero-reboot dual-booting between **Ubuntu Touch 24.04 (Halium 12)**, **Android (HyperOS + built-in ReSukiSU/SUSFS)**, and **OrangeFox Recovery** on Xiaomi Redmi Note 14 4G (`tanzanite`).

## Architecture & Size Budget

MTK LK on `tanzanite` enforces a 64 MB (`65,536 KB`) combined initrd limit. Because OrangeFox `vendor_boot` uses `61,925 KB`, the `boot.img` LZ4 ramdisk must stay strictly under `3,611 KB`.

To fit cleanly (~`3,219 KB`, smaller than the stock single-boot Halium ramdisk):

- `bootmenu_init.c` compiles to a single ~58 KB static aarch64 musl `/init` binary containing:
  - Direct `/dev/fb0` classic PC GNU GRUB monochrome renderer (`KD_GRAPHICS` / `KD_TEXT`).
  - Minimal MT6789 module loader (`SYS_finit_module`) for `mtk-kpd` (Vol-) and `mtk-pmic-keys` (Vol+ & Power, including `clk-mt6789-bus.ko`).
  - Embedded streaming `xz-embedded` decompressor with `ARM64 BCJ` (`0x0A`) + streaming `cpio newc` extractor (eliminating the outer 1.55 MB stage-1 `busybox`).
  - Direct recovery bypass when `/proc/bootconfig` omits `androidboot.force_normal_boot = "1"`.
- `libm_min.c` builds a 2.4 KB zero-dependency `libm-2.24.so` providing `log10@GLIBC_2.17` and `lround@GLIBC_2.17` for `libdevmapper` inside `halium_rootfs.cpio.xz` (replacing the 634 KB glibc `libm`).
- Both `halium_rootfs.cpio.xz` (with `/bin/busybox` moved inside) and `android_ramdisk.cpio.xz` are compressed with `xz --check=crc32 --arm64 --lzma2=preset=9e`.

## Building

Requires `zig` (`zig cc`), `xz`, `lz4`, `cpio`, and `python3`:

```bash
./tools/bootmenu/build_bootmenu.sh
python3 ./tools/bootmenu/build_dualboot_img.py \
  --kernel /path/to/Image.gz \
  --halium-boot ./out/partitions/boot.img \
  --stock-boot ./stock_backup/boot_stock.img \
  --output ./out/partitions/boot_dualboot_grub.img
```

Flash to the active boot slot:

```bash
fastboot flash boot_a ./out/partitions/boot_dualboot_grub.img
fastboot reboot
```
