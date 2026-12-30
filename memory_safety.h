#ifndef MEMORY_SAFETY_H
#define MEMORY_SAFETY_H

#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>


static inline char* safe_strcpy(char* dest, const char* src, size_t dest_size) {
    if (dest == NULL || src == NULL || dest_size == 0) {
        return dest;
    }

    size_t n = strnlen(src, dest_size - 1);
    memcpy(dest, src, n);
    dest[n] = '\0';
    return dest;
}


static inline char* safe_strcat(char* dest, const char* src, size_t dest_size) {
    if (dest == NULL || src == NULL || dest_size == 0) {
        return dest;
    }

    /* dest_size is the total destination size, not the remaining
     * space. Scan bounded: an unterminated dest is left untouched
     * rather than read past dest_size. */
    size_t len = strnlen(dest, dest_size);
    if (len >= dest_size) {
        return dest;
    }

    /* Append with a bounded memmove, not strncat: strncat's restrict
     * contract makes fortified builds reject callers whose src may
     * alias dest storage (e.g. another field of the same struct),
     * and memmove also keeps such aliasing well-defined. */
    size_t room = dest_size - len - 1;
    size_t n = strnlen(src, room);
    memmove(dest + len, src, n);
    dest[len + n] = '\0';
    return dest;
}


static inline int safe_snprintf(char* buffer, size_t buf_size, const char* format, ...) {
    if (buffer == NULL || format == NULL || buf_size == 0) {
        return -1;
    }

    va_list args;
    va_start(args, format);
    int result = vsnprintf(buffer, buf_size, format, args);
    va_end(args);

    return result;
}


static inline int is_index_in_bounds(size_t index, size_t size) {
    return (index < size);
}


static inline size_t min_size_t(size_t a, size_t b) {
    return (a < b) ? a : b;
}


static inline size_t max_size_t(size_t a, size_t b) {
    return (a > b) ? a : b;
}

#endif
