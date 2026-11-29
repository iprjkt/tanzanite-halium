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

Halium 12 / Ubuntu Touch 24.04 (Noble Numbat) dual-boot port and switcher ecosystem for Redmi Note 14 4G (`tanzanite`).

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
| **Kernel Source** | [iprjkt/evernight-gki](https://github.com/iprjkt/evernight-gki) (GKI Linux 5.10 baseline) |
| **Dual-Boot Mode** | Slot A partition swap with stock HyperOS fallback on Slot B |

---

## Hardware Working Status

| Hardware / Feature | Status | Notes |
| :--- | :--- | :--- |
| **Display / Touchscreen** | Working | Full resolution, multi-touch responsive |
| **Lomiri UI / Compositor** | Working | Native Wayland via `lomiri-system-compositor` |
| **GPU Acceleration** | Working | Mali-G57 MC2 via libhybris (EGL/GLES, 60fps Chromium shim, hardware Vulkan 1.1 ICD) |
| **Battery & Power Management** | Working | Accurate fuelgauge reporting via UPower BMS filter shim |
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

1. **Dual-Boot Architecture**:
   - Primary installation operates on active Slot A without modifying Slot B.
   - Slot B remains intact as a clean stock HyperOS fallback slot.
   - Automatically handles stock boot image backup (`boot_stock.img`) in `/sdcard/.backup` while preserving `vendor_boot` (custom recovery) and stock `dtbo`.

2. **Tanzanite Switcher App (`switcher-app`)**:
   - Android application built with Jetpack Compose & Miuix KMP.
   - One-tap switching between Android (HyperOS) and Ubuntu Touch.
   - Adaptive launcher icon fitted for HyperOS squircle geometry.
   - Device and partition status dashboard with execution log.
   - About screen with Ubuntu branding and community links.

3. **Flashable Recovery Installer**:
   - Standalone TWRP/OrangeFox recovery flashable zip (`tanzanite-halium.zip`) with dynamic A/B slot detection.
   - Strict kernel baseline validation enforcing Linux 5.10.xxx (aborts on Linux 6.12.xxx to prevent device hardbrick).
   - Direct Update mode automatically preserves existing `/data/ubuntu` rootfs, user data, and personal apps while upgrading the kernel, preloader, and device system overlay without wiping.
   - Automatic vendor fstab patching for unencrypted ext4 userdata.
   - Full AVB verification handling (`vbmeta`, `vbmeta_system`, `vbmeta_vendor`).
   - Integrated Preloader Engineering flashing with interactive skip detection (preserves stock `lk`, `dtbo`, and `vendor_boot`).
   - Terminal status display with creator and support links.

> [!CAUTION]
> **Kernel Version Compatibility (Hardbrick Warning)**:
> Tanzanite Halium ONLY supports the Linux 5.10.xxx kernel baseline. If your device is running newer firmware with Linux 6.12.xxx, flashing this port WILL permanently hardbrick the device due to incompatible preloader and vendor hardware drivers. You must downgrade to Android 12-14 stock firmware (kernel 5.10.xxx) before flashing.

4. **Rootfs & Subdir Dual-Boot**:
   - Boots Ubuntu Touch rootfs from `/data/ubuntu` on the userdata partition.
   - Pre-configured fixes for HyperOS `/sdcard` storage permissions and Ubuntu Touch `apt` sandbox compatibility.

---

## Installation and Flashing Guide

Simple step-by-step guides:
- [Panduan Flashing (Bahasa Indonesia)](docs/FLASHING_GUIDE_id.md)
- [English Flashing Guide](docs/FLASHING_GUIDE_en.md)

Quick overview (clean flash):
1. Boot into OrangeFox/TWRP and make sure **Slot A** is active.
2. Flash `Format-Data-Ext4-Tanzanite.zip`, then **Reboot > Recovery**.
3. Flash `tanzanite-ut24.04-halium12-*.zip`, then **Reboot System** into Ubuntu Touch 24.04 (Noble).
4. **Switch OS anytime**:
   - Ubuntu Touch -> Android: run `sudo boot-to-android` in Terminal.
   - Android -> Ubuntu Touch: open **Tanzanite Switcher** and tap *Switch to Ubuntu Touch*.

---

## Repository Layout

- [`deviceinfo`](deviceinfo): Halium 12 device configuration for Redmi Note 14 4G.
- [`switcher-app/`](switcher-app): Android dual-boot switcher app (Jetpack Compose + Miuix).
- [`flashable_zips/`](flashable_zips): Template scripts and binaries for the recovery installer.
- [`overlay/`](overlay): Ubuntu Touch rootfs overlay files (drivers, audio, graphics, Vulkan ICD, udev rules).
- [`ramdisk-overlay/`](ramdisk-overlay): Boot ramdisk modifications.
- [`vendor-ramdisk-overlay/`](vendor-ramdisk-overlay): Prebuilt MediaTek vendor kernel modules (387 modules including `vendor_dlkm`).
- [`scripts/`](scripts): Tooling and hardware consistency checkers (`check_modules.sh`, `check_device_config.sh`, etc.).
- [`docs/`](docs): Technical documentation and troubleshooting guides:
  - [`BOOTLOADER_AVB_LK.md`](docs/BOOTLOADER_AVB_LK.md): Technical analysis of MT6789 boot security and Preloader Engineering + disabled AVB architecture.
  - [`MODULE_AUDIT.md`](docs/MODULE_AUDIT.md): Technical audit of vendor kernel modules, GKI `vendor_dlkm`, and peripheral subsystems.
  - [`FLASHING_GUIDE_en.md`](docs/FLASHING_GUIDE_en.md): Beginner-friendly flashing and dual-boot guide (English).
  - [`FLASHING_GUIDE_id.md`](docs/FLASHING_GUIDE_id.md): Panduan flashing dan dual-boot singkat (Bahasa Indonesia).
  - [`TROUBLESHOOTING_SDCARD_APT.md`](docs/TROUBLESHOOTING_SDCARD_APT.md): Resolution guide for HyperOS storage permissions and Ubuntu Touch `apt` sandbox.

---

## Attribution & Credits

- Port maintainer and dual-boot ecosystem: [iprjkt](https://github.com/iprjkt)
- Audio DSP configuration, 48kHz policy pinning, Aurisys SMARTPA playback fix, vendor_dlkm module auditing, and hardware validation scripts adapted from work by [itswill00](https://github.com/itswill00/tanzanite-ubuntu-touch), used under the Apache-2.0 license.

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
