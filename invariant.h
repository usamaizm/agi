#ifndef INVARIANT_H
#define INVARIANT_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define INVARIANT_NAME_MAX 64
#define INVARIANT_RULE_MAX 160

typedef struct {
    char name[INVARIANT_NAME_MAX];
    char rule[INVARIANT_RULE_MAX];
    int severity;
    int satisfied;
} InvariantDescriptor;

typedef struct {
    InvariantDescriptor current;
    int initialized;
} InvariantState;

void invariant_init(void* state);
void invariant_run(void* state);
void invariant_cleanup(void* state);

/* Records exactly: an empty/over-long name or rule, or a
 * negative severity, is a no-op (never truncated into a
 * collision). The satisfied flag resets instead of being
 * invented: defining an invariant does not satisfy it. */
void invariant_define(InvariantState* is, const char* name, const char* rule, int severity);
/* Exactly 0/1 on a defined invariant; never coerced. */
void invariant_set_satisfied(InvariantState* is, int satisfied);
const InvariantDescriptor* invariant_descriptor(InvariantState* is);

/* Binary MSG_NOTIFY payload for invariant_handle_message
 * and invariants_handle_message: one producer-reported
 * invariant descriptor, recorded exactly; satisfaction
 * is the producer's assertion only. */
typedef struct {
    char name[INVARIANT_NAME_MAX]; /* nonempty, zero-padded */
    char rule[INVARIANT_RULE_MAX]; /* nonempty, zero-padded */
    int32_t severity;              /* >= 0, as reported */
    int32_t satisfied;             /* exactly 0/1 */
} InvariantReportMsg;

/* Real handler (dummy-handler tranche 23): MSG_NOTIFY
 * InvariantReportMsg records the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int invariant_handle_message(const Message* msg);

InvariantState* invariant_module_state(void);
Module* invariant_module(void);

#endif
