# Changelog

All notable changes to this port are documented here.

Format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), versioning follows
[Semantic Versioning](https://semver.org/spec/v2.0.0.html) with the bump rules described in
[`docs/VERSIONING.md`](docs/VERSIONING.md).

Artifacts are named `tanzanite-ut<UT>-halium<H>-v<version>-<date>-<commit>.zip`. Only the newest
artifact is linked from the README; older ones remain under their release tags.

## [2.0.3] - 2026-12-14

Desktop/UX polish, Maliit OSK overhaul, browser audio/input fixes, OLED rounded-corner safe insets, and clean-install installer reliability release.

### Added

- **Floating draggable landscape Maliit OSK with static GPU backdrop blur**:
  - `overlay/system/usr/share/maliit/plugins/lomiri-keyboard/Keyboard.qml`: Gboard-style floating keyboard in landscape with drag handle pill (double-tap to recenter), dock/float toggle, hide button, and click-through outside the keyboard area.
  - `overlay/system/usr/share/lomiri/Shell.qml` & `Components/InputMethod.qml`: One-shot half-res static `ShaderEffectSource` + `FastBlur` behind the OSK with rounded `OpacityMask` corners in floating mode (zero continuous blur overhead).
  - `overlay/system/usr/local/lib/libmaliit_floating_area.so` (`maliit-server.service.d/10-floating-area.conf`): `LD_PRELOAD` shim reporting an empty `keyboardRectangle` to client apps in floating mode so Terminal and Qt apps are not squished vertically.
- **Maliit XIM bridge for XWayland apps (`maliit-xim-bridge`)**:
  - Connects Firefox, Chromium, and Telegram Web text fields to `maliit-server` with XInput2 focus recovery, lazy attach to running `Xwayland` (prevents premature socket activation at boot), and negative X11 window coordinate clamping in landscape.
- **Firefox XWayland/HiDPI & SwComposite performance config**:
  - `overlay/system/etc/firefox/policies/policies.json` & `overlay/system/etc/profile.d/zz-firefox-xwayland.sh`: Tuned `devPixelsPerPx` (`1.65`) and software WebRender/Telegram Web CPU optimizations.
- **PulseAudio media-role volume/mute sync (`pulse-role-volume-sync`)**:
  - Real-time P2P D-Bus daemon syncing Lomiri `multimedia` volume and mute state to Firefox (`cubeb-output-v1`) and Chromium playback streams.
- **OLED rounded-corner safe insets for Lomiri Panel and Setup Wizard**:
  - `Panel/Panel.qml` & `Panel/PanelMenu.qml`: Safe horizontal insets (`2.5gu` left, `2.5gu + 5px` right) so top window controls and status bar indicators clear the curved OLED corners.
  - `Wizard/Page.qml`: Safe top-right status bar inset plus taller bottom `Back`/`Next` button bar (`6gu`) with horizontal (`4gu`) and bottom (`2.5gu`) safe-area insets.

### Fixed

- **Maliit OSK hidden/unresponsive in Desktop (Windowed) Mode**:
  - `OrientedShell.qml`: Stopped forcing `com.lomiri.keyboard.maliit disable-height=true` in desktop scenario.
- **Recovery installer Clean Install vs Direct Update prompt and `/home/phablet` provisioning**:
  - Removed timeout countdown from the Volume UP (Clean Install) / Volume DOWN (Direct Update) prompt and added full `/data/user-data` (`/home/phablet`) wipe on Clean Install.
  - Stopped creating empty `/data/user-data` / `/data/system-data` after wipe and pre-populated `/data/user-data/phablet` (`32011:32011`, mode `750`) directly from `/data/ubuntu/home` so Clean Install boots directly into Setup Wizard without LightDM lockscreen password failure.

---

## [2.0.2] - 2026-12-06

Kernel filesystem expansion release (`5.10.269-EvernightKernel-2.0-Unified`).

### Added

- **Additional built-in kernel filesystems (`EvernightKernel-2.0-Unified`)**:
  - **APFS (`CONFIG_APFS_FS=y`)** via in-tree `linux-apfs-rw` (`e9bd164`, read-only default).
  - **ISO9660 (`CONFIG_ISO9660_FS=y`, `CONFIG_JOLIET=y`, `CONFIG_ZISOFS=y`)** and **UDF (`CONFIG_UDF_FS=y`)** for optical/ISO image mounting.
  - **SquashFS (`CONFIG_SQUASHFS=y`)** with `XATTR`, `ZLIB`, `LZ4`, `LZO`, `XZ`, `ZSTD`, and `DECOMP_MULTI_PERCPU`.
  - **OverlayFS (`CONFIG_OVERLAY_FS=y`)** verified enabled.

---

## [2.0.1] - 2026-12-05

Hotfix release addressing fresh-install `extrausers` 0-byte lockscreen/auth corruption, GRUB
Recovery entry boot target, and `sudo` / `usb-moded` hardening.

### Fixed

- **0-byte `/data/system-data/var/lib/extrausers/*` on fresh install (missing `phablet` user,
  un-unlockable lockscreen, PAM/AccountsService auth failure, ADB disabled)**:
  - Pre-populated `/data/system-data/var/lib/extrausers` from base rootfs with verified ownership
    (`0:0` for `passwd`/`group`, `0:42` for `shadow`/`gshadow`) and `sync` during Recovery flash
    in `update-binary.template.sh`.
  - Added `sync` after writable-path `transition` copy plus automatic self-healing in
    `scripts/halium` (`boot_dualboot_grub.img`) whenever `/var/lib/extrausers/passwd` is 0 bytes.
- **GNU GRUB 2 `OrangeFox Recovery` option booting Android instead of Recovery**:
  - Updated `tools/bootmenu/bootmenu_init.c` so selecting `OrangeFox Recovery` triggers
    `SYS_reboot(..., "recovery")` instead of chaining `/system/bin/init` under normal boot's
    `androidboot.force_normal_boot = "1"` bootconfig.
- **Native UT 24.04 `usb-moded` & hardened passwordless `sudo`**:
  - Removed stale Focal `0.86.0+mer64` `overlay/system/usr/sbin/usb_moded` so UT 24.04 Noble's
    native `0.86.0+mer69` runs (keeping `USB_MODED_ARGS=-r` for emergency SSH rescue).
  - Upgraded `phablet` sudoers rule to `phablet ALL=(ALL:ALL) NOPASSWD: ALL` and enforced
    `0440` `0:0` permissions in `build_zip_local.sh` and `update-binary.template.sh`.

---

## [2.0.0] - 2026-12-03

Major upgrade to **Ubuntu Touch 24.04 (Noble)** with **EvernightKernel-2.0-Unified** and an embedded
classic PC **GNU GRUB 2** framebuffer dual-boot menu for zero-reboot switching between Ubuntu Touch,
HyperOS (with built-in ReSukiSU + SUSFS v2.3.0 root), and OrangeFox Recovery.

### Added

- **Classic PC GNU GRUB 2 dual-boot menu (`tools/bootmenu/`)**: Standalone ~58 KB static aarch64
  stage-1 `/init` with monochrome VGA `/dev/fb0` UI, `finit_module` loader (including
  `clk-mt6789-bus.ko` for Vol+/Power via `mtk-pmic-keys`), streaming `xz-embedded` + `ARM64 BCJ`
  + `cpio` extractor, and a 2.4 KB minimal `libm-2.24.so` keeping the LZ4 ramdisk at ~3.22 MB
  (under MTK LK's 64 MB combined initrd ceiling with OrangeFox `vendor_boot`).
- **Unified Kernel (`5.10.269-EvernightKernel-2.0-Unified`)**: Built-in non-LKM ReSukiSU + SUSFS
  v2.3.0 (SELinux Enforcing) alongside Halium AppArmor, `simplefb`, `VT`, and `BT_HCIVHCI`/`BNEP`,
  with the KSU safe mode Vol- threshold raised to 10 presses so GRUB navigation does not trigger
  safe mode.
- **Hardware Mali-G57 Vulkan 1.1 ICD bridge (`tools/vulkan-hybris/`)** and **60fps Chromium
  ANGLE/GLES async BGRA PBO shim (`tools/chromium-egl/`)** plus `gl4es` OpenGL/EGL acceleration.
- **DSU compatibility (`userdata_wrap`)** for unencrypted ext4 userdata.

### Fixed

- Upgraded base rootfs to Ubuntu Touch 24.04 Noble (`ut24.04`) and updated beginner flashing guides.
- Fixed cellular signal and data indicator icons (oFono IRadio 1.4).
- Fixed screen brightness delay (removed invalid LED sysfs path, ordered `repowerd` after `sensorfwd`).
- Fixed `Format-Data-Ext4-Tanzanite.zip` on 256 GB+ storage and internal-storage flashes.
- Fixed Xwayland right-side touch/mouse dead zone in landscape mode and MediaTek `fuelgauged` SOC reporting.
- Fixed fresh-install Mir compositor crash, OSK (`maliit-server`) Wayland crash, and Aurisys SmartPA audio pipeline.

---

## [1.1.1] — 2026-10-30

Hotfix from the first on-device test of 1.1.0. Torch and vibration verified working; audio did
not survive contact with the hardware — PulseAudio aborted in a loop.

### Fixed

**PulseAudio no longer crash-loops on speaker playback.** The stock
`aurisys_config.xml` runs `aurisys_demo` + `sia81xx_sixth` in the SMARTPA scenario; on Ubuntu
Touch that chain aborts PulseAudio with a SIGBUS through libhybris before one frame is written.
The scenario now runs `misoundcrossfade` + `misound` (the proven `PLAYBACK_NORMAL` chain), while
the kernel `snd_soc_sipa` driver keeps powering the SiA amplifier. On-device evidence, diagnosis
and A/B steps: [`docs/releases/v1.1.1.md`](docs/releases/v1.1.1.md).

### Known issues

- Camera still crash-loops (`camerahalserver` signal 6 every ~5 s). Next in line.
- `audio_policy_configuration.xml` is still the hand-written file; to be replaced with the stock
  one once audio is confirmed working.

---

## [1.1.0] — 2026-10-29

First versioned release. The port built and installed, but audio was degraded, the torch and
vibration did nothing, and the camera crashed on open. All four are addressed.

### Fixed

**Camera no longer crashes on open.** The entire ISP pipeline was absent — `camera_isp`,
`camera_mem`, `imgsensor_isp6s`, `camera_eeprom`, `camera_dip_isp6s`, `camera_rsc_isp60`,
`camera_fdvt_isp51`, `mtk-composite`, plus autofocus (`mainaf`, `main2af`, `main3af`, `subaf`,
`sub2af`) and `sensorhub`. Without `mtk-composite` no `/dev/mtk_cam*` node exists at all, so the
HAL dereferenced a null device handle instead of failing cleanly.

**Audio no longer thin or distorted.** The MT6789 DSP chain was missing: `snd-soc-mt6789-afe`,
`snd-soc-mt6366`, `mt6789-mt6366`, `audio_ipi`, `adsp`, `snd-soc-audiodsp-common`,
`mtk-scp-audio`. PulseAudio had been falling back to a generic PCM route with no Aurisys
processing and no smartpa initialisation. The audio policy also advertised 44100 Hz on 39 profiles
while the droid card was forced to 48000, causing a CPU resample that the missing DSP would
normally have handled; the policy is now 48000 only.

**Torch works.** `flashlight`, `flashlights-mt6789-o7` and `mtk-pwm` were missing, so
`/sys/class/flashlight_core` never existed and the bridge daemon's writes silently failed. The
bridge also now probes five candidate node names and two write formats, and logs failures through
syslog instead of returning silently.

**Vibration works.** This was never a module bug: `regulator-vibrator.ko` was shipped and loaded.
`hfd-service` probes binder AIDL/HIDL, then `/sys/class/leds/vibrator`, then
`/sys/class/timed_output/vibrator`, then force-feedback, then falls back to `VibratorDummy` which
ignores everything. `usable()` calls `access()`, which failed without a udev rule, so the dummy
backend was selected. udev rules for `timed_output`, `leds/vibrator`, `leds`, `flashlight_core` and
`backlight` were added.

**Boot has a console.** `console=tty0` was absent from the kernel cmdline; UBports requires it and
without it a failed boot produces no output at all.

**Module loading is consistent.** `modules.load` named 184 entries while 207 files shipped, so 23
drivers were never loaded. It is now generated from the shipped set (385 entries, matching 385
files). `modules-load.d/tanzanite.conf` listed 174 modules of which 150 had no file, producing a
boot-time error for each; it is now generated and contains only the two that are valid.

### Added

- 178 vendor kernel modules recovered from the `vendor_dlkm` partition inside `super.img` of
  official firmware `OS2.0.214.0.VOGEUXM`, bringing the shipped set from 207 to 385
- Stock `aurisys_config.xml` (28.8 KB, replacing a 4.4 KB file that named an amplifier the device
  does not have), its 110 `audio_param` files, SiA81xx tuning data, and the lib/lib64 DSP libraries
- `scripts/check_modules.sh` — cross-checks the three module lists and verifies seven
  hardware-critical module groups
- `scripts/check_device_config.sh` — verifies cmdline requirements, sysfs paths against shipped
  drivers, audio sample rates, Aurisys payload paths and the vibrator backend
- `scripts/extract_firmware_modules.sh` — pulls modules out of an official fastboot package
- `scripts/sync_modules_load.sh`, `scripts/sync_modules_load_conf.sh` — regenerate the load lists
  from the files on disk, with `--check` modes for CI
- `scripts/publish_artifact.sh` — uploads the zip and rewrites every recorded checksum and link
  from the actual file
- `scripts/build_zip_local.sh` — assembles the recovery installer, now versioned
- GitHub Actions workflow running all consistency checks on every push
- `docs/MODULE_AUDIT.md`, `docs/VERSIONING.md`, `docs/BINARIES.md`, `docs/BUILD_NOTES.md`
- Build manifest inside the zip (`META-INF/tanzanite/build.prop`), recorded by the installer at
  `/data/ubuntu/etc/tanzanite-build.prop`

### Changed

- Artifact naming: `tanzanite-ut20.04-halium12-v1.1.0-<date>-<commit>.zip`, with `.sha256` and
  `.buildinfo` companions, and a `-dirty` suffix when built from a modified tree
- Rootfs URL switched from the dead `focal-hybris-rootfs-arm64` CI job to the official
  `ubuntu-touch-rootfs/job/ubports/focal` artifact
- `.gitattributes` marks vendor binaries and MTK audio payloads as non-text, so CRLF line endings
  in the tuning data are never normalised

### Known limitations

- **Not verified on hardware.** The four repaired features are verified structurally — modules
  present and loadable per `modules.load`, every path the audio config references exists — but
  driver binding and end-to-end function have not been observed on a device.
- **`systempart` is not set**, so the installer provisions `/data/ubuntu` rather than using
  system-as-root. Switching requires a rebuild with `systempart=` in the cmdline and
  `deviceinfo_use_overlaystore="true"`.
- **Firmware lock-in:** built against `OS2.0.214.0.VOGEUXM`. HyperOS 3.x uses a different kernel
  (6.12) and must be downgraded first.
- Xiaomi has not released kernel source for tanzanite; the kernel is `iprjkt/evernight-gki` GKI
  5.10 with AppArmor enabled.

### Verification performed

```
vendor_boot cmdline   console=tty0 bootopt=64S3,32N2,64N2   (header v4)
vendor_boot ramdisk   385 .ko files, modules.load 385 entries
device tarball        45.5 MB (was 38.5 MB; the delta is the module payload)
overlay               aurisys_config.xml 28.8 KB, 110 audio_param files,
                      9 DSP libraries (lib + lib64)
check_modules.sh      all module lists consistent, 7/7 hardware groups ok
check_device_config   8/8 checks pass
```

### Artifact

| | |
|---|---|
| File | `tanzanite-ut20.04-halium12-v1.1.0-20261029-b4e45b1.zip` |
| Size | 978,637,422 bytes (933 MiB) |
| SHA-256 | `99b429d6292f8220ed25065e1dd70dd6432447505dd04c4a8a681924cd1d9aca` |
| MD5 | `23f604a1947f9cc29f07a31cd84bb889` |
| Kernel | 5.10.269-EvernightKernel-1.1 |
| Modules | 385 |

---

## Pre-release history

Before 1.1.0 the port was unversioned. Two unversioned builds were produced during development and
are superseded:

- `tanzanite-halium.zip` (962,716,095 B, sha256 `18393dd1…c402`) — first successful build from
  scratch, before any bug fixes
- `tanzanite-halium.zip` (963,251,086 B, sha256 `e2b6dbf4…b3b4`) — rebuild with the module load
  list and udev fixes, before the missing drivers were recovered

Both are obsolete. Use 1.1.0.
