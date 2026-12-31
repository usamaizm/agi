#include "resource_governor.h"

#include <limits.h>
#include <stddef.h>
#include <string.h>

static ResourceGovernorState governor_state = {0};

static int kind_valid(ResourceGovernorKind kind) {
    return kind >= RESOURCE_GOVERNOR_TICK &&
           kind < RESOURCE_GOVERNOR_KIND_COUNT;
}

static int state_valid(const ResourceGovernorState* state) {
    return state != NULL && state->initialized;
}

void resource_governor_init(void* state_ptr) {
    ResourceGovernorState* state = (ResourceGovernorState*)state_ptr;
    if (!state) return;
    /* Re-init with live byte charge would forget the charge;
     * leave the accounting intact instead. */
    if (state->initialized &&
        state->used[RESOURCE_GOVERNOR_BYTE] > 0) {
        return;
    }
    memset(state, 0, sizeof(*state));
    resource_budget_init(&state->budgets);
    state->ceiling[RESOURCE_GOVERNOR_TICK] =
        RESOURCE_GOVERNOR_DEFAULT_TICK_CEILING;
    state->ceiling[RESOURCE_GOVERNOR_MESSAGE] =
        RESOURCE_GOVERNOR_DEFAULT_MESSAGE_CEILING;
    state->ceiling[RESOURCE_GOVERNOR_MUTATION] =
        RESOURCE_GOVERNOR_DEFAULT_MUTATION_CEILING;
    state->ceiling[RESOURCE_GOVERNOR_BYTE] =
        RESOURCE_GOVERNOR_DEFAULT_BYTE_CEILING;
    state->initialized = 1;
}

void resource_governor_run(void* state_ptr) {
    ResourceGovernorState* state = (ResourceGovernorState*)state_ptr;
    if (!state_valid(state)) return;
    /* New cycle: per-cycle use resets, live bytes do not. */
    resource_budget_reset_cycle(&state->budgets);
    state->used[RESOURCE_GOVERNOR_TICK] = 0;
    state->used[RESOURCE_GOVERNOR_MESSAGE] = 0;
    state->used[RESOURCE_GOVERNOR_MUTATION] = 0;
    state->cycles++;
}

void resource_governor_cleanup(void* state_ptr) {
    ResourceGovernorState* state = (ResourceGovernorState*)state_ptr;
    if (!state) return;
    if (state->initialized &&
        state->used[RESOURCE_GOVERNOR_BYTE] > 0) {
        return; /* live charge stays visible, never forgotten */
    }
    memset(state, 0, sizeof(*state));
}

int resource_governor_set_ceiling(ResourceGovernorState* state,
                                  ResourceGovernorKind kind,
                                  uint64_t ceiling) {
    if (!state_valid(state) || !kind_valid(kind) ||
        ceiling > RESOURCE_GOVERNOR_MAX_CEILING) {
        return -1;
    }
    state->ceiling[kind] = ceiling;
    return 0;
}

int resource_governor_set_module_quota(ResourceGovernorState* state,
                                       const char* module_name,
                                       int ticks, int messages,
                                       int mutations) {
    if (!state_valid(state)) return -1;
    return resource_budget_set(&state->budgets, module_name,
                               ticks, messages, mutations);
}

/* Peek the module's remaining quota without consuming, so a
 * global-ceiling denial never spends module quota and a quota
 * denial never spends global ceiling. */
static int module_remaining(const ResourceGovernorState* state,
                            const char* module_name,
                            ResourceGovernorKind kind,
                            uint64_t* remaining) {
    if (!module_name || module_name[0] == '\0') return -1;
    if (state->budgets.entry_count < 0 ||
        state->budgets.entry_count >
            RESOURCE_BUDGET_MAX_MODULES) {
        return -1;
    }
    for (int i = 0; i < state->budgets.entry_count; i++) {
        const ResourceBudgetEntry* entry = &state->budgets.entries[i];
        if (strcmp(entry->module_name, module_name) != 0) continue;
        int budget;
        int used;
        switch (kind) {
            case RESOURCE_GOVERNOR_TICK:
                budget = entry->tick_budget;
                used = entry->ticks_used;
                break;
            case RESOURCE_GOVERNOR_MESSAGE:
                budget = entry->message_budget;
                used = entry->messages_used;
                break;
            case RESOURCE_GOVERNOR_MUTATION:
                budget = entry->mutation_budget;
                used = entry->mutations_used;
                break;
            default:
                return -1;
        }
        if (budget < 0 || used < 0) return -1;
        *remaining = used >= budget ? 0 : (uint64_t)(budget - used);
        return 0;
    }
    return -1; /* no quota set: denied, never unlimited */
}

