#include "mutations.h"
#include "memory_safety.h"

#include <math.h>
#include <string.h>

static MutationsState state = {0};

static int mutations_field(const char* field, size_t size,
                           int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int mutations_risk_valid(float risk) {
    return risk == -1.0f ||
           (isfinite(risk) && risk >= 0.0f && risk <= 1.0f);
}

static int mutations_text(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    return i > 0 && i < size;
}

static int mutations_descriptor_valid(const MutationDescriptor* d) {
    return d &&
           mutations_text(d->target, sizeof(d->target)) &&
           mutations_text(d->operation, sizeof(d->operation)) &&
           mutations_text(d->rationale, sizeof(d->rationale)) &&
           mutations_risk_valid(d->risk) &&
           (d->approved == 0 || d->approved == 1);
}

static int mutations_state_valid(const MutationsState* ms) {
    if (!ms || ms->mutation_count < 0 ||
        ms->mutation_count > MUTATIONS_MAX ||
        ms->next_id <= 0) {
        return 0;
    }
    int approved = 0;
    for (int i = 0; i < ms->mutation_count; i++) {
        if (ms->entries[i].id <= 0 ||
            !mutations_descriptor_valid(&ms->entries[i])) {
            return 0;
        }
        if (ms->entries[i].approved) approved++;
        for (int j = 0; j < i; j++) {
            if (ms->entries[j].id == ms->entries[i].id ||
                (strcmp(ms->entries[j].target,
                        ms->entries[i].target) == 0 &&
                 strcmp(ms->entries[j].operation,
                        ms->entries[i].operation) == 0)) {
                return 0;
            }
        }
    }
    return ms->approved_count == approved;
}

void mutations_init(void* state_ptr) {
    MutationsState* ms = (MutationsState*)state_ptr;
    if (!ms) return;
    memset(ms, 0, sizeof(*ms));
    ms->next_id = 1;
}

void mutations_run(void* state_ptr) {
    /* approved_count is maintained by every mutator;
     * ticking recounts nothing and drifts nothing. */
    (void)state_ptr;
}

void mutations_cleanup(void* state_ptr) {
    mutations_init(state_ptr);
}

int mutations_add(MutationsState* ms,
                  const MutationDescriptor* descriptor) {
    if (!mutations_state_valid(ms) ||
        !mutations_descriptor_valid(descriptor) ||
        ms->mutation_count >= MUTATIONS_MAX) {
        return -1;
    }
    MutationDescriptor copy = *descriptor;
    if (copy.id <= 0) copy.id = ms->next_id;
    for (int i = 0; i < ms->mutation_count; i++) {
        if (ms->entries[i].id == copy.id ||
            (strcmp(ms->entries[i].target, copy.target) == 0 &&
             strcmp(ms->entries[i].operation,
                    copy.operation) == 0)) {
            return -1;
        }
    }
    ms->entries[ms->mutation_count] = copy;
    /* Normalize any caller padding past the terminators. */
    memset(ms->entries[ms->mutation_count].target +
               strlen(copy.target) + 1, 0,
           sizeof(copy.target) - strlen(copy.target) - 1);
    memset(ms->entries[ms->mutation_count].operation +
               strlen(copy.operation) + 1, 0,
           sizeof(copy.operation) - strlen(copy.operation) - 1);
    memset(ms->entries[ms->mutation_count].rationale +
               strlen(copy.rationale) + 1, 0,
           sizeof(copy.rationale) - strlen(copy.rationale) - 1);
    if (copy.approved) ms->approved_count++;
    if (copy.id >= ms->next_id) ms->next_id = copy.id + 1;
    return ms->mutation_count++;
}

int mutations_set_approved(MutationsState* ms, int id, int approved) {
    if (!mutations_state_valid(ms) || id <= 0 ||
        (approved != 0 && approved != 1)) {
        return -1;
    }
    for (int i = 0; i < ms->mutation_count; i++) {
        if (ms->entries[i].id == id) {
            if (ms->entries[i].approved != approved) {
                ms->entries[i].approved = approved;
                ms->approved_count += approved ? 1 : -1;
            }
            return 0;
        }
    }
    return -1;
}

int mutations_count(MutationsState* ms) {
    return ms ? ms->mutation_count : 0;
}

int mutations_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(MutationsReportMsg)) {
        return -1;
    }
    MutationsReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    int totals_only = payload.target[0] == '\0';
    if (!mutations_field(payload.target, sizeof(payload.target), 1) ||
        !mutations_field(payload.operation,
                        sizeof(payload.operation), totals_only) ||
        !mutations_field(payload.rationale,
                        sizeof(payload.rationale), totals_only) ||
        !mutations_risk_valid(payload.risk) ||
        !mutations_state_valid(&state)) {
        return -1;
    }
    if (totals_only) {
        if (payload.operation[0] != '\0' ||
            payload.rationale[0] != '\0' ||
            payload.id != 0 || payload.risk != -1.0f ||
            payload.approved != 0 ||
            payload.approved_count != state.approved_count ||
            payload.next_id != state.next_id) {
            return -1;
        }
        return 0;
    }
    if (payload.id <= 0 || payload.approved != 0 ||
        payload.approved_count != state.approved_count ||
        payload.next_id <= payload.id ||
        payload.next_id < state.next_id ||
        state.mutation_count >= MUTATIONS_MAX) {
        return -1;
    }
    for (int i = 0; i < state.mutation_count; i++) {
        if (state.entries[i].id == payload.id ||
            (strcmp(state.entries[i].target, payload.target) == 0 &&
             strcmp(state.entries[i].operation,
                    payload.operation) == 0)) {
            return -1;
        }
    }
    MutationDescriptor* entry =
        &state.entries[state.mutation_count];
    memset(entry, 0, sizeof(*entry));
    entry->id = payload.id;
    safe_strcpy(entry->target, payload.target, sizeof(entry->target));
    safe_strcpy(entry->operation, payload.operation, sizeof(entry->operation));
    safe_strcpy(entry->rationale, payload.rationale, sizeof(entry->rationale));
    entry->risk = payload.risk;
    entry->approved = 0;
    state.mutation_count++;
    state.next_id = payload.next_id;
    return 0;
}

MutationsState* mutations_module_state(void) {
    return &state;
}

Module* mutations_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "mutations", &state,
                      mutations_init, mutations_run,
                      mutations_cleanup);
    }
    return &m;
}
