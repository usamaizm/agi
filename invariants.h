#ifndef INVARIANTS_H
#define INVARIANTS_H

#include "invariant.h"

#define INVARIANTS_MAX 256

typedef struct {
    InvariantDescriptor entries[INVARIANTS_MAX];
    int invariant_count;
    int broken_count;
} InvariantsState;

void invariants_init(void* state);
void invariants_run(void* state);
void invariants_cleanup(void* state);

/* Appends exactly: an invalid descriptor, a duplicate
 * name, and a full table reject (-1) instead of silently
 * replacing an entry; broken_count is exact on append. */
int invariants_add(InvariantsState* is, const InvariantDescriptor* descriptor);
/* Exactly 0/1 on a recorded invariant; an unknown name
 * or a non-0/1 flag rejects (-1), never coerced, and
 * broken_count stays exact. */
int invariants_set_satisfied(InvariantsState* is, const char* name, int satisfied);
int invariants_count(InvariantsState* is);

/* Real handler (dummy-handler tranche 23): MSG_NOTIFY
 * InvariantReportMsg appends the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int invariants_handle_message(const Message* msg);

InvariantsState* invariants_module_state(void);
Module* invariants_module(void);

#endif