int resource_governor_consume(ResourceGovernorState* state,
                              const char* module_name,
                              ResourceGovernorKind kind,
                              uint64_t amount) {
    if (!state_valid(state) || amount == 0 ||
        (kind != RESOURCE_GOVERNOR_TICK &&
         kind != RESOURCE_GOVERNOR_MESSAGE &&
         kind != RESOURCE_GOVERNOR_MUTATION)) {
        return -1;
    }
    uint64_t remaining = 0;
    if (module_remaining(state, module_name, kind, &remaining) != 0 ||
        amount > remaining ||
        state->used[kind] > state->ceiling[kind] ||
        amount > state->ceiling[kind] - state->used[kind]) {
        state->denied[kind]++;
        return -1;
    }
    /* Prechecked to fit; delegate the per-module accounting. */
    for (uint64_t i = 0; i < amount; i++) {
        int rc;
        switch (kind) {
            case RESOURCE_GOVERNOR_TICK:
                rc = resource_budget_consume_tick(&state->budgets,
                                                  module_name);
                break;
            case RESOURCE_GOVERNOR_MESSAGE:
                rc = resource_budget_consume_message(&state->budgets,
                                                     module_name);
                break;
            default:
                rc = resource_budget_consume_mutation(&state->budgets,
                                                      module_name);
                break;
        }
        if (rc != 0) { /* cannot happen after the precheck */
            state->denied[kind]++;
            return -1;
        }
    }
    state->used[kind] += amount;
    state->admitted[kind] += amount;
    return 0;
}

int resource_governor_charge_bytes(ResourceGovernorState* state,
                                   uint64_t amount) {
    if (!state_valid(state) || amount == 0) return -1;
    if (state->used[RESOURCE_GOVERNOR_BYTE] >
            state->ceiling[RESOURCE_GOVERNOR_BYTE] ||
        amount > state->ceiling[RESOURCE_GOVERNOR_BYTE] -
                     state->used[RESOURCE_GOVERNOR_BYTE]) {
        state->denied[RESOURCE_GOVERNOR_BYTE]++;
        return -1;
    }
    state->used[RESOURCE_GOVERNOR_BYTE] += amount;
    state->admitted[RESOURCE_GOVERNOR_BYTE] += amount;
    return 0;
}

int resource_governor_release_bytes(ResourceGovernorState* state,
                                    uint64_t amount) {
    if (!state_valid(state) || amount == 0 ||
        amount > state->used[RESOURCE_GOVERNOR_BYTE]) {
        return -1; /* over-release rejects, accounting untouched */
    }
    state->used[RESOURCE_GOVERNOR_BYTE] -= amount;
    return 0;
}

unsigned resource_governor_pressure_per_mille(
    const ResourceGovernorState* state) {
    if (!state_valid(state)) return 1000;
    unsigned worst = 0;
    for (int kind = 0; kind < RESOURCE_GOVERNOR_KIND_COUNT; kind++) {
        uint64_t ceiling = state->ceiling[kind];
        uint64_t used = state->used[kind];
        unsigned per_mille;
        if (ceiling == 0 || used >= ceiling) {
            per_mille = 1000;
        } else {
            per_mille = (unsigned)((used * 1000ULL) / ceiling);
        }
        if (per_mille > worst) worst = per_mille;
    }
    return worst;
}

ResourceGovernorPressure resource_governor_pressure(
    const ResourceGovernorState* state) {
    unsigned per_mille = resource_governor_pressure_per_mille(state);
    if (per_mille >= 1000) return RESOURCE_GOVERNOR_PRESSURE_EXHAUSTED;
    if (per_mille >= 900) return RESOURCE_GOVERNOR_PRESSURE_CRITICAL;
    if (per_mille >= 700) return RESOURCE_GOVERNOR_PRESSURE_WARN;
    return RESOURCE_GOVERNOR_PRESSURE_NORMAL;
}

int resource_governor_admit(const ResourceGovernorState* state,
                            ResourceGovernorPriority priority) {
    if (!state_valid(state) ||
        priority < RESOURCE_GOVERNOR_PRIORITY_LOW ||
        priority > RESOURCE_GOVERNOR_PRIORITY_CRITICAL) {
        return -1;
    }
    switch (resource_governor_pressure(state)) {
        case RESOURCE_GOVERNOR_PRESSURE_NORMAL:
        case RESOURCE_GOVERNOR_PRESSURE_WARN:
            return 0;
        case RESOURCE_GOVERNOR_PRESSURE_CRITICAL:
            return priority >= RESOURCE_GOVERNOR_PRIORITY_HIGH ? 0 : -1;
        case RESOURCE_GOVERNOR_PRESSURE_EXHAUSTED:
        default:
            return -1;
    }
}

