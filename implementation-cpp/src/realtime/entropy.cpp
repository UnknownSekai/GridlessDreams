#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <unistd.h>

extern "C" int mbedtls_hardware_poll(void*, unsigned char* output, size_t len, size_t* olen) {
    *olen = 0;
    int fd = open("/dev/urandom", O_RDONLY | O_CLOEXEC);
    if (fd < 0) return -1;
    while (*olen < len) {
        ssize_t n = read(fd, output + *olen, len - *olen);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) break;
        *olen += static_cast<size_t>(n);
    }
    close(fd);
    return *olen == len ? 0 : -1;
}
