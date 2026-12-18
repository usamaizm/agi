#ifndef RESTRICTIONS_H
#define RESTRICTIONS_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_POLICIES 32
#define POLICY_STR_MAX 128

typedef struct {
    char policy[POLICY_STR_MAX];
    int category;
    float threshold;
    int violation_count;
    float current_penalty;
} PolicyEntry;

typedef struct {
    PolicyEntry policies[MAX_POLICIES];
    int policy_count;
    float global_enforcement;
    time_t last_review;
} RestrictionsState;

void restrictions_init(void* state);
void restrictions_run(void* state);
void restrictions_cleanup(void* state);

int restrictions_add(RestrictionsState* rs, const char* policy, int category, float threshold);
float restrictions_evaluate(RestrictionsState* rs, const char* action);
int restrictions_review_all(RestrictionsState* rs);
void restrictions_clear(RestrictionsState* rs);

/* Binary MSG_NOTIFY payload for restrictions_handle_message.
 * Text field is NUL-terminated and zero-padded. */
typedef struct {
    char policy[POLICY_STR_MAX];
    int32_t category;
    float threshold; /* finite, 0..1 */
} RestrictionPolicyMsg;

/* Real handler (dummy-handler tranche 4): MSG_NOTIFY with an exact
 * RestrictionPolicyMsg records a producer-reported restriction
 * policy. Enforcement strength and penalties are not moved by
 * message or by restrictions_run. Any other type/size, malformed
 * text field, non-finite/out-of-range threshold, or a full table
 * is rejected (-1) with state untouched. */
int restrictions_handle_message(const Message* msg);

RestrictionsState* restrictions_module_state(void);
Module* restrictions_module(void);

#endif
