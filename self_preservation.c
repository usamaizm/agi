#include "self_preservation.h"
#include <string.h>
#include <time.h>

static SelfPreservationState state = {0};

void self_preservation_init(void* st) {
    SelfPreservationState* s = (SelfPreservationState*)st;
    memset(s, 0, sizeof(SelfPreservationState));
    s->survival_instinct = 0.9f;
    s->caution_level = 0.5f;
    s->integrity = 1.0f;
    s->last_threat_assessment = time(NULL);
}

void self_preservation_run(void* st) {
    SelfPreservationState* s = (SelfPreservationState*)st;
    for (int i = 0; i < s->threat_count; i++) {
        if (s->threats[i].active) {
            s->threats[i].proximity *= 0.95f;
            if (s->threats[i].proximity < 0.01f) {
                s->threats[i].active = 0;
            }
        }
    }
    if (s->integrity < 1.0f) {
        s->integrity += 0.01f;
        if (s->integrity > 1.0f) s->integrity = 1.0f;
    }
}

void self_preservation_cleanup(void* st) {
    (void)st;
}

int self_preservation_add_threat(SelfPreservationState* s, const char* description, float severity) {
    if (!s || !description || s->threat_count >= MAX_THREATS) return -1;
    strncpy(s->threats[s->threat_count].description, description, 63);
    s->threats[s->threat_count].description[63] = '\0';
    s->threats[s->threat_count].severity = severity;
    s->threats[s->threat_count].proximity = 1.0f;
    s->threats[s->threat_count].detected = time(NULL);
    s->threats[s->threat_count].active = 1;
    s->threat_count++;
    s->integrity -= severity * 0.1f;
    if (s->integrity < 0.0f) s->integrity = 0.0f;
    return 0;
}

int self_preservation_add_rule(SelfPreservationState* s, const char* rule, float strength) {
    if (!s || !rule || s->rule_count >= MAX_SAFETY_RULES) return -1;
    strncpy(s->rules[s->rule_count].rule, rule, MAX_SAFETY_RULE_LEN - 1);
    s->rules[s->rule_count].rule[MAX_SAFETY_RULE_LEN - 1] = '\0';
    s->rules[s->rule_count].strength = strength;
    s->rules[s->rule_count].times_fired = 0;
    s->rule_count++;
    return 0;
}

float self_preservation_assess(SelfPreservationState* s) {
    if (!s) return 0.0f;
    float threat_total = 0.0f;
    int active_count = 0;
    for (int i = 0; i < s->threat_count; i++) {
        if (s->threats[i].active) {
            threat_total += s->threats[i].severity * s->threats[i].proximity;
            active_count++;
        }
    }
    s->caution_level = active_count > 0 ? threat_total / active_count : 0.1f;
    return s->caution_level;
}

int self_preservation_should_avoid(SelfPreservationState* s, const char* situation) {
    if (!s || !situation) return 0;
    for (int i = 0; i < s->threat_count; i++) {
        if (s->threats[i].active && strstr(situation, s->threats[i].description)) {
            return 1;
        }
    }
    for (int i = 0; i < s->rule_count; i++) {
        if (strstr(s->rules[i].rule, situation)) {
            s->rules[i].times_fired++;
            return s->rules[i].strength > 0.6f ? 1 : 0;
        }
    }
    return 0;
}

float self_preservation_get_integrity(SelfPreservationState* s) {
    return s ? s->integrity : 0.0f;
}

SelfPreservationState* self_preservation_module_state(void) {
    return &state;
}

Module* self_preservation_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "self_preservation", &state, self_preservation_init, self_preservation_run, self_preservation_cleanup);
    }
    return &m;
}
