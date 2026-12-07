# Install

> [!IMPORTANT]
> - **DO NOT EXTRACT the zips.**
> - No install support beyond these steps. Issues are for bugs only.

## Android

1. Install `GridlessDreams.apk`
2. Open it once (creates the data folder), then close it
3. Copy the asset zips to `/sdcard/Android/obb/com.utsk.gridlessdreams/` (or `/sdcard/Android/data/com.utsk.gridlessdreams/files/`)
   - `base_android.zip` (8.1 GB): required
   - `extra_android.zip` (12.9 GB): everything else
4. Open the app

### Copying with ADB (PC)
```
adb push base_android.zip /sdcard/Android/obb/com.utsk.gridlessdreams/base_android.zip
```

### Copying with Shizuku (no PC, no root)
1. Install [Shizuku](https://shizuku.rikka.app), start it via Wireless Debugging ([guide](https://shizuku.rikka.app/guide/setup/#start-via-wireless-debugging))
2. Install ZArchiver (or another Shizuku-compatible file manager)
3. Move the zips from `Downloads` to `/sdcard/Android/obb/com.utsk.gridlessdreams`

### Copying with Termux (no PC, no root)
1. Install [Termux](https://f-droid.org/en/packages/com.termux/) from F-Droid
2. Enable Wireless Debugging, then:
   ```
   pkg install android-tools
   adb pair localhost:<pairing port>
   adb connect localhost:<port>
   adb shell mkdir -p /sdcard/Android/obb/com.utsk.gridlessdreams
   adb shell cp /sdcard/Download/base_android.zip /sdcard/Android/obb/com.utsk.gridlessdreams/
   ```

Repeat the copy for every zip.

## iOS

1. Sideload `GridlessDreams.ipa` (e.g. [Impactor](https://github.com/claration/Impactor), PC required); don't open it yet
2. Files -> **On My iPhone** -> **GridlessDreams** (enable "Force File Sharing" in the sideloader if missing)
3. Move the asset zips there
   - `base_ios.zip` (8.0 GB): required
   - `extra_ios.zip` (12.9 GB): everything else
4. Open the app
