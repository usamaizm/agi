#ifndef MUTATIONS_H
#define MUTATIONS_H

#include "mutation.h"
#include "port.h"

#define MUTATIONS_MAX 256

typedef struct {
    MutationDescriptor entries[MUTATIONS_MAX];
    int mutation_count;
    int approved_count;
    int next_id;
} MutationsState;

/* Init/cleanup clear the ledger (next_id 1). */
void mutations_init(void* state);
void mutations_run(void* state);
void mutations_cleanup(void* state);

/* Append a descriptor exactly, returning its index or
 * -1 untouched: text must be non-empty and terminated,
 * risk -1 (unreported) or finite in [0,1], approved
 * exactly 0/1, duplicate ids and duplicate
 * target+operation pairs reject, full rejects. An id
 * <= 0 is assigned next_id (established contract);
 * approved_count is maintained immediately. */
int mutations_add(MutationsState* ms, const MutationDescriptor* descriptor);
/* Approval is an explicit caller action, exactly 0/1;
 * no message approves. */
int mutations_set_approved(MutationsState* ms, int id, int approved);
/* NULL returns 0 (established contract). */
int mutations_count(MutationsState* ms);

/* Binary MSG_NOTIFY payload: appends the producer-reported
 * descriptor exactly (text zero-padded and
 * message-bounded; longer text via mutations_add) with
 * approved/approved_count/next_id assertions. An empty
 * target is a totals-only assertion matching the current
 * approved_count/next_id exactly. A report claiming
 * approved=1 rejects: approval is explicit-only.
 * Nothing mutates by message. */
typedef struct {
    int32_t id;
    char target[64];
    char operation[32];
    char rationale[96];
    float risk;
    int32_t approved;
    int32_t approved_count;
    int32_t next_id;
} MutationsReportMsg;

/* Real handler (dummy-handler tranche 41): MSG_NOTIFY
 * MutationsReportMsg appends the producer-reported
 * descriptor. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int mutations_handle_message(const Message* msg);

MutationsState* mutations_module_state(void);
Module* mutations_module(void);

#endif
