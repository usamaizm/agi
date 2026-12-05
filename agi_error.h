#ifndef AGI_ERROR_H
#define AGI_ERROR_H

/*
 * agi_error.h — the shared error-handling convention for the supported core.
 *
 * One status type, one reporting helper. See docs/ERROR_HANDLING.md for the
 * full convention: when to return agi_status, what callers must do with it,
 * and how the legacy int 0/-1 APIs map onto it.
 *
 * Header-only (static inline) by design: every translation unit, including
 * the test binaries that link individual .c files, can use it without any
 * build-system or link changes.
 */

#include <stdio.h>

typedef enum {
    AGI_OK = 0,        /* success */
    AGI_ERR_INVALID,   /* bad argument: NULL, empty, or out of range */
    AGI_ERR_NOMEM,     /* an allocation failed */
    AGI_ERR_IO,        /* file open/read/write/close failed, or data is truncated/corrupt */
    AGI_ERR_NOT_FOUND, /* the requested item does not exist */
    AGI_ERR_FULL,      /* a fixed capacity is exhausted */
    AGI_ERR_STATE      /* called in the wrong state (e.g. not initialized) */
} agi_status;

static inline const char* agi_status_str(agi_status status) {
    switch (status) {
        case AGI_OK:            return "AGI_OK";
        case AGI_ERR_INVALID:   return "AGI_ERR_INVALID";
        case AGI_ERR_NOMEM:     return "AGI_ERR_NOMEM";
        case AGI_ERR_IO:        return "AGI_ERR_IO";
        case AGI_ERR_NOT_FOUND: return "AGI_ERR_NOT_FOUND";
        case AGI_ERR_FULL:      return "AGI_ERR_FULL";
        case AGI_ERR_STATE:     return "AGI_ERR_STATE";
    }
    return "AGI_ERR_UNKNOWN";
}

/*
 * Report a failure to stderr in one consistent format and return the status,
 * so callers can write `return agi_report_error(st, __FILE__, __LINE__, "...")`
 * or check-and-report in one step. AGI_OK is never printed.
 */
static inline agi_status agi_report_error(agi_status status, const char* file, int line, const char* context) {
    if (status != AGI_OK) {
        fprintf(stderr, "[AGI-ERROR] %s: %s (%s:%d)\n",
                context ? context : "(no context)",
                agi_status_str(status),
                file ? file : "?",
                line);
    }
    return status;
}

#define AGI_REPORT(status, context) agi_report_error((status), __FILE__, __LINE__, (context))

#endif
