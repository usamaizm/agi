#ifndef INCLUDES_H
#define INCLUDES_H

#include "include.h"

#define INCLUDES_MAX 1024

typedef struct {
    IncludeDescriptor entries[INCLUDES_MAX];
    int include_count;
    int unresolved_count;
} IncludesState;

void includes_init(void* state);
void includes_run(void* state);
void includes_cleanup(void* state);

/* Appends exactly: an invalid descriptor, a duplicate
 * source/included pair, and a full table reject (-1);
 * unresolved_count is exact on append, not only after a
 * tick. */
int includes_add(IncludesState* is, const IncludeDescriptor* descriptor);
int includes_count(IncludesState* is);

/* Real handler (dummy-handler tranche 18): MSG_NOTIFY
 * IncludeReportMsg appends the producer-reported edge
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int includes_handle_message(const Message* msg);

IncludesState* includes_module_state(void);
Module* includes_module(void);

#endif
