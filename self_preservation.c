#include "self_preservation.h"
#include "memory_safety.h"

#include <limits.h>
#include <math.h>
#include <string.h>
#include <time.h>

static SelfPreservationState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int self_preservation_field(const char* field, size_t size,
                                   int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int self_preservation_unit(float value) {
    return isfinite(value) && value >= 0.0f && value <= 1.0f;
}

static int self_preservation_counts_valid(
    const SelfPreservationState* s) {
    return s->threat_count >= 0 &&
           s->threat_count <= MAX_THREATS &&
           s->rule_count >= 0 &&
           s->rule_count <= MAX_SAFETY_RULES;
}

void self_preservation_init(void* state_) {
    SelfPreservationState* s = (SelfPreservationState*)state_;
    if (!s) return;
    memset(s, 0, sizeof(*s));
}

void self_preservation_run(void* state_) {
    /* Ticking moves no threat closer or farther and
     * regenerates no integrity. */
    (void)state_;
}

void self_preservation_cleanup(void* state_) {
    self_preservation_init(state_);
}

int self_preservation_add_threat(SelfPreservationState* s,
                                 const char* description,
                                 float severity) {
    if (!s || !description || description[0] == '\0' ||
        strlen(description) >= sizeof(s->threats[0].description) ||
        !self_preservation_unit(severity) ||
        !self_preservation_counts_valid(s) ||
        s->threat_count >= MAX_THREATS) {
        return -1;
    }
    for (int i = 0; i < s->threat_count; i++) {
        if (strcmp(s->threats[i].description, description) == 0) {
            return -1;
        }
    }
    Threat* entry = &s->threats[s->threat_count];
    memset(entry, 0, sizeof(*entry));
    safe_strcpy(entry->description, description, sizeof(entry->description));
    entry->severity = severity;
    entry->proximity = -1.0f; /* unreported */
    entry->detected = time(NULL);
    entry->active = 1;
    s->threat_count++;
    return 0;
}

int self_preservation_add_rule(SelfPreservationState* s,
                               const char* rule, float strength) {
    if (!s || !rule || rule[0] == '\0' ||
        strlen(rule) >= sizeof(s->rules[0].rule) ||
        !self_preservation_unit(strength) ||
        !self_preservation_counts_valid(s) ||
        s->rule_count >= MAX_SAFETY_RULES) {
        return -1;
    }
    for (int i = 0; i < s->rule_count; i++) {
        if (strcmp(s->rules[i].rule, rule) == 0) return -1;
    }
    SafetyRule* entry = &s->rules[s->rule_count];
    memset(entry, 0, sizeof(*entry));
    safe_strcpy(entry->rule, rule, sizeof(entry->rule));
    entry->strength = strength;
    entry->times_fired = 0;
    s->rule_count++;
    return 0;
}

float self_preservation_assess(SelfPreservationState* s) {
    if (!s || !self_preservation_counts_valid(s)) return -1.0f;
    double total = 0.0;
    int assessed = 0;
    for (int i = 0; i < s->threat_count; i++) {
        if (s->threats[i].active &&
            self_preservation_unit(s->threats[i].severity) &&
            self_preservation_unit(s->threats[i].proximity)) {
            total += (double)s->threats[i].severity *
                     (double)s->threats[i].proximity;
            assessed++;
        }
    }
    if (assessed == 0) return -1.0f;
    s->caution_level = (float)(total / assessed);
    s->last_threat_assessment = time(NULL);
    return s->caution_level;
}

int self_preservation_should_avoid(SelfPreservationState* s,
                                   const char* situation) {
    if (!s || !situation || situation[0] == '\0' ||
        !self_preservation_counts_valid(s)) {
        return 0;
    }
    for (int i = 0; i < s->threat_count; i++) {
        if (s->threats[i].active &&
            s->threats[i].description[0] != '\0' &&
            strstr(situation, s->threats[i].description)) {
            return 1;
        }
    }
    for (int i = 0; i < s->rule_count; i++) {
        if (s->rules[i].rule[0] != '\0' &&
            strstr(s->rules[i].rule, situation)) {
            if (s->rules[i].times_fired >= 0 &&
                s->rules[i].times_fired < INT_MAX) {
                s->rules[i].times_fired++;
            }
            return s->rules[i].strength > 0.6f ? 1 : 0;
        }
    }
    return 0;
}

float self_preservation_get_integrity(SelfPreservationState* s) {
    return s ? s->integrity : -1.0f;
}

int self_preservation_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(SelfPreservationReportMsg)) {
        return -1;
    }
    SelfPreservationReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!self_preservation_field(payload.description,
                                 sizeof(payload.description), 1) ||
        !self_preservation_unit(payload.severity) ||
        !(payload.proximity == -1.0f ||
          self_preservation_unit(payload.proximity)) ||
        payload.detected < 0 ||
        (payload.active != 0 && payload.active != 1) ||
        !self_preservation_unit(payload.survival_instinct) ||
        !self_preservation_unit(payload.caution_level) ||
        !self_preservation_unit(payload.integrity) ||
        payload.last_threat_assessment < 0 ||
        !self_preservation_counts_valid(&state)) {
        return -1;
    }
    if (payload.description[0] == '\0') {
        if (payload.severity != 0.0f ||
            payload.proximity != 0.0f ||
            payload.detected != 0 || payload.active != 0) {
            return -1;
        }
    } else {
        if (state.threat_count >= MAX_THREATS) return -1;
        for (int i = 0; i < state.threat_count; i++) {
            if (strcmp(state.threats[i].description,
                       payload.description) == 0) {
                return -1;
            }
        }
        Threat* entry = &state.threats[state.threat_count];
        memset(entry, 0, sizeof(*entry));
        memcpy(entry->description, payload.description,
               sizeof(entry->description));
        entry->severity = payload.severity;
        entry->proximity = payload.proximity;
        entry->detected = (time_t)payload.detected;
        entry->active = payload.active;
        state.threat_count++;
    }
    state.survival_instinct = payload.survival_instinct;
    state.caution_level = payload.caution_level;
    state.integrity = payload.integrity;
    state.last_threat_assessment =
        (time_t)payload.last_threat_assessment;
    return 0;
}

SelfPreservationState* self_preservation_module_state(void) {
    return &state;
}

Module* self_preservation_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "self_preservation", &state,
                      self_preservation_init,
                      self_preservation_run,
                      self_preservation_cleanup);
    }
    return &m;
}
