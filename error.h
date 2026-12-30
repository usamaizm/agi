#ifndef ERROR_H
#define ERROR_H

#include <time.h>

/*
 * error.h — the error module and the shared error-handling convention.
 *
 * The convention (formerly agi_error.h, tranche 1) lives here now: one
 * status type (agi_status), one reporting helper (AGI_REPORT). See
 * docs/ERROR_HANDLING.md for the full convention: when to return
 * agi_status, what callers must do with it, and how the legacy int 0/-1
 * APIs map onto it.
 *
 * The convention helpers are static inline (header-only) by design:
 * every translation unit, including the test binaries that link
 * individual .c files, can use them without any build-system or link
 * changes. (This header also includes module.h and port.h for the
 * module below; both are declarations only, so the property is
 * preserved.)
 *
 * Below the convention is the error module itself: a single-slot
 * current-error state, registered as the "error" module. The bounded
 * history log is the separate errors module (errors.h).
 */

#include "module.h"
#include "port.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* --- The shared convention ------------------------------------------- */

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

/* --- The error module -------------------------------------------------- */

#define MAX_ERROR_MSG 256

typedef struct {
    char message[MAX_ERROR_MSG];
    agi_status code;
    time_t timestamp;
    bool active;
} ErrorState;

void error_init(void* state);
void error_run(void* state);
void error_cleanup(void* state);

/* Set records exactly or not at all: AGI_OK, empty/over-long
 * messages, and an already-active error are no-ops, never
 * truncation or silent replacement. */
void error_set(ErrorState* e, agi_status code, const char* msg);
void error_clear(ErrorState* e);
const char* error_get_message(ErrorState* e);
agi_status error_get_code(ErrorState* e);
bool error_has_error(ErrorState* e);

/* Binary MSG_NOTIFY payload for error_handle_message. The
 * message field is bounded at 240 by MAX_MESSAGE_SIZE; the
 * explicit API above accepts up to MAX_ERROR_MSG - 1. */
typedef struct {
    char message[240]; /* zero-padded, non-empty */
    int32_t code;      /* agi_status, AGI_ERR_INVALID..AGI_ERR_STATE */
    int64_t timestamp; /* >= 0, producer-reported seconds */
} ErrorReportMsg;

/* Real handler (dummy-handler tranche 15): MSG_NOTIFY
 * ErrorReportMsg records one producer-reported error exactly;
 * while an error is active it rejects instead of silently
 * replacing it. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
#define ERROR_CMD_MAGIC 0x45525231u
typedef enum { ERROR_CMD_SET=1, ERROR_CMD_CLEAR=2, ERROR_CMD_QUERY=3 } ErrorCmdOp;
typedef struct { uint32_t magic; int32_t op; char message[128]; int32_t code; } ErrorCmdMsg;
/* Tranche 6: MSG_REQUEST set/clear/query current-error slot (distinct from errors log). */
int error_handle_message(const Message* msg);

ErrorState* error_module_state(void);
Module* error_module(void);

#endif
