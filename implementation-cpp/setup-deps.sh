#!/bin/bash
set -e

echo "[*] Setting up dependencies..."

if [ ! -d "external/cpp-httplib" ]; then
    echo "[*] Cloning cpp-httplib..."
    git clone --depth 1 https://github.com/yhirose/cpp-httplib.git external/cpp-httplib
fi

if [ ! -f "external/nlohmann/json.hpp" ]; then
    echo "[*] Downloading nlohmann/json..."
    mkdir -p external/nlohmann
    curl -L -o external/nlohmann/json.hpp https://github.com/nlohmann/json/releases/download/v3.11.3/json.hpp
fi

if [ ! -f "external/sqlite/sqlite3.c" ]; then
    echo "[*] Downloading SQLite amalgamation..."
    mkdir -p external/sqlite
    curl -L -o external/sqlite/sqlite-amalgamation.zip https://www.sqlite.org/2024/sqlite-amalgamation-3450100.zip
    cd external/sqlite
    unzip -o sqlite-amalgamation.zip
    mv sqlite-amalgamation-3450100/sqlite3.c sqlite3.c
    mv sqlite-amalgamation-3450100/sqlite3.h sqlite3.h
    mv sqlite-amalgamation-3450100/sqlite3ext.h sqlite3ext.h
    rm -rf sqlite-amalgamation-3450100 sqlite-amalgamation.zip
    cd ../..
fi

if [ ! -d "external/tiny-AES-c" ]; then
    echo "[*] Cloning tiny-AES-c..."
    git clone --depth 1 https://github.com/kokke/tiny-AES-c.git external/tiny-AES-c
fi

if [ ! -d "external/msgpack-cxx" ]; then
    echo "[*] Cloning msgpack-cxx..."
    git clone --depth 1 --branch cpp_master https://github.com/msgpack/msgpack-c.git external/msgpack-cxx
fi

if [ ! -f "external/miniz/miniz.h" ]; then
    echo "[*] Downloading miniz..."
    mkdir -p external/miniz
    curl -L -o external/miniz/miniz.zip https://github.com/richgel999/miniz/releases/download/3.0.2/miniz-3.0.2.zip
    cd external/miniz
    unzip -o miniz.zip miniz.h miniz.c
    rm miniz.zip
    cd ../..
fi
for py in python3 python; do "$py" -c "" 2>/dev/null && break; done
"$py" patch_miniz.py

if [ ! -d "external/lz4" ]; then
    echo "[*] Cloning lz4..."
    git clone --depth 1 https://github.com/lz4/lz4.git external/lz4
fi

if [ ! -d "external/argon2" ]; then
    echo "[*] Cloning argon2..."
    git clone --depth 1 https://github.com/P-H-C/phc-winner-argon2.git external/argon2
fi

if [ ! -d "external/spookyhash" ]; then
    echo "[*] Cloning spookyhash (Bob Jenkins SpookyV2, same source as the python spookyhash pkg)..."
    git clone --depth 1 https://github.com/buhanec/spookyhash.git external/spookyhash
fi

if [ ! -d "external/brotli" ]; then
    echo "[*] Cloning brotli (google/brotli v1.1.0; catalog compression + asset decompression)..."
    git clone --depth 1 --branch v1.1.0 https://github.com/google/brotli.git external/brotli
fi

if [ ! -d "external/mbedtls" ]; then
    echo "[*] Downloading mbedTLS 3.6.7 (TLS + ALPN for the realtime server; release tarball ships generated psa sources)..."
    curl -L -o external/mbedtls.tar.bz2 https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-3.6.7/mbedtls-3.6.7.tar.bz2
    cd external
    tar -xf mbedtls.tar.bz2
    mv mbedtls-3.6.7 mbedtls
    rm mbedtls.tar.bz2
    cd ..
fi

if [ ! -d "external/nghttp2" ]; then
    echo "[*] Downloading nghttp2 1.70.0 (HTTP/2 sans-io; release tarball ships generated nghttp2ver.h)..."
    curl -L -o external/nghttp2.tar.bz2 https://github.com/nghttp2/nghttp2/releases/download/v1.70.0/nghttp2-1.70.0.tar.bz2
    cd external
    tar -xf nghttp2.tar.bz2
    mv nghttp2-1.70.0 nghttp2
    rm nghttp2.tar.bz2
    cd ..
fi

if [ "$1" != "--no-ndk" ] && [ -z "$ANDROID_NDK_HOME" ] && [ ! -d "external/android-ndk-r26d" ]; then
    OS=$(uname -s)
    case "$OS" in
        Linux*)  NDK_ZIP="android-ndk-r26d-linux.zip" ;;
        Darwin*) NDK_ZIP="android-ndk-r26d-darwin.zip" ;;
        *)       echo "[WARN] Unknown OS $OS, skipping NDK download"; NDK_ZIP="" ;;
    esac
    if [ -n "$NDK_ZIP" ]; then
        echo "[*] Downloading Android NDK r26d (this may take a while)..."
        curl -L -o "external/$NDK_ZIP" "https://dl.google.com/android/repository/$NDK_ZIP"
        echo "[*] Extracting NDK..."
        cd external
        unzip -o "$NDK_ZIP"
        rm "$NDK_ZIP"
        cd ..
    fi
fi

echo "[*] Dependencies ready!"
