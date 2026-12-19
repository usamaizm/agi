#ifndef INCLUDE_H
#define INCLUDE_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define INCLUDE_PATH_MAX 160

typedef struct {
    char source_file[INCLUDE_PATH_MAX];
    char included_file[INCLUDE_PATH_MAX];
    int system_include;
    int resolved;
} IncludeDescriptor;

typedef struct {
    IncludeDescriptor current;
    int initialized;
} IncludeState;

void include_init(void* state);
void include_run(void* state);
void include_cleanup(void* state);

/* Records exactly: empty/over-long paths and a flag other
 * than 0/1 are a no-op (never truncated or coerced), and
 * resolved resets instead of carrying over stale. */
void include_define(IncludeState* is, const char* source_file, const char* included_file, int system_include);
/* Exactly 0/1 on a defined include; anything else is a no-op. */
void include_set_resolved(IncludeState* is, int resolved);
const IncludeDescriptor* include_descriptor(IncludeState* is);

/* Binary MSG_NOTIFY payload for include_handle_message and
 * includes_handle_message: one producer-reported include
 * edge, recorded exactly; resolution is the producer's
 * assertion only, never inferred here. */
typedef struct {
    char source_file[120];   /* nonempty, zero-padded */
    char included_file[120]; /* nonempty, zero-padded */
    int32_t system_include;               /* exactly 0/1 */
    int32_t resolved;                     /* exactly 0/1 */
} IncludeReportMsg;

/* Real handler (dummy-handler tranche 18): MSG_NOTIFY
 * IncludeReportMsg records the producer-reported edge
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int include_handle_message(const Message* msg);

IncludeState* include_module_state(void);
Module* include_module(void);

#endif
