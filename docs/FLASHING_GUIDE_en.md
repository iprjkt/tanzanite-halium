# Ubuntu Touch Install Guide (Redmi Note 14 4G / Tanzanite)

> **Other language**: [Bahasa Indonesia](FLASHING_GUIDE_id.md)

Simple guide to install **Ubuntu Touch 24.04 (Noble)** dual-boot alongside **HyperOS / Android** on the Redmi Note 14 4G (`tanzanite`).

> [!CAUTION]
> **CHECK YOUR KERNEL VERSION FIRST (HARDBRICK RISK)!**
> This port **ONLY** supports HyperOS with Linux kernel **5.10.xxx** (check *Settings > About phone > Detailed info & specs > Kernel version*).
> If your phone runs kernel **6.12.xxx**, **DO NOT FLASH** or it will hardbrick. Downgrade to Android 14 stock firmware (kernel 5.10.xxx) first.

> [!WARNING]
> **BACK UP YOUR DATA!** A fresh install erases everything on internal storage. Copy photos and important files to a PC or MicroSD card first.

---

## What You Need

**Phone requirements:**
- Redmi Note 14 4G (`tanzanite`) with an unlocked bootloader (UBL).
- **OrangeFox Recovery** (or TWRP) installed.
- (Optional, to switch back from Android to Ubuntu Touch) **KernelSU** or **Magisk** root on HyperOS.

**3 files to download** (put on a **MicroSD card / USB OTG**, or keep on your PC):
1. `Format-Data-Ext4-Tanzanite.zip` - formats internal storage to ext4.
2. `tanzanite-ut24.04-halium12-*.zip` - main Ubuntu Touch installer zip.
3. `TanzaniteSwitcher-v1.0.0.apk` - Android app for 1-tap OS switching.

---

## Fresh Install (Clean Flash)

1. **Boot into Recovery**
   Power off the phone, then hold **Power + Volume Up** until OrangeFox / TWRP opens.

2. **Make Sure Slot A Is Active**
   Open the **Reboot** menu and check the active slot.
   - If it already says **Slot A**, continue to step 3.
   - If it says **Slot B**, switch to **Slot A**, then tap **Reboot > Recovery**.

3. **Format Storage to ext4**
   - Go to **Install** (or use **ADB Sideload** from PC) -> select `Format-Data-Ext4-Tanzanite.zip` -> swipe to flash.
   - When done, **you MUST tap Reboot > Recovery**.
   *(Note: do not format manually from OrangeFox's Wipe menu because it often fails. Flashing this zip handles it cleanly.)*

4. **Flash the Ubuntu Touch Installer**
   - If the file is on your PC, push it over USB:
     ```bash
     adb push tanzanite-ut24.04-halium12-*.zip /sdcard/
     ```
     *(Or select it directly from MicroSD / OTG in Recovery).*
   - Select `tanzanite-ut24.04-halium12-*.zip` -> swipe to flash.
   - Wait 2-3 minutes for it to finish. If a prompt appears on screen, follow the Volume button instructions.

5. **Reboot & First Setup**
   - Once you see `Patching completed successfully!`, tap **Reboot System**.
   - The phone will boot into Ubuntu Touch. Follow the on-screen setup (language, Wi-Fi, PIN/password).
   - Default username: `phablet`.

---

## Updating Without Wiping Data

Already running Ubuntu Touch and want to install a newer build?
1. Boot into Recovery (**Power + Volume Up**).
2. Flash the new `tanzanite-ut24.04-halium12-*.zip` directly (**DO NOT** flash `Format-Data-Ext4`).
3. Tap **Reboot System**. Your data and apps stay intact.

---

## Switching Between OSes (Dual-Boot)

- **Ubuntu Touch -> Android (HyperOS):**
  Open the **Terminal** app and run:
  ```bash
  sudo boot-to-android
  ```
- **Android (HyperOS) -> Ubuntu Touch:**
  Install and open [TanzaniteSwitcher-v1.0.0.apk](../TanzaniteSwitcher-v1.0.0.apk) -> grant root -> tap **Switch to Ubuntu Touch**.

---

## Common Issues

- **Gallery / internal storage not accessible in HyperOS:**
  Install `Tanzanite-HyperOS-SDCard-Fix-KSU.zip` inside **KernelSU / Magisk** (or flash it in OrangeFox), then reboot.
- **Deep technical troubleshooting:** See [TROUBLESHOOTING_SDCARD_APT.md](TROUBLESHOOTING_SDCARD_APT.md) and [BOOTLOADER.md](BOOTLOADER.md).

---

## Community & Support

- Telegram Group: [https://t.me/idiscuss1](https://t.me/idiscuss1)
- Maintainer Contact: [https://t.me/anotherside551](https://t.me/anotherside551)
- Support / Donation: [https://sociabuzz.com/fxxyz73/tribe](https://sociabuzz.com/fxxyz73/tribe)
