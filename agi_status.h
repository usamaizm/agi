#ifndef AGI_STATUS_H
#define AGI_STATUS_H

#include <stdio.h>

/* Shared status contract used by application modules and component tests. */
typedef enum {
    AGI_OK = 0,
    AGI_ERR_INVALID,
    AGI_ERR_NOMEM,
    AGI_ERR_IO,
    AGI_ERR_NOT_FOUND,
    AGI_ERR_FULL,
    AGI_ERR_STATE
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

/* Report a failure consistently and return the original status. */
static inline agi_status agi_report_error(agi_status status, const char* file,
                                          int line, const char* context) {
    if (status != AGI_OK) {
        fprintf(stderr, "[AGI-ERROR] %s: %s (%s:%d)\n",
                context ? context : "(no context)",
                agi_status_str(status),
                file ? file : "?",
                line);
    }
    return status;
}

#define AGI_REPORT(status, context) \
    agi_report_error((status), __FILE__, __LINE__, (context))

#endif
