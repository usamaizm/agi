#include "resource_budget.h"
#include "memory_safety.h"

#include <limits.h>
#include <stddef.h>
#include <string.h>

static ResourceBudgetState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL, and nonempty. */
static int resource_budget_field(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int resource_budget_counts_valid(
    const ResourceBudgetState* rb) {
    return rb->entry_count >= 0 &&
           rb->entry_count <= RESOURCE_BUDGET_MAX_MODULES;
}

static ResourceBudgetEntry* find_entry(ResourceBudgetState* rb,
                                       const char* module_name) {
    if (!rb || !module_name ||
        !resource_budget_counts_valid(rb)) {
        return NULL;
    }
    for (int i = 0; i < rb->entry_count; i++) {
        if (strcmp(rb->entries[i].module_name, module_name) == 0) {
            return &rb->entries[i];
        }
    }
    return NULL;
}

void resource_budget_init(void* state_ptr) {
    ResourceBudgetState* rb = (ResourceBudgetState*)state_ptr;
    if (!rb) return;
    memset(rb, 0, sizeof(*rb));
}

void resource_budget_run(void* state_ptr) {
    ResourceBudgetState* rb = (ResourceBudgetState*)state_ptr;
    if (rb) resource_budget_reset_cycle(rb);
}

void resource_budget_cleanup(void* state_ptr) {
    resource_budget_init(state_ptr);
}

int resource_budget_set(ResourceBudgetState* rb,
                        const char* module_name, int ticks,
                        int messages, int mutations) {
    if (!rb || !module_name || module_name[0] == '\0' ||
        strlen(module_name) >= sizeof(rb->entries[0].module_name) ||
        ticks < 0 || messages < 0 || mutations < 0 ||
        !resource_budget_counts_valid(rb)) {
        return -1;
    }
    ResourceBudgetEntry* entry = find_entry(rb, module_name);
    if (!entry) {
        if (rb->entry_count >= RESOURCE_BUDGET_MAX_MODULES) {
            return -1;
        }
        entry = &rb->entries[rb->entry_count];
        memset(entry, 0, sizeof(*entry));
        safe_strcpy(entry->module_name, module_name,
                    sizeof(entry->module_name));
        rb->entry_count++;
    }
    entry->tick_budget = ticks;
    entry->message_budget = messages;
    entry->mutation_budget = mutations;
    return 0;
}

static int consume(ResourceBudgetState* rb,
                   const char* module_name, int budget_offset,
                   int used_offset) {
    ResourceBudgetEntry* entry = find_entry(rb, module_name);
    if (!entry) return -1;
    int* budget = (int*)((char*)entry + budget_offset);
    int* used = (int*)((char*)entry + used_offset);
    if (*budget < 0 || *used < 0) return -1;
    if (*used >= *budget) {
        if (rb->violations >= 0 && rb->violations < INT_MAX) {
            rb->violations++;
        }
        return -1;
    }
    (*used)++;
    return 0;
}

int resource_budget_consume_tick(ResourceBudgetState* rb,
                                 const char* module_name) {
    return consume(rb, module_name,
                   (int)offsetof(ResourceBudgetEntry, tick_budget),
                   (int)offsetof(ResourceBudgetEntry, ticks_used));
}

int resource_budget_consume_message(ResourceBudgetState* rb,
                                    const char* module_name) {
    return consume(rb, module_name,
                   (int)offsetof(ResourceBudgetEntry, message_budget),
                   (int)offsetof(ResourceBudgetEntry, messages_used));
}

int resource_budget_consume_mutation(ResourceBudgetState* rb,
                                     const char* module_name) {
    return consume(rb, module_name,
                   (int)offsetof(ResourceBudgetEntry, mutation_budget),
                   (int)offsetof(ResourceBudgetEntry, mutations_used));
}

void resource_budget_reset_cycle(ResourceBudgetState* rb) {
    if (!rb || !resource_budget_counts_valid(rb)) return;
    for (int i = 0; i < rb->entry_count; i++) {
        rb->entries[i].ticks_used = 0;
        rb->entries[i].messages_used = 0;
        rb->entries[i].mutations_used = 0;
    }
}

int resource_budget_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ResourceBudgetReportMsg)) {
        return -1;
    }
    ResourceBudgetReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!resource_budget_field(payload.module_name,
                               sizeof(payload.module_name)) ||
        payload.tick_budget < 0 || payload.ticks_used < 0 ||
        payload.message_budget < 0 || payload.messages_used < 0 ||
        payload.mutation_budget < 0 ||
        payload.mutations_used < 0 || payload.violations < 0 ||
        !resource_budget_counts_valid(&state) ||
        state.entry_count >= RESOURCE_BUDGET_MAX_MODULES ||
        find_entry(&state, payload.module_name)) {
        return -1;
    }
    ResourceBudgetEntry* entry = &state.entries[state.entry_count];
    memset(entry, 0, sizeof(*entry));
    memcpy(entry->module_name, payload.module_name,
           sizeof(entry->module_name));
    entry->tick_budget = payload.tick_budget;
    entry->ticks_used = payload.ticks_used;
    entry->message_budget = payload.message_budget;
    entry->messages_used = payload.messages_used;
    entry->mutation_budget = payload.mutation_budget;
    entry->mutations_used = payload.mutations_used;
    state.entry_count++;
    state.violations = payload.violations;
    return 0;
}

ResourceBudgetState* resource_budget_module_state(void) {
    return &state;
}

Module* resource_budget_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "resource_budget", &state,
                      resource_budget_init, resource_budget_run,
                      resource_budget_cleanup);
    }
    return &m;
}
