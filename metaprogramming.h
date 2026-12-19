#ifndef METAPROGRAMMING_H
#define METAPROGRAMMING_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "module.h"
#include "port.h"
#include <time.h>

#define MAX_RULES 32
#define RULE_NAME_MAX 24
#define MAX_CODE_SIZE 256

typedef enum {
    RULE_TYPE_MODIFY_WEIGHT = 1,
    RULE_TYPE_CHANGE_THRESHOLD = 2,
    RULE_TYPE_ADD_BEHAVIOR = 3,
    RULE_TYPE_REMOVE_BEHAVIOR = 4,
    RULE_TYPE_CHANGE_CONNECTION = 5,
    RULE_TYPE_REWRITE = 6
} RuleType;

typedef struct {
    char name[RULE_NAME_MAX];
    RuleType type;
    float condition;
    float strength;
    bool active;
    int trigger_count;
    int success_count;
    int failure_count;
} MetaRule;

typedef struct {
    MetaRule rules[MAX_RULES];
    int rule_count;
    int total_modifications;
    int successful_modifications;
    float adaptation_rate; /* -1 = unreported */
    float learning_rate;   /* -1 = unreported */
    bool auto_reflect_enabled;
    time_t last_reflection;
    long reflection_interval;
} MetaProgrammingState;

void metapgm_init(void* state);
void metapgm_run(void* state);
void metapgm_cleanup(void* state);

/* Records a rule exactly; a duplicate name, a type outside
 * 1..6, a non-finite condition, or a negative/non-finite
 * strength records nothing, and a name that does not fit
 * whole is never truncated into a collision. */
int metapgm_add_rule(MetaProgrammingState* m, const char* name, RuleType type, float condition, float strength);
int metapgm_remove_rule(MetaProgrammingState* m, const char* name);
int metapgm_enable_rule(MetaProgrammingState* m, const char* name);
int metapgm_disable_rule(MetaProgrammingState* m, const char* name);

/* Refused (-1, counts untouched) until a real modification
 * adapter exists; applying a rule used to count a success
 * nothing performed. */
int metapgm_apply_rule(MetaProgrammingState* m, const char* name, void* target);
/* Exact active-rule count, or -1 on NULL/invalid state. */
int metapgm_evaluate_rules(MetaProgrammingState* m);
/* Refused (-1) until a real code-writing adapter exists;
 * it used to claim a code modification it never wrote. */
int metapgm_write_code(MetaProgrammingState* m, const char* name, const char* code);

/* Binary MSG_NOTIFY payload: appends the producer-reported
 * rule exactly with modification totals; an empty name
 * records totals only. Rates are -1 (unreported) or finite
 * (adaptation 0..1, learning >= 0); nothing is modified,
 * reflected on, or written by message. */
typedef struct {
    char name[RULE_NAME_MAX];         /* zero-padded; empty = totals only */
    int32_t type;                     /* 1..6 when name nonempty */
    float condition;                  /* finite */
    float strength;                   /* finite >= 0 */
    int32_t active;                   /* exactly 0/1 */
    int32_t trigger_count;            /* >= 0 */
    int32_t success_count;            /* >= 0, success+failure <= trigger */
    int32_t failure_count;            /* >= 0 */
    int32_t total_modifications;      /* >= 0 */
    int32_t successful_modifications; /* 0..total_modifications */
    float adaptation_rate;            /* -1 or finite 0..1 */
    float learning_rate;              /* -1 or finite >= 0 */
    int32_t auto_reflect_enabled;     /* exactly 0/1 */
    int32_t reflection_interval;      /* >= 0 */
} MetaprogrammingReportMsg;

/* Real handler (dummy-handler tranche 38): MSG_NOTIFY
 * MetaprogrammingReportMsg appends the producer-reported
 * rule exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int metaprogramming_handle_message(const Message* msg);

MetaProgrammingState* metapgm_module_state(void);
Module* metapgm_module(void);

#endif
