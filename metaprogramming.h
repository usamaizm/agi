#ifndef METAPROGRAMMING_H
#define METAPROGRAMMING_H

#include <stdbool.h>
#include <stddef.h>
#include "module.h"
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
    float adaptation_rate;
    float learning_rate;
    bool auto_reflect_enabled;
    time_t last_reflection;
    long reflection_interval;
} MetaProgrammingState;

void metapgm_init(void* state);
void metapgm_run(void* state);
void metapgm_cleanup(void* state);

int metapgm_add_rule(MetaProgrammingState* m, const char* name, RuleType type, float condition, float strength);
int metapgm_remove_rule(MetaProgrammingState* m, const char* name);
int metapgm_enable_rule(MetaProgrammingState* m, const char* name);
int metapgm_disable_rule(MetaProgrammingState* m, const char* name);

int metapgm_apply_rule(MetaProgrammingState* m, const char* name, void* target);
int metapgm_evaluate_rules(MetaProgrammingState* m);
int metapgm_write_code(MetaProgrammingState* m, const char* name, const char* code);

MetaProgrammingState* metapgm_module_state(void);
Module* metapgm_module(void);

#endif