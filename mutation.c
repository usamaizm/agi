#include "mutation.h"
#include "memory_safety.h"

#include <math.h>
#include <string.h>

static MutationState state = {0};

static int mutation_field(const char* field, size_t size,
                          int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int mutation_risk_valid(float risk) {
    return risk == -1.0f ||
           (isfinite(risk) && risk >= 0.0f && risk <= 1.0f);
}

static int mutation_state_valid(const MutationState* ms) {
    if (!ms || (ms->initialized != 0 && ms->initialized != 1)) {
        return 0;
    }
    if (!ms->initialized) return 1;
    return ms->current.id > 0 &&
           mutation_field(ms->current.target,
                          sizeof(ms->current.target), 0) &&
           mutation_field(ms->current.operation,
                          sizeof(ms->current.operation), 0) &&
           mutation_field(ms->current.rationale,
                          sizeof(ms->current.rationale), 0) &&
           mutation_risk_valid(ms->current.risk) &&
           (ms->current.approved == 0 ||
            ms->current.approved == 1);
}

void mutation_init(void* state_ptr) {
    MutationState* ms = (MutationState*)state_ptr;
    if (!ms) return;
    memset(ms, 0, sizeof(*ms));
    ms->current.risk = -1.0f;
}

void mutation_run(void* state_ptr) {
    (void)state_ptr;
}

void mutation_cleanup(void* state_ptr) {
    mutation_init(state_ptr);
}

void mutation_define(MutationState* ms, int id, const char* target,
                     const char* operation, const char* rationale) {
    if (!mutation_state_valid(ms) || id <= 0 ||
        !target || target[0] == '\0' ||
        strlen(target) >= sizeof(ms->current.target) ||
        !operation || operation[0] == '\0' ||
        strlen(operation) >= sizeof(ms->current.operation) ||
        !rationale || rationale[0] == '\0' ||
        strlen(rationale) >= sizeof(ms->current.rationale)) {
        return;
    }
    memset(&ms->current, 0, sizeof(ms->current));
    ms->current.id = id;
    safe_strcpy(ms->current.target, target, sizeof(ms->current.target));
    safe_strcpy(ms->current.operation, operation, sizeof(ms->current.operation));
    safe_strcpy(ms->current.rationale, rationale, sizeof(ms->current.rationale));
    ms->current.risk = -1.0f;
    ms->current.approved = 0;
    ms->initialized = 1;
}

void mutation_set_risk(MutationState* ms, float risk) {
    if (!mutation_state_valid(ms) || !ms->initialized ||
        !mutation_risk_valid(risk)) {
        return;
    }
    ms->current.risk = risk;
}

void mutation_set_approved(MutationState* ms, int approved) {
    if (!mutation_state_valid(ms) || !ms->initialized ||
        (approved != 0 && approved != 1)) {
        return;
    }
    ms->current.approved = approved;
}

const MutationDescriptor* mutation_descriptor(MutationState* ms) {
    if (!mutation_state_valid(ms) || !ms->initialized) return NULL;
    return &ms->current;
}

int mutation_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(MutationReportMsg)) {
        return -1;
    }
    MutationReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    int totals_only = payload.target[0] == '\0';
    if (!mutation_field(payload.target, sizeof(payload.target), 1) ||
        !mutation_field(payload.operation,
                        sizeof(payload.operation), totals_only) ||
        !mutation_field(payload.rationale,
                        sizeof(payload.rationale), totals_only) ||
        !mutation_risk_valid(payload.risk) ||
        !mutation_state_valid(&state)) {
        return -1;
    }
    if (totals_only) {
        /* Assertion only: must match current exactly. */
        if (payload.operation[0] != '\0' ||
            payload.rationale[0] != '\0' ||
            payload.id != state.current.id ||
            payload.risk != state.current.risk ||
            payload.approved != state.current.approved ||
            (state.initialized == 0 && payload.id != 0)) {
            return -1;
        }
        return 0;
    }
    if (payload.id <= 0 || payload.approved != 0 ||
        (state.initialized && payload.id == state.current.id)) {
        return -1;
    }
    memset(&state.current, 0, sizeof(state.current));
    state.current.id = payload.id;
    safe_strcpy(state.current.target, payload.target, sizeof(state.current.target));
    safe_strcpy(state.current.operation, payload.operation, sizeof(state.current.operation));
    safe_strcpy(state.current.rationale, payload.rationale, sizeof(state.current.rationale));
    state.current.risk = payload.risk;
    state.current.approved = 0;
    state.initialized = 1;
    return 0;
}

MutationState* mutation_module_state(void) {
    return &state;
}

Module* mutation_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "mutation", &state,
                      mutation_init, mutation_run, mutation_cleanup);
    }
    return &m;
}
