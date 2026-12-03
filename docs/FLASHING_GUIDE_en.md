# Ubuntu Touch Install Guide (Redmi Note 14 4G / Tanzanite)

> **Other language**: [Bahasa Indonesia](FLASHING_GUIDE_id.md)

Simple guide to install **Ubuntu Touch 24.04 (Noble)** dual-boot alongside **HyperOS / Android** with the built-in **GNU GRUB 2** boot menu on the Redmi Note 14 4G (`tanzanite`).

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

**2 files to download** from [GitHub Releases](https://github.com/iprjkt/tanzanite-halium/releases/latest) (put on a **MicroSD card / USB OTG**, or keep on your PC):
1. `Format-Data-Ext4-Tanzanite.zip` - formats internal storage to ext4.
2. `tanzanite-ut24.04-halium12-v2.0.0-*.zip` - main Ubuntu Touch installer zip (includes `EvernightKernel-2.0-Unified` + GNU GRUB 2 dual-boot menu).

*(Optional: download `Tanzanite-HyperOS-SDCard-Fix-KSU.zip` too if you plan to use HyperOS and need `/sdcard` gallery access fixed. You do **not** need `TanzaniteSwitcher.apk` anymore because OS switching is now handled directly by the GNU GRUB 2 boot menu.)*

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
     adb push tanzanite-ut24.04-halium12-v2.0.0-*.zip /sdcard/
     ```
     *(Or select it directly from MicroSD / OTG in Recovery).*
   - Select `tanzanite-ut24.04-halium12-v2.0.0-*.zip` -> swipe to flash.
   - Wait 2-3 minutes for it to finish. If a prompt appears on screen, follow the Volume button instructions.

5. **Reboot & First Setup**
   - Once you see `Patching completed successfully!`, tap **Reboot System**.
   - The **GNU GRUB 2** boot menu will appear with a 5-second countdown and automatically boot **Ubuntu Touch 24.04 (Noble)**.
   - Follow the on-screen setup (language, Wi-Fi, PIN/password). Default username: `phablet`.

---

## Updating Without Wiping Data

Already running Ubuntu Touch and want to install a newer build?
1. Boot into Recovery (**Power + Volume Up**, or select **OrangeFox Recovery** from the GRUB menu).
2. Flash the new `tanzanite-ut24.04-halium12-*.zip` directly (**DO NOT** flash `Format-Data-Ext4`).
3. Tap **Reboot System**. Your data and apps stay intact.

---

## Switching Between OSes (GNU GRUB 2 Boot Menu)

No switcher app or terminal command is needed anymore. Simply **reboot** your phone and the **GNU GRUB 2** menu will appear on screen:

- **Volume Up / Volume Down**: Move highlight (also pauses the 5-second auto-boot countdown).
- **Power**: Boot the selected entry immediately:
  - `Ubuntu Touch 24.04 (Noble)` (default auto-boot)
  - `Android (HyperOS)` (comes with built-in **ReSukiSU + SUSFS v2.3.0** root, no LKM needed)
  - `OrangeFox Recovery`
  - `Reboot to Fastboot`
  - `System shutdown`

---

## Common Issues

- **Gallery / internal storage not accessible in HyperOS:**
  Install the **ReSukiSU** manager app on HyperOS (root is already built into the kernel), then flash `Tanzanite-HyperOS-SDCard-Fix-KSU.zip` as a KSU module and reboot.
- **Deep technical troubleshooting:** See [TROUBLESHOOTING_SDCARD_APT.md](TROUBLESHOOTING_SDCARD_APT.md) and [BOOTLOADER.md](BOOTLOADER.md).

---

## Community & Support

- Telegram Group: [https://t.me/idiscuss1](https://t.me/idiscuss1)
- Maintainer Contact: [https://t.me/anotherside551](https://t.me/anotherside551)
- Support / Donation: [https://sociabuzz.com/fxxyz73/tribe](https://sociabuzz.com/fxxyz73/tribe)
