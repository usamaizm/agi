#ifndef RESOURCE_BUDGET_H
#define RESOURCE_BUDGET_H

#include "module.h"

#define RESOURCE_BUDGET_MAX_MODULES 128

typedef struct {
    char module_name[32];
    int tick_budget;
    int ticks_used;
    int message_budget;
    int messages_used;
    int mutation_budget;
    int mutations_used;
} ResourceBudgetEntry;

typedef struct {
    ResourceBudgetEntry entries[RESOURCE_BUDGET_MAX_MODULES];
    int entry_count;
    int violations;
} ResourceBudgetState;

void resource_budget_init(void* state);
void resource_budget_run(void* state);
void resource_budget_cleanup(void* state);

int resource_budget_set(ResourceBudgetState* rb, const char* module_name, int ticks, int messages, int mutations);
int resource_budget_consume_tick(ResourceBudgetState* rb, const char* module_name);
int resource_budget_consume_message(ResourceBudgetState* rb, const char* module_name);
int resource_budget_consume_mutation(ResourceBudgetState* rb, const char* module_name);
void resource_budget_reset_cycle(ResourceBudgetState* rb);

ResourceBudgetState* resource_budget_module_state(void);
Module* resource_budget_module(void);

#endif
