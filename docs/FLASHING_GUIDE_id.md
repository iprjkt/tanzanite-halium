# Panduan Install Ubuntu Touch (Redmi Note 14 4G / Tanzanite)

> **Bahasa lain**: [English](FLASHING_GUIDE_en.md)

Panduan singkat untuk memasang **Ubuntu Touch 24.04 (Noble)** dual-boot bareng **HyperOS / Android** di Redmi Note 14 4G (`tanzanite`).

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
- (Opsional, buat balik dari Android ke Ubuntu Touch) Root **KernelSU** atau **Magisk** di HyperOS.

**3 File yang Diunduh** (simpan di **MicroSD / Flashdisk OTG**, atau siapkan di PC):
1. `Format-Data-Ext4-Tanzanite.zip` - untuk format memori internal ke ext4.
2. `tanzanite-ut24.04-halium12-*.zip` - file installer utama Ubuntu Touch.
3. `TanzaniteSwitcher-v1.0.0.apk` - aplikasi Android untuk pindah OS sekali klik.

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
     adb push tanzanite-ut24.04-halium12-*.zip /sdcard/
     ```
     *(Atau langsung pilih dari MicroSD / OTG di menu Recovery).*
   - Pilih file `tanzanite-ut24.04-halium12-*.zip` -> geser untuk flash.
   - Tunggu proses selesai (sekitar 2-3 menit). Kalau muncul pilihan di layar recovery, ikuti petunjuk tombol Volume yang tampil.

5. **Reboot & Setup Awal**
   - Setelah muncul tulisan selesai (`Patching completed successfully!`), pilih **Reboot System**.
   - HP akan masuk ke Ubuntu Touch. Selesaikan setup awal (bahasa, Wi-Fi, PIN/password).
   - Username default: `phablet`.

---

## Cara Update (Tanpa Hapus Data)

Sudah terpasang Ubuntu Touch dan mau update ke build terbaru?
1. Masuk Recovery (**Power + Volume Atas**).
2. Langsung flash `tanzanite-ut24.04-halium12-*.zip` versi baru (**JANGAN** flash `Format-Data-Ext4`).
3. Pilih **Reboot System**. Semua data dan aplikasi tetap aman.

---

## Cara Pindah-Pindah OS (Dual-Boot)

- **Dari Ubuntu Touch ke Android (HyperOS):**
  Buka aplikasi **Terminal**, ketik lalu Enter:
  ```bash
  sudo boot-to-android
  ```
- **Dari Android (HyperOS) ke Ubuntu Touch:**
  Install & buka [TanzaniteSwitcher-v1.0.0.apk](../TanzaniteSwitcher-v1.0.0.apk) -> izinkan root -> tekan **Switch to Ubuntu Touch**.

---

## Masalah Umum

- **Galeri / penyimpanan internal tidak kebaca di HyperOS:**
  Pasang modul `Tanzanite-HyperOS-SDCard-Fix-KSU.zip` lewat aplikasi **KernelSU / Magisk** (atau flash lewat OrangeFox), lalu reboot.
- **Detail teknis lanjutan:** Lihat [TROUBLESHOOTING_SDCARD_APT.md](TROUBLESHOOTING_SDCARD_APT.md) dan [BOOTLOADER.md](BOOTLOADER.md).

---

## Bantuan & Komunitas

- Grup Telegram: [https://t.me/idiscuss1](https://t.me/idiscuss1)
- Kontak Maintainer: [https://t.me/anotherside551](https://t.me/anotherside551)
- Donasi / Dukungan: [https://sociabuzz.com/fxxyz73/tribe](https://sociabuzz.com/fxxyz73/tribe)
