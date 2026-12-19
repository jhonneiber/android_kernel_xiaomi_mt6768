# BlazeCore Kernel — Complete Tester Guide, Log Collection & Recovery

Device: **Infinix Hot 30 (`X6831` / `MT6768` / `MT6769H`)**  
Kernel: **BlazeCore Linux 4.19.325**  
Releases: [GitHub Releases](https://github.com/jhonneiber/android_kernel_xiaomi_mt6768/releases)  
Support / Telegram: [@Jhonneiber18](https://t.me/Jhonneiber18)

## 1. Before You Flash (Mandatory)

1. **Know your active slot** (`_a` or `_b`) if your ROM uses A/B partitions.
2. **Back up your current working `boot` partition** from OrangeFox or TWRP (`Backup → Boot`) and copy that backup to your PC or SD card.
   - If you prefer flashing via PC later, keep a copy of the stock/working `boot.img` ready.
3. **Check which file to flash:**
   - `BlazeCore-x6831-4.19.325-rXX.zip` — AnyKernel3 installer (recommended for normal flashing in recovery).
   - `BlazeCore-x6831-4.19.325-rXX-boot-OrangeFox.img` — Boot image repacked with OrangeFox ramdisk.
   - `BlazeCore-x6831-4.19.325-rXX-boot-TWRP.img` — Boot image repacked with TWRP ramdisk.
4. **Do NOT do multiple unnecessary reboots after a bootloop.**
   - As soon as a test kernel bootloops or crashes, go straight back to your working ROM or recovery and pull the logs **first**. A clean reboot can overwrite `console-ramoops-0` and hide the crash.

## 2. Method 1 — Collecting Logs on the Phone (Termux + Root)

### Requirements
- **Termux** installed (F-Droid / GitHub build recommended).
- Working **root access** (Magisk, KernelSU-Next, or APatch).

### Step-by-step instructions
1. Boot back into your working ROM (with root) right after the bootloop/crash.
2. Open **Termux**.
3. If this is your first time using Termux, grant storage access:
```bash
termux-setup-storage
```
   Tap **Allow** when Android prompts you.
4. Copy and paste the **entire block below** and press **Enter**:
```bash
su -c '
OUT=/sdcard/Download/blazecore_logs
rm -rf "$OUT" && mkdir -p "$OUT"
ls -la /sys/fs/pstore/ > "$OUT/pstore_list.txt" 2>&1
cp -a /sys/fs/pstore/* "$OUT/" 2>/dev/null
dd if=/dev/block/by-name/expdb of="$OUT/expdb.img" bs=1M 2>/dev/null
cat /proc/cmdline > "$OUT/cmdline.txt" 2>&1
tr " " "\n" < /proc/cmdline | grep -iE "lcm|bklic|panel|fps|boot|slot" > "$OUT/cmdline_keys.txt" 2>&1
uname -a > "$OUT/uname.txt" 2>&1
cat /proc/last_kmsg > "$OUT/last_kmsg.txt" 2>/dev/null
dmesg > "$OUT/current_dmesg.txt" 2>&1
logcat -b all -d -t 500 > "$OUT/logcat_tail.txt" 2>/dev/null
tar -czf /sdcard/Download/blazecore_logs.tar.gz -C /sdcard/Download blazecore_logs
ls -lh /sdcard/Download/blazecore_logs.tar.gz "$OUT/"
'
```
5. When prompted by your root manager, grant **Superuser** permission to Termux.
6. Wait until `ls -lh` finishes printing the file list and sizes.
7. Open your file manager → **`Download/`** → send **`blazecore_logs.tar.gz`** to [@Jhonneiber18](https://t.me/Jhonneiber18) on Telegram.

### Safety note about `expdb`
The command uses `dd if=/dev/block/by-name/expdb of="$OUT/expdb.img"`. It is **read-only** on the device partition: it copies MediaTek's crash/AEE debug partition to a file in `Download/` and does **not** modify or erase anything on your phone.

## 3. Method 2 — Collecting Logs from a PC (ADB)

Use this method if you prefer a computer, or if the phone cannot boot into Android and you are pulling logs from **recovery (TWRP / OrangeFox)**.

### Requirements
- A Windows, Linux, or macOS PC with **Android Platform Tools (`adb` and `fastboot`)** installed.
- A good USB data cable (avoid charge-only cables).
- USB Debugging enabled (if pulling from Android), or booted into **recovery** (if pulling after a bootloop).

### Step-by-step instructions
1. Connect the phone to the PC via USB.
2. Open a terminal (`CMD` / `PowerShell` on Windows, or Terminal on Linux/macOS) inside the folder where you want the logs saved.
3. Verify the PC detects the device:
```bash
adb devices
```
   You should see your device serial followed by `device` or `recovery`.

#### A. For bootloops, black screens, random reboots, or kernel panics
```bash
adb shell "ls -la /sys/fs/pstore/"
adb pull /sys/fs/pstore/ ./blazecore_pstore
adb pull /dev/block/by-name/expdb ./expdb.img
adb pull /proc/last_kmsg ./last_kmsg.txt
adb shell "cat /proc/cmdline" > cmdline.txt
adb shell "uname -a" > uname.txt
```
If pulling from booted Android (not recovery) and you get `Permission denied`, use a root shell first:
```bash
adb shell "su -c 'mkdir -p /sdcard/Download/blazecore_logs && cp -a /sys/fs/pstore/* /sdcard/Download/blazecore_logs/ && dd if=/dev/block/by-name/expdb of=/sdcard/Download/blazecore_logs/expdb.img bs=1M'"
adb pull /sdcard/Download/blazecore_logs/ ./
```

#### B. For crashes, freezes, or bugs inside booted Android
```bash
adb logcat -d > test.log
adb shell "su -c dmesg" > dmesg.log
```
*Note:* `dmesg` requires root access on Android.

#### C. Send the files
Put all pulled files (`blazecore_pstore/`, `expdb.img`, `last_kmsg.txt`, `cmdline.txt`, `uname.txt`, `test.log`, `dmesg.log`) into a single `.zip` archive and send it on Telegram.

## 4. What Each Log File Tells Us

| File | What it contains | Why it matters |
|---|---|---|
| `console-ramoops-0` | Kernel console output from the previous boot/crash | Shows early boot errors, display/LCM init, driver probes, and panics |
| `dmesg-ramoops-0` / `dmesg-ramoops-1` | Kernel ring buffer saved right at the crash | Pinpoints the exact function, `pc`/`lr` address, and call trace of a panic |
| `expdb.img` | MediaTek AEE/crash debug partition | Preserves panic/reboot records even when `pstore` is incomplete or wiped |
| `last_kmsg.txt` | Legacy alias for the previous kernel log (best in recovery) | Useful fallback if `pstore` files are missing |
| `cmdline.txt` / `cmdline_keys.txt` | Bootloader kernel command line (`lcm`, `bklic`, `slot`, etc.) | Confirms what panel name and boot parameters the bootloader passed |
| `uname.txt` | Exact running kernel version and commit hash | Prevents mixing logs from different releases |
| `current_dmesg.txt` / `dmesg.log` | Kernel log of the current booted session | Helps diagnose hardware issues that don't cause a bootloop |
| `logcat_tail.txt` / `test.log` | Android userspace/framework log | Shows app, SurfaceFlinger, audio, NFC, or system server crashes |

## 5. What to Test If the Kernel Boots

- [ ] **Boot & stability:** boots cleanly without random reboots or freezes
- [ ] **Display & brightness:** image clarity, refresh rate, brightness slider, no flickering
- [ ] **Touchscreen:** accurate touch, multitouch, wake/sleep responsiveness
- [ ] **Charging & battery:** fast/normal charging detection, battery percentage accuracy
- [ ] **Audio:** speaker, earpiece, microphone, headphones/Bluetooth audio
- [ ] **Fingerprint & buttons:** enrollment/unlock, power and volume keys
- [ ] **Connectivity:** Wi-Fi, Bluetooth, mobile data/calls, GPS
- [ ] **NFC:** detected and working (if your X6831 variant has NFC)
- [ ] **Cameras:** rear main/secondary and front camera
- [ ] **Root (KernelSU-Next):** manager app detects `KernelSU-Next v3.4.0-legacy`

## 6. Bug Report Template (Copy & Fill In)

```text
Release tested: (e.g. blazecore-r40)
File flashed: (AnyKernel3 .zip / OrangeFox boot.img / TWRP boot.img)
ROM & Android version: (e.g. XOS / LineageOS / Android XX)
Device variant / region: (if known, e.g. X6831 OP/EU/RU/TR)
Symptom: (bootloop / black screen / stuck on logo / random reboot / hardware bug)
Steps to reproduce:
1.
2.
3.
Logs attached: (blazecore_logs.tar.gz / expdb.img / pstore / logcat)
```

## 7. Emergency Recovery Method (If Stuck Without ADB or Fastboot)

If a test build leaves your phone stuck in a bootloop where neither normal `adb` nor `fastboot` responds:

### Required on PC (Windows)
- MediaTek USB VCOM / BROM drivers installed.
- **MTK AUTH BYPASS TOOL (MABT) V30.0.0.0:01:02:2022**.
- Android Platform Tools (`fastboot`).
- Your **backed-up working `boot.img`** for your current ROM.

### Step-by-step recovery
1. **Power off the phone completely.** If it is stuck looping, hold **Power** (or **Power + Vol Down**) for ~10–15 seconds until the screen stays off.
2. Open **MTK AUTH BYPASS TOOL (MABT) V30.0.0.0:01:02:2022** on Windows.
3. Select the bypass / auth bypass option so the tool waits for the device.
4. Enter **BROM mode:** hold **Vol Up + Vol Down** together and plug the USB cable into the PC. Keep holding briefly until MABT detects the device and completes the bypass.
5. Once the bypass succeeds, click **`Reboot Fastboot`** inside MABT.
6. Verify Fastboot connection in a PC terminal:
```bash
fastboot devices
```
7. Flash back your **working/stock `boot.img`**:
```bash
fastboot flash boot boot.img
fastboot reboot
```
   *(If you need to flash a specific A/B slot explicitly, use `fastboot flash boot_a boot.img` or `fastboot flash boot_b boot.img` depending on your active slot.)*

### Critical Warning (SP Flash Tool)
If you ever have to restore stock firmware using **SP Flash Tool**:
- **NEVER flash `preloader`.** Uncheck `preloader` every time. Flashing `preloader` can lock BROM access and risk a hard brick.
- Compatibility of BROM bypass tools can vary across regional variants; only use verified firmware matching your exact device variant.

## Special Thanks

- **[@Captain_JackTheSparrow](https://t.me/Captain_JackTheSparrow)** — Device testing, ramoops/bootloop logs, and feedback on Infinix Hot 30 (`X6831`)

## Credits

- **X6831 testing, video & logs (`r43` / `r45` / `expdb.img`):** [@Sorcerer-0](https://github.com/Sorcerer-0)
