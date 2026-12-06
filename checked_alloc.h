#ifndef CHECKED_ALLOC_H
#define CHECKED_ALLOC_H

/*
 * checked_alloc.h — allocation wrappers that report instead of
 * failing silently (docs/ERROR_HANDLING.md).
 *
 * xmalloc/xcalloc/xrealloc behave exactly like their stdlib
 * counterparts, except a NULL return is reported once via
 * AGI_REPORT(AGI_ERR_NOMEM, ...) with the call site. They never
 * abort: the caller still decides what failure means (most
 * plumbing callers already handle NULL). Zero-size requests are
 * passed through to the stdlib, whose behavior is
 * implementation-defined but always free-able.
 *
 * Header-only, like memory_safety.h, so adopting it needs no
 * manifest or registry changes.
 */

#include "error.h"
#include <stddef.h>
#include <stdlib.h>

static inline void* xmalloc(size_t size) {
    void* p = malloc(size);
    if (!p && size > 0) {
        AGI_REPORT(AGI_ERR_NOMEM, "xmalloc: allocation failed");
    }
    return p;
}

static inline void* xcalloc(size_t count, size_t size) {
    void* p = calloc(count, size);
    if (!p && count > 0 && size > 0) {
        AGI_REPORT(AGI_ERR_NOMEM, "xcalloc: allocation failed");
    }
    return p;
}

static inline void* xrealloc(void* ptr, size_t size) {
    void* p = realloc(ptr, size);
    if (!p && size > 0) {
        AGI_REPORT(AGI_ERR_NOMEM, "xrealloc: allocation failed");
    }
    return p;
}

#endif
