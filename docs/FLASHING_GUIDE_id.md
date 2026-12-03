# Panduan Install Ubuntu Touch (Redmi Note 14 4G / Tanzanite)

> **Bahasa lain**: [English](FLASHING_GUIDE_en.md)

Panduan singkat untuk memasang **Ubuntu Touch 24.04 (Noble)** dual-boot bareng **HyperOS / Android** dengan menu boot **GNU GRUB 2** bawaan di Redmi Note 14 4G (`tanzanite`).

> [!CAUTION]
> **WAJIB CEK VERSI KERNEL DULU (RISIKO MATOT / HARDBRICK)!**
> Port ini **HANYA** untuk HyperOS dengan kernel **5.10.xxx** (cek di *Setelan > Tentang ponsel > Info detail & spesifikasi > Versi kernel*).
> Jika kernel kamu **6.12.xxx**, **JANGAN FLASH** karena HP bisa mati total. Downgrade dulu ke firmware Android 14 (kernel 5.10.xxx).

> [!WARNING]
> **BACKUP SEMUA DATA!** Proses install baru akan menghapus seluruh foto, chat, dan isi memori internal. Pindahkan dulu ke PC atau kartu SD.

---

## Yang Perlu Disiapkan

**Syarat HP:**
- Redmi Note 14 4G (`tanzanite`), bootloader sudah unlock (UBL).
- Sudah terpasang **OrangeFox Recovery** (atau TWRP).

**2 File yang Diunduh** dari [GitHub Releases](https://github.com/iprjkt/tanzanite-halium/releases/latest) (simpan di **MicroSD / Flashdisk OTG**, atau siapkan di PC):
1. `Format-Data-Ext4-Tanzanite.zip` - untuk format memori internal ke ext4.
2. `tanzanite-ut24.04-halium12-v2.0.0-*.zip` - file installer utama Ubuntu Touch (sudah termasuk kernel `EvernightKernel-2.0-Unified` + menu dual-boot GNU GRUB 2).

*(Opsional: unduh juga `Tanzanite-HyperOS-SDCard-Fix-KSU.zip` jika butuh perbaikan akses galeri / `/sdcard` di HyperOS. Aplikasi `TanzaniteSwitcher.apk` **sudah tidak diperlukan** karena perpindahan OS sekarang langsung lewat menu boot GNU GRUB 2.)*

---

## Cara Install Baru (Clean Flash)

1. **Masuk Recovery**
   Matikan HP, lalu tahan **Power + Volume Atas** sampai masuk OrangeFox / TWRP.

2. **Pastikan Aktif di Slot A**
   Buka menu **Reboot** -> lihat tulisan slot aktif.
   - Kalau sudah **Slot A**, lanjut ke langkah 3.
   - Kalau masih **Slot B**, tap **Slot A** lalu pilih **Reboot > Recovery**.

3. **Format Memori ke ext4**
   - Pilih **Install** (atau **ADB Sideload** dari PC) -> pilih `Format-Data-Ext4-Tanzanite.zip` -> geser untuk flash.
   - Setelah selesai, **WAJIB pilih Reboot > Recovery** dulu!
   *(Catatan: jangan format manual lewat menu Wipe di OrangeFox karena sering error. Cukup flash zip ini saja.)*

4. **Flash Installer Ubuntu Touch**
   - Kalau file belum ada di HP, kirim dari PC lewat kabel USB:
     ```bash
     adb push tanzanite-ut24.04-halium12-v2.0.0-*.zip /sdcard/
     ```
     *(Atau langsung pilih dari MicroSD / OTG di menu Recovery).*
   - Pilih file `tanzanite-ut24.04-halium12-v2.0.0-*.zip` -> geser untuk flash.
   - Tunggu proses selesai (sekitar 2-3 menit). Kalau muncul pilihan di layar recovery, ikuti petunjuk tombol Volume yang tampil.

5. **Reboot & Setup Awal**
   - Setelah muncul tulisan selesai (`Patching completed successfully!`), pilih **Reboot System**.
   - Menu **GNU GRUB 2** akan tampil dengan hitungan mundur 5 detik lalu otomatis masuk ke **Ubuntu Touch 24.04 (Noble)**.
   - Selesaikan setup awal (bahasa, Wi-Fi, PIN/password). Username default: `phablet`.

---

## Cara Update (Tanpa Hapus Data)

Sudah terpasang Ubuntu Touch dan mau update ke build terbaru?
1. Masuk Recovery (**Power + Volume Atas**, atau pilih **OrangeFox Recovery** langsung dari menu GRUB).
2. Langsung flash `tanzanite-ut24.04-halium12-*.zip` versi baru (**JANGAN** flash `Format-Data-Ext4`).
3. Pilih **Reboot System**. Semua data dan aplikasi tetap aman.

---

## Cara Pindah-Pindah OS (Menu Boot GNU GRUB 2)

Tidak perlu aplikasi switcher atau perintah terminal lagi. Cukup **reboot** HP, maka menu **GNU GRUB 2** hitam-putih akan muncul otomatis saat booting:

- **Volume Atas / Volume Bawah**: Pindah pilihan (otomatis menghentikan hitungan mundur 5 detik).
- **Power**: Langsung boot ke pilihan yang disorot:
  - `Ubuntu Touch 24.04 (Noble)` (default auto-boot)
  - `Android (HyperOS)` (sudah termasuk root **ReSukiSU + SUSFS v2.3.0** built-in, tanpa LKM)
  - `OrangeFox Recovery`
  - `Reboot to Fastboot`
  - `System shutdown`

---

## Masalah Umum

- **Galeri / penyimpanan internal tidak kebaca di HyperOS:**
  Install aplikasi manager **ReSukiSU** di HyperOS (root sudah tertanam langsung di kernel), lalu pasang modul `Tanzanite-HyperOS-SDCard-Fix-KSU.zip` di dalam ReSukiSU dan reboot.
- **Detail teknis lanjutan:** Lihat [TROUBLESHOOTING_SDCARD_APT.md](TROUBLESHOOTING_SDCARD_APT.md) dan [BOOTLOADER.md](BOOTLOADER.md).

---

## Bantuan & Komunitas

- Grup Telegram: [https://t.me/idiscuss1](https://t.me/idiscuss1)
- Kontak Maintainer: [https://t.me/anotherside551](https://t.me/anotherside551)
- Donasi / Dukungan: [https://sociabuzz.com/fxxyz73/tribe](https://sociabuzz.com/fxxyz73/tribe)
