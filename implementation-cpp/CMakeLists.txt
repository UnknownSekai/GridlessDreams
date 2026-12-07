cmake_minimum_required(VERSION 3.14)
project(GridlessDreams LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_C_STANDARD 11)

if(NOT EXISTS "${CMAKE_SOURCE_DIR}/external/cpp-httplib/httplib.h")
    message(FATAL_ERROR "cpp-httplib not found. Run setup-deps first.")
endif()
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/external/nlohmann/json.hpp")
    message(FATAL_ERROR "nlohmann/json not found. Run setup-deps first.")
endif()
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/external/sqlite/sqlite3.c")
    message(FATAL_ERROR "SQLite not found. Run setup-deps first.")
endif()
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/external/tiny-AES-c/aes.c")
    message(FATAL_ERROR "tiny-AES-c not found. Run setup-deps first.")
endif()
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/external/miniz/miniz.c")
    message(FATAL_ERROR "miniz not found. Run setup-deps first.")
endif()
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/external/lz4/lib/lz4.c")
    message(FATAL_ERROR "lz4 not found. Run setup-deps first.")
endif()
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/external/argon2/include/argon2.h")
    message(FATAL_ERROR "argon2 not found. Run setup-deps first.")
endif()
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/external/spookyhash/src/SpookyV2.cpp")
    message(FATAL_ERROR "spookyhash not found. Run setup-deps first.")
endif()
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/external/mbedtls/library/ssl_tls.c")
    message(FATAL_ERROR "mbedTLS not found. Run setup-deps first.")
endif()
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/external/nghttp2/lib/nghttp2_session.c")
    message(FATAL_ERROR "nghttp2 not found. Run setup-deps first.")
endif()

add_library(sqlite3 STATIC external/sqlite/sqlite3.c)
target_include_directories(sqlite3 PUBLIC external/sqlite)
target_compile_definitions(sqlite3 PRIVATE SQLITE_ENABLE_MATH_FUNCTIONS=1)

add_library(tiny_aes STATIC external/tiny-AES-c/aes.c)
target_include_directories(tiny_aes PUBLIC external/tiny-AES-c)
target_compile_definitions(tiny_aes PUBLIC CBC=1 ECB=0 CTR=0 AES256=1)

add_library(miniz STATIC external/miniz/miniz.c)
target_include_directories(miniz PUBLIC external/miniz)

add_library(lz4 STATIC external/lz4/lib/lz4.c)
target_include_directories(lz4 PUBLIC external/lz4/lib)

add_library(argon2 STATIC
    external/argon2/src/argon2.c
    external/argon2/src/core.c
    external/argon2/src/encoding.c
    external/argon2/src/thread.c
    external/argon2/src/blake2/blake2b.c
    external/argon2/src/ref.c
)
target_include_directories(argon2 PUBLIC external/argon2/include)

add_library(spookyhash STATIC external/spookyhash/src/SpookyV2.cpp)
target_include_directories(spookyhash PUBLIC external/spookyhash/src)

file(GLOB BROTLI_SOURCES
    external/brotli/c/common/*.c
    external/brotli/c/dec/*.c
    external/brotli/c/enc/*.c)
add_library(brotli STATIC ${BROTLI_SOURCES})
target_include_directories(brotli PUBLIC external/brotli/c/include)

file(GLOB MBEDTLS_SOURCES external/mbedtls/library/*.c)
add_library(mbedtls STATIC ${MBEDTLS_SOURCES})
target_include_directories(mbedtls PUBLIC external/mbedtls/include)
target_compile_definitions(mbedtls PUBLIC MBEDTLS_NO_PLATFORM_ENTROPY MBEDTLS_ENTROPY_HARDWARE_ALT)

file(GLOB NGHTTP2_SOURCES external/nghttp2/lib/*.c)
add_library(nghttp2 STATIC ${NGHTTP2_SOURCES})
target_include_directories(nghttp2 PUBLIC external/nghttp2/lib/includes)
target_compile_definitions(nghttp2 PUBLIC NGHTTP2_STATICLIB=1)
target_compile_definitions(nghttp2 PRIVATE HAVE_ARPA_INET_H=1 HAVE_NETINET_IN_H=1)

set(GD_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")
set(UTSK_OFFSETS_DIR "${GD_ROOT}/offsets")
add_subdirectory("${GD_ROOT}/utsk-mod-framework/framework" utskmod)

file(GLOB_RECURSE SOURCES src/*.cpp "${GD_ROOT}/mods/*.cpp")
target_sources(utskmod PRIVATE ${SOURCES})
target_include_directories(utskmod PRIVATE
    "${GD_ROOT}/utsk-mod-framework/framework/src"
    src
    src/generated
    external
    external/cpp-httplib
    external/nlohmann
    external/sqlite
    external/tiny-AES-c
    external/msgpack-cxx/include
    external/miniz
    external/lz4/lib
    external/argon2/include
    external/spookyhash/src
    external/brotli/c/include
    external/mbedtls/include
    external/nghttp2/lib/includes
)
target_link_libraries(utskmod PRIVATE
    sqlite3 tiny_aes miniz lz4 argon2 spookyhash brotli mbedtls nghttp2 z)
target_compile_definitions(utskmod PRIVATE
    MSGPACK_NO_BOOST=1
    CPPHTTPLIB_USE_POLL=1
)
