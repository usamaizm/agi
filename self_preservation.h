#ifndef SELF_PRESERVATION_H
#define SELF_PRESERVATION_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_SAFETY_RULES 32
#define MAX_SAFETY_RULE_LEN 64
#define MAX_THREATS 16

typedef struct {
    char description[64];
    float severity;
    float proximity; /* -1 = unreported */
    time_t detected;
    int active;
} Threat;

typedef struct {
    char rule[MAX_SAFETY_RULE_LEN];
    float strength;
    int times_fired;
} SafetyRule;

typedef struct {
    float survival_instinct;
    float caution_level;
    float integrity;
    Threat threats[MAX_THREATS];
    int threat_count;
    SafetyRule rules[MAX_SAFETY_RULES];
    int rule_count;
    time_t last_threat_assessment;
} SelfPreservationState;

void self_preservation_init(void* state);
void self_preservation_run(void* state);
void self_preservation_cleanup(void* state);

/* Appends exactly; a description that does not fit
 * whole, a duplicate, or a severity outside finite 0..1
 * rejects. Proximity stays unreported (-1) and integrity
 * is untouched instead of being docked by formula. */
int self_preservation_add_threat(SelfPreservationState* s, const char* description, float severity);
/* Appends exactly; a rule that does not fit whole, a
 * duplicate, or a strength outside finite 0..1 rejects. */
int self_preservation_add_rule(SelfPreservationState* s, const char* rule, float strength);
/* Exact mean severity*proximity over active threats with
 * a reported proximity, recorded as caution; -1 with
 * caution untouched when nothing is assessable, instead
 * of inventing a resting caution. */
float self_preservation_assess(SelfPreservationState* s);
int self_preservation_should_avoid(SelfPreservationState* s, const char* situation);
/* -1 on NULL instead of inventing an empty integrity. */
float self_preservation_get_integrity(SelfPreservationState* s);

/* Binary MSG_NOTIFY payload: one producer-reported threat
 * appended exactly, with survival/caution/integrity
 * totals recorded exactly; nothing is threatened,
 * assessed, or preserved by message and rules are
 * untouched. An empty description reports the totals
 * only, with a zero threat descriptor. Severity finite
 * 0..1, proximity -1 (unreported) or finite 0..1,
 * detected >= 0 (0 = unreported), active exactly 0/1,
 * totals finite 0..1, last assessment >= 0. */
typedef struct {
    char description[64];           /* zero-padded */
    float severity;                 /* finite 0..1 */
    float proximity;                /* -1 or finite 0..1 */
    int64_t detected;               /* >= 0 */
    int32_t active;                 /* exactly 0/1 */
    float survival_instinct;        /* finite 0..1 */
    float caution_level;            /* finite 0..1 */
    float integrity;                /* finite 0..1 */
    int64_t last_threat_assessment; /* >= 0 */
} SelfPreservationReportMsg;

/* Real handler (dummy-handler tranche 36): MSG_NOTIFY
 * SelfPreservationReportMsg appends the producer-reported
 * threat exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int self_preservation_handle_message(const Message* msg);

SelfPreservationState* self_preservation_module_state(void);
Module* self_preservation_module(void);

#endif
