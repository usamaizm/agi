#include "resource_budget.h"
#include <string.h>

static ResourceBudgetState state = {0};

static ResourceBudgetEntry* find_entry(ResourceBudgetState* rb, const char* module_name) {
    if (!rb || !module_name) return NULL;
    for (int i = 0; i < rb->entry_count; i++) {
        if (strcmp(rb->entries[i].module_name, module_name) == 0) return &rb->entries[i];
    }
    return NULL;
}

void resource_budget_init(void* state_ptr) {
    ResourceBudgetState* rb = (ResourceBudgetState*)state_ptr;
    if (!rb) return;
    memset(rb, 0, sizeof(ResourceBudgetState));
}

void resource_budget_run(void* state_ptr) {
    ResourceBudgetState* rb = (ResourceBudgetState*)state_ptr;
    if (rb) resource_budget_reset_cycle(rb);
}

void resource_budget_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int resource_budget_set(ResourceBudgetState* rb, const char* module_name, int ticks, int messages, int mutations) {
    if (!rb || !module_name) return -1;
    ResourceBudgetEntry* e = find_entry(rb, module_name);
    if (!e) {
        if (rb->entry_count >= RESOURCE_BUDGET_MAX_MODULES) return -1;
        e = &rb->entries[rb->entry_count++];
        strncpy(e->module_name, module_name, sizeof(e->module_name) - 1);
        e->module_name[sizeof(e->module_name) - 1] = '\0';
    }
    e->tick_budget = ticks;
    e->message_budget = messages;
    e->mutation_budget = mutations;
    return 0;
}

int resource_budget_consume_tick(ResourceBudgetState* rb, const char* module_name) {
    ResourceBudgetEntry* e = find_entry(rb, module_name);
    if (!e) return -1;
    if (e->tick_budget >= 0 && e->ticks_used >= e->tick_budget) {
        rb->violations++;
        return -1;
    }
    e->ticks_used++;
    return 0;
}

int resource_budget_consume_message(ResourceBudgetState* rb, const char* module_name) {
    ResourceBudgetEntry* e = find_entry(rb, module_name);
    if (!e) return -1;
    if (e->message_budget >= 0 && e->messages_used >= e->message_budget) {
        rb->violations++;
        return -1;
    }
    e->messages_used++;
    return 0;
}

int resource_budget_consume_mutation(ResourceBudgetState* rb, const char* module_name) {
    ResourceBudgetEntry* e = find_entry(rb, module_name);
    if (!e) return -1;
    if (e->mutation_budget >= 0 && e->mutations_used >= e->mutation_budget) {
        rb->violations++;
        return -1;
    }
    e->mutations_used++;
    return 0;
}

void resource_budget_reset_cycle(ResourceBudgetState* rb) {
    if (!rb) return;
    for (int i = 0; i < rb->entry_count; i++) {
        rb->entries[i].ticks_used = 0;
        rb->entries[i].messages_used = 0;
        rb->entries[i].mutations_used = 0;
    }
}

ResourceBudgetState* resource_budget_module_state(void) {
    return &state;
}

Module* resource_budget_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "resource_budget", &state, resource_budget_init, resource_budget_run, resource_budget_cleanup);
    }
    return &m;
}
