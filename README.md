# Tanzanite Halium 12 (Ubuntu Touch 24.04 Noble)

```text
                          .-.                 
                    .-'``(|||)                
                 ,`\ \    `-`.                
                /   \ '``-.   `               
              .-.  ,       `___:              
             (:::) :        ___               
              `-`  `       ,   :              
                \   / ,..-`   ,               
                 `./ /    .-.`                
                    `-..-(   )                
                          `-`                 
  _   _ _                 _                   
 | | | | |__  _   _ _ __ | |_ _   _           
 | | | | '_ \| | | | '_ \| __| | | |          
 | |_| | |_) | |_| | | | | |_| |_| |          
  \___/|_.__/ \__,_|_| |_|\__|\__,_|          
               T O U C H                      
```

Halium 12 / Ubuntu Touch 24.04 (Noble Numbat) dual-boot port with a classic PC **GNU GRUB 2** boot menu for Redmi Note 14 4G (`tanzanite`).

- **Latest Release (v2.0.0)**: [GitHub Releases](https://github.com/iprjkt/tanzanite-halium/releases/latest)

---

## Device Specifications

| Specification | Details |
| :--- | :--- |
| **Device Model** | Redmi Note 14 4G |
| **Codename** | `tanzanite` |
| **SoC** | MediaTek Helio G99 Ultra (`MT6789`) |
| **Architecture** | `arm64-v8a` (64-bit) |
| **Halium Version** | `12` |
| **Target OS** | Ubuntu Touch Noble (24.04 LTS) |
| **Kernel Source** | [iprjkt/evernight-gki](https://github.com/iprjkt/evernight-gki) (`EvernightKernel-2.0-Unified`, GKI Linux 5.10 + built-in ReSukiSU & SUSFS v2.3.0) |
| **Dual-Boot Mode** | Embedded GNU GRUB 2 framebuffer boot menu on Slot A (0-reboot switch between Ubuntu Touch, HyperOS, and OrangeFox) |

---

## Hardware Working Status

| Hardware / Feature | Status | Notes |
| :--- | :--- | :--- |
| **Display / Touchscreen** | Working | Full resolution, multi-touch responsive |
| **Lomiri UI / Compositor** | Working | Native Wayland via `lomiri-system-compositor` |
| **GPU Acceleration** | Working | Mali-G57 MC2 via libhybris (EGL/GLES, 60fps Chromium shim, hardware Vulkan 1.1 ICD) |
| **Battery & Power Management** | Working | Accurate fuelgauge reporting via UPower BMS filter shim & MTK `fuelgauged` |
| **Audio (Speaker / Playback)** | Working | Pinned 48kHz native rate, SiA81xx smartPA & Aurisys DSP hotfix unblocking speaker playback |
| **Audio (Microphone / Input)** | Working | Primary mic routed through Droid source |
| **Haptics / Vibration** | Working | `regulator-vibrator` via timed_output udev rule |
| **Flashlight / Torch** | Working | `tanzanite-flashlight-bridge` daemon + MTK flashlight drivers |
| **Screen Rotation / Sensors** | Working | Accelerometer & Orientation via HIDL 2.0 sensorfw |
| **Cellular / 4G LTE Data** | Working | Dual SIM slots detected via ofono-sailfish & MTK IRadio@1.4 |
| **WiFi & Bluetooth** | Working | Managed by ConnMan & Bluez / Bluebinder (`hci_vhci`, `bnep`, MT6789 page 2 mask) |
| **USB File Transfer (MTP)** | Working | FunctionFS MTP responder (`umtprd`) & `usb-moded` extcon tracking |
| **Camera** | In Progress | ISP & AF kernel modules restored; Halium 12 HAL binding in progress |

---

## Features and Components

1. **Classic PC GNU GRUB 2 Dual-Boot Menu (`tools/bootmenu/`)**:
   - Monochrome VGA framebuffer boot menu embedded directly in stage-1 `/init` (~3.22 MB LZ4 ramdisk, safely under MTK LK's 64 MB combined initrd budget with OrangeFox `vendor_boot`).
   - Zero-reboot switching between **Ubuntu Touch 24.04 (Noble)**, **Android (HyperOS)**, and **OrangeFox Recovery**, plus **Reboot to Fastboot** and **System shutdown**.
   - Navigate with **Volume Up / Volume Down** and confirm with **Power** (5-second auto-boot countdown to Ubuntu Touch).
   - No switcher APK or partition-swapping root scripts needed anymore.

2. **EvernightKernel-2.0-Unified**:
   - Single unified Linux `5.10.269` GKI kernel serving both Ubuntu Touch (AppArmor, `simplefb`, `VT`, `BT_HCIVHCI`/`BNEP`) and HyperOS (SELinux Enforcing, built-in non-LKM **ReSukiSU** + **SUSFS v2.3.0**).
   - KSU Safe Mode Vol- threshold raised to 10 presses so browsing the GRUB menu never triggers Safe Mode.

3. **Flashable Recovery Installer**:
   - Standalone OrangeFox/TWRP flashable zip (`tanzanite-ut24.04-halium12-*.zip`) with dynamic A/B slot detection.
   - Strict kernel baseline validation enforcing Linux 5.10.xxx (aborts on Linux 6.12.xxx to prevent device hardbrick).
   - Direct Update mode automatically preserves existing `/data/ubuntu` rootfs, user data, and personal apps while upgrading the kernel, preloader, and device system overlay without wiping.
   - Automatic vendor fstab patching for unencrypted ext4 userdata + `userdata_wrap` for DSU compatibility.
   - Full AVB verification handling (`vbmeta`, `vbmeta_system`, `vbmeta_vendor`) while preserving OrangeFox in `vendor_boot` and stock `dtbo`.

> [!CAUTION]
> **Kernel Version Compatibility (Hardbrick Warning)**:
> Tanzanite Halium ONLY supports the Linux 5.10.xxx kernel baseline. If your device is running newer firmware with Linux 6.12.xxx, flashing this port WILL permanently hardbrick the device due to incompatible preloader and vendor hardware drivers. You must downgrade to Android 12-14 stock firmware (kernel 5.10.xxx) before flashing.

4. **Rootfs & Subdir Dual-Boot**:
   - Boots Ubuntu Touch rootfs from `/data/ubuntu` on the userdata partition alongside HyperOS.
   - Pre-configured fixes for HyperOS `/sdcard` storage permissions (via optional KSU module) and Ubuntu Touch `apt` sandbox compatibility.

---

## Installation and Flashing Guide

Simple step-by-step guides:
- [Panduan Flashing (Bahasa Indonesia)](docs/FLASHING_GUIDE_id.md)
- [English Flashing Guide](docs/FLASHING_GUIDE_en.md)

Quick overview (clean flash):
1. Download the release files from [GitHub Releases](https://github.com/iprjkt/tanzanite-halium/releases/latest).
2. Boot into OrangeFox/TWRP and make sure **Slot A** is active.
3. Flash `Format-Data-Ext4-Tanzanite.zip`, then **Reboot > Recovery**.
4. Flash `tanzanite-ut24.04-halium12-v2.0.0-*.zip`, then **Reboot System**.
5. **Switch OS anytime**: simply reboot and pick **Ubuntu Touch 24.04 (Noble)**, **Android (HyperOS)**, or **OrangeFox Recovery** in the **GNU GRUB 2** boot menu using **Vol+ / Vol-** and **Power**.

---

## Repository Layout

- [`deviceinfo`](deviceinfo): Halium 12 device configuration for Redmi Note 14 4G.
- [`tools/bootmenu/`](tools/bootmenu/README.md): Classic PC GNU GRUB 2 framebuffer boot menu, streaming `xz-embedded` (`ARM64 BCJ`) + `cpio` `/init`, and dual-boot `boot.img` builder.
- [`flashable_zips/`](flashable_zips): Template scripts and binaries for the recovery installer.
- [`overlay/`](overlay): Ubuntu Touch rootfs overlay files (drivers, audio, graphics, Vulkan ICD, 60fps Chromium shim, udev rules).
- [`ramdisk-overlay/`](ramdisk-overlay): Boot ramdisk modifications.
- [`vendor-ramdisk-overlay/`](vendor-ramdisk-overlay): Prebuilt MediaTek vendor kernel modules (387 modules including `vendor_dlkm`).
- [`scripts/`](scripts): Tooling and hardware consistency checkers (`check_modules.sh`, `check_device_config.sh`, `build_zip_local.sh`, etc.).
- [`switcher-app/`](switcher-app): Legacy Android switcher app (superseded by the built-in GNU GRUB 2 boot menu in v2.0.0).
- [`docs/`](docs): Technical documentation and troubleshooting guides:
  - [`BOOTLOADER_AVB_LK.md`](docs/BOOTLOADER_AVB_LK.md): Technical analysis of MT6789 boot security and Preloader Engineering + disabled AVB architecture.
  - [`MODULE_AUDIT.md`](docs/MODULE_AUDIT.md): Technical audit of vendor kernel modules, GKI `vendor_dlkm`, and peripheral subsystems.
  - [`FLASHING_GUIDE_en.md`](docs/FLASHING_GUIDE_en.md): Beginner-friendly flashing and dual-boot guide (English).
  - [`FLASHING_GUIDE_id.md`](docs/FLASHING_GUIDE_id.md): Panduan flashing dan dual-boot singkat (Bahasa Indonesia).
  - [`TROUBLESHOOTING_SDCARD_APT.md`](docs/TROUBLESHOOTING_SDCARD_APT.md): Resolution guide for HyperOS storage permissions and Ubuntu Touch `apt` sandbox.

---

## Attribution & Credits

- Port maintainer and dual-boot ecosystem: [iprjkt](https://github.com/iprjkt) (Telegram: [@anotherside551](https://t.me/anotherside551))
- Audio DSP configuration, 48kHz policy pinning, Aurisys SMARTPA playback fix, vendor_dlkm module auditing, hardware validation scripts, and bug fixes adapted from work by [itswill00](https://github.com/itswill00/tanzanite-ubuntu-touch) (Telegram: [@noticesa](https://t.me/noticesa)), used under the Apache-2.0 license.
- Full contributor, tester, helper, and Halium 12 maintainer acknowledgments: see [`CREDITS.md`](CREDITS.md).

---

## Creator and Community

- **Developer / Maintainer**: [iprjkt](https://github.com/iprjkt)
- **Telegram Contact**: [@anotherside551](https://t.me/anotherside551)
- **Telegram Support Group**: [@idiscuss1](https://t.me/idiscuss1)
- **Support & Donation**: [Sociabuzz Tribe](https://sociabuzz.com/fxxyz73/tribe)
- **Documentation**: [UBports Documentation](https://docs.ubports.com)

---

## License

Licensed under the Apache License, Version 2.0. See [LICENSE](LICENSE) for details.
