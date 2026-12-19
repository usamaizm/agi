#include "restriction.h"
#include <limits.h>
#include <math.h>
#include <string.h>

static RestrictionState state = {0};

void restriction_init(void* state_) {
    RestrictionState* rs = (RestrictionState*)state_;
    /* No policy, inactive, unreported threshold/penalty stay 0. */
    if (rs) memset(rs, 0, sizeof(*rs));
}

void restriction_run(void* state_) {
    /* No tick-compounding penalty: penalty is producer-reported. */
    (void)state_;
}

void restriction_cleanup(void* state_) {
    RestrictionState* rs = (RestrictionState*)state_;
    if (rs) memset(rs, 0, sizeof(*rs));
}

static int valid_policy_text(const char* text, size_t cap) {
    size_t len = 0;
    while (len < cap && text[len]) {
        unsigned char c = (unsigned char)text[len];
        if (c < ' ' || c == 0x7f) return 0;
        len++;
    }
    if (len == 0 || len == cap) return 0;
    for (size_t i = len + 1; i < cap; i++)
        if (text[i]) return 0;
    return 1;
}

static int valid_policy_cstr(const char* text) {
    if (!text || !text[0] || strlen(text) >= POLICY_TEXT_MAX) return 0;
    for (const char* p = text; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c < ' ' || c == 0x7f) return 0;
    }
    return 1;
}

static int valid_unit(float v) {
    return isfinite(v) && v >= 0.0f && v <= 1.0f;
}

void restriction_define(RestrictionState* rs, const char* policy,
                        int category, float threshold) {
    if (!rs || !valid_policy_cstr(policy) || category < 0 ||
        !valid_unit(threshold) || rs->policy_text[0]) {
        return;
    }
    memset(rs->policy_text, 0, sizeof(rs->policy_text));
    memcpy(rs->policy_text, policy, strlen(policy) + 1);
    rs->category = category;
    rs->threshold = threshold;
    rs->is_active = 1;
    /* violation_count and penalty are history; they stand. */
}

int restriction_violate(RestrictionState* rs) {
    if (!rs || !rs->is_active || !rs->policy_text[0] ||
        rs->violation_count < 0 || rs->violation_count == INT_MAX) {
        return -1;
    }
    rs->violation_count++;
    return rs->violation_count;
}

float restriction_get_penalty(RestrictionState* rs) {
    return rs ? rs->penalty : 0.0f;
}

int restriction_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(RestrictionReportMsg)) {
        return -1;
    }
    RestrictionReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!valid_policy_text(payload.policy_text,
                           sizeof(payload.policy_text)) ||
        payload.category < 0 ||
        (payload.is_active != 0 && payload.is_active != 1) ||
        !valid_unit(payload.threshold) || !valid_unit(payload.penalty) ||
        state.policy_text[0]) {
        return -1;
    }
    memset(state.policy_text, 0, sizeof(state.policy_text));
    memcpy(state.policy_text, payload.policy_text,
           sizeof(payload.policy_text));
    state.category = (int)payload.category;
    state.is_active = (int)payload.is_active;
    state.threshold = payload.threshold;
    state.penalty = payload.penalty;
    return 0;
}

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
