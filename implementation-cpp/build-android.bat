@echo off

if not defined ANDROID_NDK_HOME (
    if exist external\android-ndk-r26d (
        set ANDROID_NDK_HOME=external\android-ndk-r26d
    ) else (
        echo ERROR: ANDROID_NDK_HOME not set and external\android-ndk-r26d not found
        exit /b 1
    )
)

call setup-deps.bat

echo [*] Building for Android arm64-v8a...
cmake -B build-android ^
    -DCMAKE_TOOLCHAIN_FILE=%ANDROID_NDK_HOME%\build\cmake\android.toolchain.cmake ^
    -DANDROID_ABI=arm64-v8a ^
    -DANDROID_PLATFORM=android-26 ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON ^
    -G Ninja
if errorlevel 1 exit /b 1

if exist build-android\compile_commands.json copy /Y build-android\compile_commands.json compile_commands.json >nul

cmake --build build-android --config Release
if errorlevel 1 exit /b 1

echo [*] Output: build-android\utskmod\libutskmod.so
if not exist output mkdir output
copy /Y build-android\utskmod\libutskmod.so output\libutskmod.so
echo [*] Done!
