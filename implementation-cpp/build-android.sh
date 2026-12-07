#!/bin/bash
set -e

bash setup-deps.sh

if [ -z "$ANDROID_NDK_HOME" ]; then export ANDROID_NDK_HOME="$PWD/external/android-ndk-r26d"; fi
if [ ! -d "$ANDROID_NDK_HOME" ]; then echo "ERROR: Android NDK not found at $ANDROID_NDK_HOME"; exit 1; fi

echo "[*] Building for Android arm64-v8a..."
cmake -B build-android \
    -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI=arm64-v8a \
    -DANDROID_PLATFORM=android-26 \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
    -G Ninja
cmake --build build-android --config Release

mkdir -p output
cp build-android/utskmod/libutskmod.so output/libutskmod.so
echo "[*] Done -> output/libutskmod.so"
