#!/bin/bash
set -e

if [ -z "$THEOS" ]; then export THEOS=~/theos; fi
if [ ! -d "$THEOS" ]; then echo "ERROR: Theos not found at $THEOS"; exit 1; fi

bash setup-deps.sh --no-ndk

echo "[*] Building iOS dylib via Theos..."
make clean
make FINALPACKAGE=1

echo "[*] Collecting + stripping output..."
mkdir -p output
DYLIB=$(find .theos -name "*utskmod.dylib" ! -path "*dSYM*" ! -path "*/arm64/*" ! -path "*/arm64e/*" | head -1)
cp "$DYLIB" output/libutskmod.dylib
strip -x output/libutskmod.dylib 2>/dev/null || true

if [ -f output/libutskmod.dylib ]; then
    file output/libutskmod.dylib
    echo "[*] Done -> output/libutskmod.dylib"
else
    echo "ERROR: Build failed"; exit 1
fi
