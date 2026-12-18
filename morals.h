#ifndef MORALS_H
#define MORALS_H

#include "module.h"
#include "port.h"
#include <time.h>

#define MAX_MORAL_RULES 32
#define MAX_RULE_LEN 64

typedef struct {
    char rule[MAX_RULE_LEN];
    float strength;
    time_t established;
    int times_applied;
} MoralRule;

typedef struct {
    MoralRule rules[MAX_MORAL_RULES];
    int rule_count;
    float moral_compass;
    time_t last_dilemma;
} MoralsState;

void morals_init(void* state);
void morals_run(void* state);
void morals_cleanup(void* state);

int morals_add_rule(MoralsState* m, const char* rule, float strength);
int morals_evaluate(MoralsState* m, const char* action);
float morals_get_compass(MoralsState* m);

/* Binary MSG_NOTIFY payload for morals_handle_message. Text field
 * is NUL-terminated and zero-padded. */
typedef struct {
    char rule[MAX_RULE_LEN];
    float strength; /* finite, 0..1 */
} MoralRuleMsg;

/* Real handler (dummy-handler tranche 4): MSG_NOTIFY with an exact
 * MoralRuleMsg records a producer-reported moral rule. The handler
 * derives no virtue from it: moral_compass is never moved by
 * message or by morals_run. Any other type/size, malformed text
 * field, non-finite/out-of-range strength, or a full table is
 * rejected (-1) with state untouched. */
int morals_handle_message(const Message* msg);

MoralsState* morals_module_state(void);
Module* morals_module(void);

#endif
