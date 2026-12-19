#ifndef RESTRICT_H
#define RESTRICT_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_RESTRICTIONS 16
#define RULE_MAX 64

typedef struct {
    char rule[RULE_MAX];
    float severity;
} RestrictionEntry;

typedef struct {
    RestrictionEntry restrictions[MAX_RESTRICTIONS];
    int active_restrictions;
    float enforcement_level;
    time_t last_enforced;
} RestrictState;

/* Init invents no enforcement level and no enforcement
 * time: both start unreported (0). */
void restrict_init(void* state);
void restrict_run(void* state);
void restrict_cleanup(void* state);

/* Records the rule exactly; a rule that does not fit
 * whole, a duplicate rule, or a severity outside finite
 * 0..1 rejects untouched instead of truncating into a
 * collision or clamping. Returns the entry index. */
int restrict_add(RestrictState* rs, const char* rule, float severity);
/* 1 when a recorded rule matches, 0 when none does, -1
 * for an invalid query instead of inventing no match. */
int restrict_check(RestrictState* rs, const char* action, float* severity_out);
int restrict_remove(RestrictState* rs, int index);
/* -1 on NULL instead of inventing an empty count. */
int restrict_get_count(const RestrictState* rs);
/* Exactly finite 0..1; anything else leaves the level
 * untouched instead of clamping. */
void restrict_set_enforcement(RestrictState* rs, float level);

/* Binary MSG_NOTIFY payload: producer-reported entry
 * appended exactly with the enforcement totals recorded
 * exactly; nothing is enforced by message. An empty rule
 * reports the totals only (severity 0, nothing appended);
 * a nonempty rule is zero-padded, a duplicate rejects,
 * severity and enforcement are finite 0..1, and
 * last_enforced is >= 0 (0 = unreported). */
typedef struct {
    char rule[RULE_MAX];       /* zero-padded */
    float severity;            /* finite 0..1 */
    float enforcement_level;   /* finite 0..1 */
    int64_t last_enforced;     /* >= 0 */
} RestrictReportMsg;

/* Real handler (dummy-handler tranche 35): MSG_NOTIFY
 * RestrictReportMsg appends the producer-reported entry
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int restrict_handle_message(const Message* msg);

RestrictState* restrict_module_state(void);
Module* restrict_module(void);

#endif
