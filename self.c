#include "self.h"
#include "memory_safety.h"

#include <math.h>
#include <string.h>
#include <time.h>

static SelfState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int self_field(const char* field, size_t size,
                      int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int self_unit(float value) {
    return isfinite(value) && value >= 0.0f && value <= 1.0f;
}

static int self_score(float value) {
    return value == -1.0f || self_unit(value);
}

static int self_counts_valid(const SelfState* s) {
    return s->belief_count >= 0 &&
           s->belief_count <= MAX_SELF_BELIEFS &&
           s->narrative_count >= 0 &&
           s->narrative_count <= MAX_SELF_NARRATIVE;
}

void self_init(void* state_) {
    SelfState* s = (SelfState*)state_;
    if (!s) return;
    memset(s, 0, sizeof(*s));
    s->self_esteem = -1.0f;        /* unreported */
    s->identity_coherence = -1.0f; /* unreported */
}

void self_run(void* state_) {
    /* Ticking derives no coherence from the first beliefs. */
    (void)state_;
}

void self_cleanup(void* state_) {
    self_init(state_);
}

int self_add_belief(SelfState* s, const char* belief,
                    float confidence) {
    if (!s || !belief || belief[0] == '\0' ||
        strlen(belief) >= sizeof(s->beliefs[0].belief) ||
        !self_unit(confidence) || !self_counts_valid(s) ||
        s->belief_count >= MAX_SELF_BELIEFS) {
        return -1;
    }
    for (int i = 0; i < s->belief_count; i++) {
        if (strcmp(s->beliefs[i].belief, belief) == 0) return -1;
    }
    SelfBelief* entry = &s->beliefs[s->belief_count];
    memset(entry, 0, sizeof(*entry));
    safe_strcpy(entry->belief, belief, sizeof(entry->belief));
    entry->confidence = confidence;
    entry->formed = time(NULL);
    entry->times_reinforced = 1;
    s->belief_count++;
    return s->belief_count - 1;
}

int self_add_narrative(SelfState* s, const char* narrative,
                       float impact) {
    if (!s || !narrative || narrative[0] == '\0' ||
        strlen(narrative) >= sizeof(s->narratives[0].narrative) ||
        !isfinite(impact) || impact < -1.0f || impact > 1.0f ||
        !self_counts_valid(s) ||
        s->narrative_count >= MAX_SELF_NARRATIVE) {
        return -1;
    }
    SelfNarrative* entry = &s->narratives[s->narrative_count];
    memset(entry, 0, sizeof(*entry));
    safe_strcpy(entry->narrative, narrative, sizeof(entry->narrative));
    entry->timestamp = time(NULL);
    entry->impact = impact;
    s->narrative_count++;
    return 0;
}

void self_set_name(SelfState* s, const char* name) {
    if (!s || !name || strlen(name) >= sizeof(s->self_name)) return;
    memset(s->self_name, 0, sizeof(s->self_name));
    safe_strcpy(s->self_name, name, sizeof(s->self_name));
}

const char* self_get_name(SelfState* s) {
    return s ? s->self_name : NULL;
}

float self_get_coherence(SelfState* s) {
    return s ? s->identity_coherence : -1.0f;
}

int self_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(SelfReportMsg)) {
        return -1;
    }
    SelfReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!self_field(payload.belief, sizeof(payload.belief), 1) ||
        !self_unit(payload.confidence) || payload.formed < 0 ||
        payload.times_reinforced < 0 ||
        !self_field(payload.self_name, sizeof(payload.self_name), 1) ||
        !self_score(payload.self_esteem) ||
        !self_score(payload.identity_coherence) ||
        payload.last_reflection < 0 || !self_counts_valid(&state)) {
        return -1;
    }
    if (payload.belief[0] == '\0') {
        if (payload.confidence != 0.0f || payload.formed != 0 ||
            payload.times_reinforced != 0) {
            return -1;
        }
    } else {
        if (payload.times_reinforced < 1) return -1;
        if (state.belief_count >= MAX_SELF_BELIEFS) return -1;
        for (int i = 0; i < state.belief_count; i++) {
            if (strcmp(state.beliefs[i].belief, payload.belief) == 0) {
                return -1;
            }
        }
        SelfBelief* entry = &state.beliefs[state.belief_count];
        memset(entry, 0, sizeof(*entry));
        memcpy(entry->belief, payload.belief, sizeof(entry->belief));
        entry->confidence = payload.confidence;
        entry->formed = (time_t)payload.formed;
        entry->times_reinforced = payload.times_reinforced;
        state.belief_count++;
    }
    memcpy(state.self_name, payload.self_name,
           sizeof(state.self_name));
    state.self_esteem = payload.self_esteem;
    state.identity_coherence = payload.identity_coherence;
    state.last_reflection = (time_t)payload.last_reflection;
    return 0;
}

SelfState* self_module_state(void) {
    return &state;
}

Module* self_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "self", &state, self_init, self_run,
                      self_cleanup);
    }
    return &m;
}
