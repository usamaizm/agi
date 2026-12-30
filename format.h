#ifndef FORMAT_H
#define FORMAT_H

#include "module.h"
#include "port.h"
#include <stddef.h>
#include <stdint.h>

#ifdef __GNUC__
#define PRINTF_LIKE(fmt_arg, first_vararg) __attribute__((format(printf, fmt_arg, first_vararg)))
#else
#define PRINTF_LIKE(fmt_arg, first_vararg)
#endif

typedef struct {
    int format_count;
    /* Formats whose output did not fit, or failed. */
    int warning_count;
    /* Last format string that fit whole; empty while
     * format_count is 0, or when the last format was
     * too long to record without truncating. */
    char last_fmt[128];
} FormatState;

#ifdef __GNUC__
/* Format into a fixed buffer / the caller's buffer.
 * A NULL format (or NULL buffer with size > 0)
 * returns -1 and counts nothing. Counts saturate at
 * INT_MAX instead of wrapping. last_fmt is recorded
 * only when it fits whole, never truncated. */
int PRINTF_LIKE(2, 3) format_log(FormatState* fs, const char* fmt, ...);
int PRINTF_LIKE(4, 5) format_snprintf(FormatState* fs, char* buf, size_t size, const char* fmt, ...);
#endif

void format_init(void* state);
void format_run(void* state);
void format_cleanup(void* state);

/* Binary MSG_NOTIFY payload for format_handle_message:
 * producer-reported format totals, recorded exactly;
 * nothing is formatted by message. Counts are >= 0
 * with warning_count <= format_count; last_fmt is
 * zero-padded text, empty while format_count is 0. */
typedef struct {
    int32_t format_count;  /* >= 0, as reported */
    int32_t warning_count; /* >= 0, <= format_count */
    char last_fmt[128];    /* zero-padded */
} FormatReportMsg;

/* Real handler (dummy-handler tranche 29): MSG_NOTIFY
 * FormatReportMsg records the producer-reported state
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int format_handle_message(const Message* msg);

FormatState* format_module_state(void);
Module* format_module(void);

#endif
