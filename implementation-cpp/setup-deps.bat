@echo off

echo [*] Setting up dependencies...

if not exist external\cpp-httplib (
    echo [*] Cloning cpp-httplib...
    git clone --depth 1 https://github.com/yhirose/cpp-httplib.git external/cpp-httplib
)

if not exist external\nlohmann (
    echo [*] Downloading nlohmann/json...
    mkdir external\nlohmann
    curl -L -o external\nlohmann\json.hpp https://github.com/nlohmann/json/releases/download/v3.11.3/json.hpp
)

if not exist external\sqlite (
    echo [*] Downloading SQLite amalgamation...
    mkdir external\sqlite
    curl -L -o external\sqlite\sqlite-amalgamation.zip https://www.sqlite.org/2024/sqlite-amalgamation-3450100.zip
    cd external\sqlite
    tar -xf sqlite-amalgamation.zip
    move sqlite-amalgamation-3450100\sqlite3.c sqlite3.c
    move sqlite-amalgamation-3450100\sqlite3.h sqlite3.h
    move sqlite-amalgamation-3450100\sqlite3ext.h sqlite3ext.h
    rmdir /s /q sqlite-amalgamation-3450100
    del sqlite-amalgamation.zip
    cd ..\..
)

if not exist external\tiny-AES-c (
    echo [*] Cloning tiny-AES-c...
    git clone --depth 1 https://github.com/kokke/tiny-AES-c.git external/tiny-AES-c
)

if not exist external\msgpack-cxx (
    echo [*] Cloning msgpack-cxx...
    git clone --depth 1 --branch cpp_master https://github.com/msgpack/msgpack-c.git external/msgpack-cxx
)

if not exist external\miniz (
    echo [*] Downloading miniz...
    mkdir external\miniz
    curl -L -o external\miniz\miniz.zip https://github.com/richgel999/miniz/releases/download/3.0.2/miniz-3.0.2.zip
    cd external\miniz
    tar -xf miniz.zip miniz.h miniz.c
    del miniz.zip
    cd ..\..
)
python patch_miniz.py

if not exist external\lz4 (
    echo [*] Cloning lz4...
    git clone --depth 1 https://github.com/lz4/lz4.git external/lz4
)

if not exist external\argon2 (
    echo [*] Cloning argon2...
    git clone --depth 1 https://github.com/P-H-C/phc-winner-argon2.git external/argon2
)

if not exist external\spookyhash (
    echo [*] Cloning spookyhash ^(Bob Jenkins SpookyV2, same source as the python spookyhash pkg^)...
    git clone --depth 1 https://github.com/buhanec/spookyhash.git external/spookyhash
)

if not exist external\brotli (
    echo [*] Cloning brotli ^(google/brotli v1.1.0; catalog compression + asset decompression^)...
    git clone --depth 1 --branch v1.1.0 https://github.com/google/brotli.git external/brotli
)

if not exist external\mbedtls (
    echo [*] Downloading mbedTLS 3.6.7 ^(TLS + ALPN for the realtime server; release tarball ships generated psa sources^)...
    curl -L -o external\mbedtls.tar.bz2 https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-3.6.7/mbedtls-3.6.7.tar.bz2
    cd external
    tar -xf mbedtls.tar.bz2
    move mbedtls-3.6.7 mbedtls
    del mbedtls.tar.bz2
    cd ..
)

if not exist external\nghttp2 (
    echo [*] Downloading nghttp2 1.70.0 ^(HTTP/2 sans-io; release tarball ships generated nghttp2ver.h^)...
    curl -L -o external\nghttp2.tar.bz2 https://github.com/nghttp2/nghttp2/releases/download/v1.70.0/nghttp2-1.70.0.tar.bz2
    cd external
    tar -xf nghttp2.tar.bz2
    move nghttp2-1.70.0 nghttp2
    del nghttp2.tar.bz2
    cd ..
)

if not exist external\android-ndk-r26d (
    echo [*] Downloading Android NDK r26d ^(this may take a while^)...
    curl -L -o external\android-ndk-r26d-windows.zip https://dl.google.com/android/repository/android-ndk-r26d-windows.zip
    echo [*] Extracting NDK...
    powershell -Command "Expand-Archive -Path external\android-ndk-r26d-windows.zip -DestinationPath external -Force"
    del external\android-ndk-r26d-windows.zip
)

echo [*] Dependencies ready!
