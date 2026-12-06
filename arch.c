#include "arch.h"
#include <stdint.h>

const char* arch_name(void) {
#if defined(__x86_64__) || defined(_M_X64)
    return "x86_64";
#elif defined(__aarch64__) || defined(_M_ARM64)
    return "aarch64";
#elif defined(__i386__) || defined(_M_IX86)
    return "x86";
#elif defined(__arm__) || defined(_M_ARM)
    return "arm";
#else
    return "unknown";
#endif
}

int arch_pointer_bits(void) {
    return (int)(sizeof(void*) * 8);
}

int arch_is_little_endian(void) {
    uint32_t value = 1;
    return *(const unsigned char*)&value == 1;
}

const char* arch_os_family(void) {
#if defined(_WIN32)
    return "windows";
#elif defined(__unix__) || defined(__APPLE__) || defined(__linux__)
    return "posix";
#else
    return "unknown";
#endif
}

/* Must mirror the backend selection in clock.c. */
const char* arch_clock_backend(void) {
#if defined(_WIN32)
    return "qpc";
#elif defined(__unix__) || defined(__APPLE__) || defined(__linux__)
    return "clock_gettime";
#else
    return "timespec_get";
#endif
}
