#ifndef RESOURCE_BUDGET_H
#define RESOURCE_BUDGET_H

#include "module.h"
#include "port.h"
#include <stdint.h>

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
/* A tick starts a new budget cycle: used counts reset,
 * budgets and violations stay exactly as recorded. */
void resource_budget_run(void* state);
void resource_budget_cleanup(void* state);

/* Sets budgets exactly; a name that does not fit whole
 * or a negative budget rejects instead of truncating
 * into a collision or silently meaning unlimited. Used
 * counts are untouched. */
int resource_budget_set(ResourceBudgetState* rb, const char* module_name, int ticks, int messages, int mutations);
int resource_budget_consume_tick(ResourceBudgetState* rb, const char* module_name);
int resource_budget_consume_message(ResourceBudgetState* rb, const char* module_name);
int resource_budget_consume_mutation(ResourceBudgetState* rb, const char* module_name);
void resource_budget_reset_cycle(ResourceBudgetState* rb);

/* Binary MSG_NOTIFY payload: one producer-reported entry
 * appended exactly, with violations recorded exactly;
 * nothing is budgeted or consumed by message. A duplicate
 * module rejects (the explicit set API updates budgets).
 * Budgets, used counts, and violations are all >= 0; a
 * used count may exceed a budget lowered after use. */
typedef struct {
    char module_name[32];    /* zero-padded, nonempty */
    int32_t tick_budget;     /* >= 0 */
    int32_t ticks_used;      /* >= 0 */
    int32_t message_budget;  /* >= 0 */
    int32_t messages_used;   /* >= 0 */
    int32_t mutation_budget; /* >= 0 */
    int32_t mutations_used;  /* >= 0 */
    int32_t violations;      /* >= 0 */
} ResourceBudgetReportMsg;

/* Real handler (dummy-handler tranche 36): MSG_NOTIFY
 * ResourceBudgetReportMsg appends the producer-reported
 * entry exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int resource_budget_handle_message(const Message* msg);

ResourceBudgetState* resource_budget_module_state(void);
Module* resource_budget_module(void);

#endif
