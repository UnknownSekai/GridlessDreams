GD_ROOT = ..
UTSK_OFFSETS_DIR = $(GD_ROOT)/offsets
ARCHS = arm64

GD_INCLUDES = -I$(GD_ROOT)/utsk-mod-framework/framework/src -Isrc -Isrc/generated -Iexternal -Iexternal/cpp-httplib -Iexternal/nlohmann -Iexternal/sqlite -Iexternal/tiny-AES-c -Iexternal/msgpack-cxx/include -Iexternal/miniz -Iexternal/lz4/lib -Iexternal/argon2/include -Iexternal/spookyhash/src -Iexternal/brotli/c/include -Iexternal/mbedtls/include -Iexternal/nghttp2/lib/includes
GD_DEFS = -DCBC=1 -DECB=0 -DCTR=0 -DAES256=1 -DMSGPACK_NO_BOOST=1 -DSQLITE_ENABLE_MATH_FUNCTIONS=1 -DCPPHTTPLIB_USE_POLL=1 -DNGHTTP2_STATICLIB=1 -DHAVE_ARPA_INET_H=1 -DHAVE_NETINET_IN_H=1 -DMBEDTLS_NO_PLATFORM_ENTROPY -DMBEDTLS_ENTROPY_HARDWARE_ALT

GD_EXTERNAL = \
	external/sqlite/sqlite3.c \
	external/tiny-AES-c/aes.c \
	external/miniz/miniz.c \
	external/lz4/lib/lz4.c \
	external/argon2/src/argon2.c \
	external/argon2/src/core.c \
	external/argon2/src/encoding.c \
	external/argon2/src/thread.c \
	external/argon2/src/blake2/blake2b.c \
	external/argon2/src/ref.c \
	external/spookyhash/src/SpookyV2.cpp \
	$(wildcard external/brotli/c/common/*.c) \
	$(wildcard external/brotli/c/dec/*.c) \
	$(wildcard external/brotli/c/enc/*.c) \
	$(wildcard external/mbedtls/library/*.c) \
	$(wildcard external/nghttp2/lib/*.c)

UTSK_FILES = $(shell find src $(GD_ROOT)/mods -name '*.cpp') $(GD_EXTERNAL)
UTSK_CFLAGS = $(GD_INCLUDES) $(GD_DEFS)

include $(GD_ROOT)/utsk-mod-framework/framework/Makefile
