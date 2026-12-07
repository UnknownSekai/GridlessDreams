# Logs

Filter: `UTSK Mod Framework`. Screenshots are fine.

## Android, no PC (bug report)
1. Enable Developer options (Settings > About phone > tap Build number 7 times)
2. Developer options > enable Bug report shortcut
3. Close the game, launch it, reproduce the issue
4. Power menu > Bug report (or Developer options > Take bug report), wait for the notification
5. Install AOSP Files (Play Store), open it > sidebar > Bug reports > long-press the .zip > Copy to... Downloads
6. Extract the logs with one of the options below

### Termux
```bash
pkg install unzip
termux-setup-storage
cd ~/storage/downloads
unzip -o bugreport-*.zip -d bugreport
grep -a "UTSK Mod Framework" bugreport/dumpstate.txt > utsk_log.txt
grep -a -E "Fatal signal|E CRASH|FATAL EXCEPTION" bugreport/dumpstate.txt > crash_log.txt
```

### Linux / Mac
```bash
unzip -o bugreport-*.zip -d bugreport
grep -a "UTSK Mod Framework" bugreport/dumpstate.txt > utsk_log.txt
grep -a -E "Fatal signal|E CRASH|FATAL EXCEPTION" bugreport/dumpstate.txt > crash_log.txt
```

### Windows (PowerShell)
```powershell
Expand-Archive bugreport-*.zip -DestinationPath bugreport
Select-String -Path bugreport\dumpstate.txt -Pattern "UTSK Mod Framework" | ForEach-Object { $_.Line } | Out-File utsk_log.txt
Select-String -Path bugreport\dumpstate.txt -Pattern "Fatal signal|E CRASH|FATAL EXCEPTION" | ForEach-Object { $_.Line } | Out-File crash_log.txt
```

### Manually
Open `dumpstate.txt` (200 MB+) in an editor, search `UTSK Mod Framework` and `Fatal signal`.

### Crashes
Attach the tombstone from `FS/data/tombstones/` whose `Timestamp` matches (skip `.pb`):
```bash
grep -a -H "^Timestamp" bugreport/FS/data/tombstones/tombstone_??
```

Attach only these files; the full zip contains notifications and account names.

## Android, Shizuku rish
Wi-Fi needed to start Shizuku (again after every reboot).
1. Install Shizuku and Termux (F-Droid or GitHub)
2. Start Shizuku via Wireless debugging
3. Shizuku > Use Shizuku in terminal apps > Export files > Termux folder
4. Setup:
   ```bash
   sed -i 's/PKG/com.termux/g' ~/rish
   sh ~/rish -c id
   ```
   Allow the prompt; expect `uid=2000(shell)`
5. Close the game, then:
   ```bash
   sh ~/rish -c logcat | grep --line-buffered "UTSK Mod Framework" | tee utsk_log.txt
   ```
6. Launch the game, reproduce, Ctrl+C

Crashes: `sh ~/rish -c "logcat -b crash -d" > crash_log.txt`

## Android, adb
1. Enable Developer options + USB debugging
2. Install [platform-tools](https://developer.android.com/tools/releases/platform-tools) (Linux `sudo apt install adb`, Mac `brew install android-platform-tools`, Termux `pkg install android-tools`)
3. Close the game, then run:
   - Windows: `adb logcat | findstr /C:"UTSK Mod Framework"`
   - Linux / Mac / Termux: `adb logcat | grep --line-buffered "UTSK Mod Framework" | tee utsk_log.txt`
4. Launch the game, reproduce, copy the printed lines

## iOS
1. Connect and trust the PC
2. Install libimobiledevice ([Windows](https://github.com/jrjr/libimobiledevice-windows), Linux `sudo apt install libimobiledevice-utils`, Mac `brew install libimobiledevice`)
3. Close the game, then run:
   - Windows (PowerShell): `./idevicesyslog | Select-String -Pattern "UTSK Mod Framework"`
   - Linux / Mac: `idevicesyslog | grep --line-buffered "UTSK Mod Framework" | tee utsk_log.txt`
4. Launch the game, reproduce, copy the printed lines
