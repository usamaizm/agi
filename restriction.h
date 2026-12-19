#ifndef RESTRICTION_H
#define RESTRICTION_H

#include "module.h"
#include "port.h"

#define POLICY_TEXT_MAX 128

typedef struct {
    char policy_text[POLICY_TEXT_MAX];
    int category;
    int is_active;
    int violation_count;
    float threshold;
    float penalty;
} RestrictionState;

void restriction_init(void* state);
void restriction_run(void* state);
void restriction_cleanup(void* state);

/* Define records a policy exactly once (invalid input or an
 * already-defined policy is a no-op) and never resets the
 * violation history. Penalty is producer-reported only:
 * violate counts exactly and ticking compounds nothing. */
void restriction_define(RestrictionState* rs, const char* policy, int category, float threshold);
int restriction_violate(RestrictionState* rs);
float restriction_get_penalty(RestrictionState* rs);

/* Binary MSG_NOTIFY payload for restriction_handle_message. */
typedef struct {
    char policy_text[POLICY_TEXT_MAX]; /* zero-padded, non-empty */
    int32_t category;  /* >= 0, producer-reported */
    int32_t is_active; /* exactly 0 or 1 */
    float threshold;   /* finite, 0..1, producer-reported */
    float penalty;     /* finite, 0..1, producer-reported */
} RestrictionReportMsg;

/* Real handler (dummy-handler tranche 15): MSG_NOTIFY
 * RestrictionReportMsg records one producer-reported
 * restriction exactly; an already-defined policy rejects
 * instead of being silently replaced, and violation_count
 * is untouched. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int restriction_handle_message(const Message* msg);

RestrictionState* restriction_module_state(void);
Module* restriction_module(void);

#endif
