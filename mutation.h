#ifndef MUTATION_H
#define MUTATION_H

#include "module.h"
#include "port.h"

#define MUTATION_TEXT_MAX 160

typedef struct {
    int id;
    char target[MUTATION_TEXT_MAX];
    char operation[48];
    char rationale[MUTATION_TEXT_MAX];
    float risk;
    int approved;
} MutationDescriptor;

typedef struct {
    MutationDescriptor current;
    int initialized;
} MutationState;

/* Init/cleanup clear the descriptor; risk starts
 * unreported (-1) once defined. */
void mutation_init(void* state);
void mutation_run(void* state);
void mutation_cleanup(void* state);

/* Define the current descriptor exactly: oversize or
 * empty text and non-positive ids reject untouched
 * instead of truncating into a collision. Defining
 * resets risk to unreported and approval to 0 — a stale
 * approval never carries to a new mutation. */
void mutation_define(MutationState* ms, int id, const char* target, const char* operation, const char* rationale);
/* Risk is -1 (unreported) or finite in [0,1], never
 * clamped; only on a defined descriptor. */
void mutation_set_risk(MutationState* ms, float risk);
/* Approval is an explicit caller action, exactly 0/1,
 * only on a defined descriptor; no message approves. */
void mutation_set_approved(MutationState* ms, int approved);
/* NULL while undefined (established contract). */
const MutationDescriptor* mutation_descriptor(MutationState* ms);

/* Binary MSG_NOTIFY payload: defines the producer-reported
 * current descriptor exactly (text zero-padded and
 * message-bounded; longer text via mutation_define).
 * An empty target is a totals-only assertion matching the
 * current id/risk/approval exactly. A report claiming
 * approved=1 rejects: approval is explicit-only and the
 * current approval flag is untouched. Nothing mutates
 * by message. */
typedef struct {
    int32_t id;
    char target[64];
    char operation[32];
    char rationale[96];
    float risk;
    int32_t approved;
} MutationReportMsg;

/* Real handler (dummy-handler tranche 41): MSG_NOTIFY
 * MutationReportMsg records the producer-reported
 * descriptor. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int mutation_handle_message(const Message* msg);

MutationState* mutation_module_state(void);
Module* mutation_module(void);

#endif
