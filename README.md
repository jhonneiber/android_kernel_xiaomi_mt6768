# 🔥 BlazeCore Kernel — Infinix Hot 30 (X6831 / MT6768)

**BlazeCore** is a custom Linux `4.19.325` kernel built from source for the **Infinix Hot 30 (`x6831` / MediaTek Helio G88 `MT6768` / `MT6769H`)**, packaged as both a boot-only **AnyKernel3** flashable ZIP and a ready-to-flash **`boot.img`** for **Android 12 – 18 (A/B)**.

> **Maintainer & Contact (Telegram):** [https://t.me/Jhonneiber18](https://t.me/Jhonneiber18) (`@Jhonneiber18`)

---

## 🛠️ How It Was Built From Scratch (Porting Journey)

Because Infinix did not release a plug-and-play kernel source for `x6831`, every hardware component was audited from the stock device (`4.19.191` kernel binary + stock `dtb` + live `sysfs`) and ported into this `4.19.325` tree:

1. **Display (`ili7807s_fhdp_dsi_vdo_txd`):** Extracted panel timing and init sequence directly from the stock `x6831` kernel binary and registered it into `mt65xx_lcm_list`.
2. **Touchscreen (`ILITEK9882` / `ILI7807` SPI):** Wired the `ILITEK9882` driver to match `mediatek,cap_touch` over SPI and `ILITEK_FW.hex`.
3. **Side Fingerprint (`focaltech_fp`):** Ported from `wu17481748/android_kernel_mtk6853`, updated for `4.19` (`wakeup_source_register`/`unregister`), and matched to `tran,tran_fp` / `focaltech,focaltech_fp`.
4. **Audio & SAR Sensor:** Enabled native `aw87xxx` Smart PA (`CONFIG_SND_SOC_X6831_AW87XXX`) and ported `aw9610x` SAR proximity driver from `Supernote-Ratta/kernel_Nomad_Manta`.
5. **Cameras (`hi5021q_st`, `gc08a3`, `ov8856`):** Ported the 50MP main sensor (`hi5021q_st_mipi_raw`) from `forforksake/android_kernel_samsung_a146p`, fixed sensor ID matching and MT6768 camera power sequences (`imgsensor_cfg_table.c`), and paired it with `gc08a3` and `ov8856`.
6. **Charging, Connectivity, Modem & NFC:** Fixed `rt9471` charger headers for `mt-plat/v1/`, enabled built-in `gen4m` Wi-Fi/BT/WMT (`CONNAC` / `MT6768`), enabled `ccci_md` modem/SIM drivers, and adapted `pn553` NFC to `nxp,pn553` / `mediatek,nfc`.
7. **Automated CI/CD:** Configured GitHub Actions with **AOSP Clang `r383902`** + `ccache` + `magiskboot` (`x86_64`) to auto-publish both AnyKernel3 `.zip` and `boot.img` releases.

---

## ✨ Features & Improvements

- **Upstream Kernel:** Linux `4.19.325` (`-BlazeCore`) compiled with `CC_OPTIMIZE_FOR_SIZE`
- **CPU & GPU Scaling:**
  - `schedutil` default governor (`500–1800 MHz` Little / `850–2000 MHz` Big) with `UCLAMP` & `SCHED_TUNE`
  - **Mali Valhall r32p1** (`mtk_gpufreq`) up to `1000 MHz`
- **Networking:** **TCP BBR** enabled and set as default congestion control (alongside `BIC`, `CUBIC`, `Westwood`, and `HTCP`)
- **Filesystems & ROM Compatibility:**
  - Full **EROFS** support with **ZSTD** compression (for modern ROMs/GSIs)
  - **EXT4** & **F2FS** with native encryption support
  - **exFAT**, **vfat**, **NTFS**, and **SquashFS**
- **SELinux & Extras:**
  - `CONFIG_SECURITY_SELINUX_DEVELOP=y` enabled (`setenforce 0` / `setenforce 1`)
  - `joydev` gamepad/controller support

---

## 📦 Installation & Safety

1. **Always back up `boot_a` and `boot_b`** before flashing.
2. Flash `BlazeCore-x6831-4.19.325-*.zip` in **TWRP / OrangeFox**, or flash `BlazeCore-x6831-4.19.325-*-boot.img` directly to `boot` via **Fastboot / OrangeFox**.
3. Reboot and test.
4. **If you hit a bootloop:** Reboot to Recovery (**Vol Up + Power**) or Fastboot (**Vol Down + Power**), pull `/sys/fs/pstore/console-ramoops*` if available, and restore your `boot` backup.

---

## 💬 Contact & Bug Reports

Have logs (`dmesg` / `ramoops`), bug reports, or feedback?  
Contact me directly on Telegram: **[https://t.me/Jhonneiber18](https://t.me/Jhonneiber18)**
