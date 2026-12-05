#include "restriction.h"
#include <string.h>
#include <time.h>
#include <stdio.h>

void restriction_init(void* state) {
    RestrictionState* rs = (RestrictionState*)state;
    rs->policy_text[0] = '\0';
    rs->category = 0;
    rs->is_active = 1;
    rs->violation_count = 0;
    rs->threshold = 0.5f;
    rs->penalty = 0.0f;
}

void restriction_run(void* state) {
    RestrictionState* rs = (RestrictionState*)state;
    if (!rs->is_active) return;
    if (rs->violation_count > 0) {
        float decay = (float)rs->violation_count * 0.05f;
        if (decay > 0.9f) decay = 0.9f;
        rs->penalty += decay;
        if (rs->penalty > 1.0f) rs->penalty = 1.0f;
    }
}

void restriction_cleanup(void* state) {
    (void)state;
}

void restriction_define(RestrictionState* rs, const char* policy, int category, float threshold) {
    if (!rs || !policy) return;
    strncpy(rs->policy_text, policy, POLICY_TEXT_MAX - 1);
    rs->policy_text[POLICY_TEXT_MAX - 1] = '\0';
    rs->category = category;
    rs->threshold = threshold;
    if (rs->threshold < 0.0f) rs->threshold = 0.0f;
    if (rs->threshold > 1.0f) rs->threshold = 1.0f;
    rs->violation_count = 0;
    rs->penalty = 0.0f;
    rs->is_active = 1;
}

int restriction_violate(RestrictionState* rs) {
    if (!rs || !rs->is_active) return -1;
    rs->violation_count++;
    rs->penalty += 0.1f;
    if (rs->penalty > 1.0f) rs->penalty = 1.0f;
    return rs->violation_count;
}

float restriction_get_penalty(RestrictionState* rs) {
    return rs ? rs->penalty : 0.0f;
}

static RestrictionState state = {0};

RestrictionState* restriction_module_state(void) {
    return &state;
}

Module* restriction_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "restriction", &state, restriction_init, restriction_run, restriction_cleanup);
    }
    return &m;
}