int resource_governor_snapshot(const ResourceGovernorState* state,
                               ResourceGovernorSnapshot* out) {
    if (!state_valid(state) || !out) return -1;
    memset(out, 0, sizeof(*out));
    memcpy(out->ceiling, state->ceiling, sizeof(out->ceiling));
    memcpy(out->used, state->used, sizeof(out->used));
    memcpy(out->admitted, state->admitted, sizeof(out->admitted));
    memcpy(out->denied, state->denied, sizeof(out->denied));
    out->cycles = state->cycles;
    out->pressure_per_mille =
        resource_governor_pressure_per_mille(state);
    out->pressure = resource_governor_pressure(state);
    out->module_quotas = state->budgets.entry_count;
    return 0;
}

/* Name field: NUL-terminated within the field, zero-padded
 * past the NUL. Empty is valid here; callers decide. */
static int name_field_valid(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

int resource_governor_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_REQUEST || msg->is_remote ||
        msg->size != sizeof(ResourceGovernorCommandMsg)) {
        return -1;
    }
    ResourceGovernorCommandMsg command;
    memcpy(&command, msg->data, sizeof(command));
    if (command.magic != RESOURCE_GOVERNOR_COMMAND_MAGIC ||
        !name_field_valid(command.module_name,
                          sizeof(command.module_name))) {
        return -1;
    }
    ResourceGovernorState* state = resource_governor_module_state();
    int named = command.module_name[0] != '\0';
    switch ((ResourceGovernorCommand)command.command) {
        case RESOURCE_GOVERNOR_COMMAND_SET_CEILING:
            if (named || command.priority != 0 ||
                command.amount2 != 0 || command.amount3 != 0 ||
                command.kind >= RESOURCE_GOVERNOR_KIND_COUNT) {
                return -1;
            }
            return resource_governor_set_ceiling(
                state, (ResourceGovernorKind)command.kind,
                command.amount);
        case RESOURCE_GOVERNOR_COMMAND_SET_MODULE_QUOTA:
            if (!named || command.kind != 0 ||
                command.priority != 0 ||
                command.amount > (uint64_t)INT_MAX ||
                command.amount2 > (uint64_t)INT_MAX ||
                command.amount3 > (uint64_t)INT_MAX) {
                return -1;
            }
            return resource_governor_set_module_quota(
                state, command.module_name, (int)command.amount,
                (int)command.amount2, (int)command.amount3);
        case RESOURCE_GOVERNOR_COMMAND_CONSUME:
            if (!named || command.priority != 0 ||
                command.amount2 != 0 || command.amount3 != 0 ||
                command.kind >= RESOURCE_GOVERNOR_KIND_COUNT) {
                return -1;
            }
            return resource_governor_consume(
                state, command.module_name,
                (ResourceGovernorKind)command.kind, command.amount);
        case RESOURCE_GOVERNOR_COMMAND_CHARGE_BYTES:
            if (named || command.kind != 0 ||
                command.priority != 0 || command.amount2 != 0 ||
                command.amount3 != 0) {
                return -1;
            }
            return resource_governor_charge_bytes(state,
                                                  command.amount);
        case RESOURCE_GOVERNOR_COMMAND_RELEASE_BYTES:
            if (named || command.kind != 0 ||
                command.priority != 0 || command.amount2 != 0 ||
                command.amount3 != 0) {
                return -1;
            }
            return resource_governor_release_bytes(state,
                                                   command.amount);
        case RESOURCE_GOVERNOR_COMMAND_RESET_CYCLE:
            if (named || command.kind != 0 ||
                command.priority != 0 || command.amount != 0 ||
                command.amount2 != 0 || command.amount3 != 0) {
                return -1;
            }
            resource_governor_run(state);
            return 0;
        case RESOURCE_GOVERNOR_COMMAND_ADMIT:
            if (named || command.kind != 0 || command.amount != 0 ||
                command.amount2 != 0 || command.amount3 != 0 ||
                command.priority >
                    RESOURCE_GOVERNOR_PRIORITY_CRITICAL) {
                return -1;
            }
            return resource_governor_admit(
                state, (ResourceGovernorPriority)command.priority);
        default:
            return -1;
    }
}

ResourceGovernorState* resource_governor_module_state(void) {
    return &governor_state;
}

Module* resource_governor_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "resource_governor", &governor_state,
                      resource_governor_init, resource_governor_run,
                      resource_governor_cleanup);
    }
    return &m;
}
