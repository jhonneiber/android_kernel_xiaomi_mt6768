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

---

## 🐞 How to Collect Debug Logs (For Testers)

If you experience a **bootloop** or a **hardware bug** (Wi-Fi, Bluetooth, camera, fingerprint, charging, NFC, etc.), please package the logs into a single file and send it to **[https://t.me/Jhonneiber18](https://t.me/Jhonneiber18)**.

### Case 1: Bootloop (From TWRP / OrangeFox Terminal or ADB)
Do **not** fully power off the phone (RAM logs will be lost). Hold **Vol Up + Power** to reboot straight into Recovery, then run:
```bash
mkdir -p /tmp/bdebug
mount -t pstore pstore /sys/fs/pstore 2>/dev/null
cp -r /sys/fs/pstore/* /tmp/bdebug/ 2>/dev/null
dmesg > /tmp/bdebug/recovery_dmesg.txt 2>/dev/null
tar -czf /sdcard/BlazeCore_Bootloop_Logs.tar.gz -C /tmp/bdebug .
```
Send `/sdcard/BlazeCore_Bootloop_Logs.tar.gz` before restoring your `boot` backup.

### Case 2: System Boots, But Something Fails (Termux with Root or `adb shell`)
Run this one-liner with `su`:
```bash
su -c 'mkdir -p /data/local/tmp/bdebug && cp -r /sys/fs/pstore/* /data/local/tmp/bdebug/ 2>/dev/null; dmesg > /data/local/tmp/bdebug/dmesg.txt; { uname -a; cat /proc/version; getenforce; getprop ro.product.device; getprop ro.build.version.release; cat /proc/sys/net/ipv4/tcp_congestion_control; ls /sys/class/power_supply/; ls /sys/bus/i2c/devices/; ls /sys/bus/spi/devices/; } > /data/local/tmp/bdebug/sysinfo.txt 2>&1; tar -czf /sdcard/BlazeCore_Debug.tar.gz -C /data/local/tmp/bdebug . && rm -rf /data/local/tmp/bdebug'
```
Send `/sdcard/BlazeCore_Debug.tar.gz` to **[https://t.me/Jhonneiber18](https://t.me/Jhonneiber18)**.

## Testing & Log Collection

See [TESTING.md](TESTING.md) for complete Termux/PC log collection commands (`pstore`, `expdb`, `last_kmsg`, `logcat`), testing checklist, bug report template, and BROM emergency recovery steps.

## Credits & Testers

- **[@Captain_JackTheSparrow](https://t.me/Captain_JackTheSparrow)** — Device testing, ramoops/bootloop logs, and feedback on Infinix Hot 30 (`X6831`)

- **X6831 testing, video & logs (`r43` / `r45` / `expdb.img`):** [@Sorcerer-0](https://github.com/Sorcerer-0)
