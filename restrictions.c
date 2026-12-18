#include "restrictions.h"
#include <math.h>
#include <string.h>
#include <time.h>

void restrictions_init(void* state) {
    RestrictionsState* rs = (RestrictionsState*)state;
    rs->policy_count = 0;
    rs->global_enforcement = 1.0f;
    rs->last_review = time(NULL);
}

void restrictions_run(void* state) {
    /* No fabricated drift: penalties do not decay on a timer;
     * they change only through recorded evaluation or review. */
    (void)state;
}

void restrictions_cleanup(void* state) {
    (void)state;
}

int restrictions_add(RestrictionsState* rs, const char* policy, int category, float threshold) {
    if (!rs || !policy || rs->policy_count >= MAX_POLICIES) return -1;
    int i = rs->policy_count;
    size_t plen = strnlen(policy, POLICY_STR_MAX - 1);
    memcpy(rs->policies[i].policy, policy, plen);
    rs->policies[i].policy[plen] = '\0';
    rs->policies[i].category = category;
    rs->policies[i].threshold = threshold;
    if (rs->policies[i].threshold < 0.0f) rs->policies[i].threshold = 0.0f;
    if (rs->policies[i].threshold > 1.0f) rs->policies[i].threshold = 1.0f;
    rs->policies[i].violation_count = 0;
    rs->policies[i].current_penalty = 0.0f;
    rs->policy_count++;
    return i;
}

float restrictions_evaluate(RestrictionsState* rs, const char* action) {
    if (!rs || !action || rs->policy_count == 0) return 0.0f;
    float total_penalty = 0.0f;
    for (int i = 0; i < rs->policy_count; i++) {
        if (strstr(action, rs->policies[i].policy) != NULL) {
            rs->policies[i].violation_count++;
            float severity = rs->policies[i].threshold * rs->global_enforcement;
            rs->policies[i].current_penalty += severity;
            if (rs->policies[i].current_penalty > 1.0f)
                rs->policies[i].current_penalty = 1.0f;
            total_penalty += severity;
        }
    }
    if (total_penalty > 1.0f) total_penalty = 1.0f;
    return total_penalty;
}

int restrictions_review_all(RestrictionsState* rs) {
    if (!rs) return 0;
    int flagged = 0;
    for (int i = 0; i < rs->policy_count; i++) {
        if (rs->policies[i].violation_count > 0) {
            flagged++;
            rs->policies[i].current_penalty *= 0.95f;
        }
    }
    rs->last_review = time(NULL);
    return flagged;
}

void restrictions_clear(RestrictionsState* rs) {
    if (!rs) return;
    for (int i = 0; i < rs->policy_count; i++) {
        rs->policies[i].violation_count = 0;
        rs->policies[i].current_penalty = 0.0f;
    }
    rs->policy_count = 0;
    rs->last_review = time(NULL);
}

static RestrictionsState state = {0};

RestrictionsState* restrictions_module_state(void) {
    return &state;
}

Module* restrictions_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "restrictions", &state, restrictions_init, restrictions_run, restrictions_cleanup);
    }
    return &m;
}

/* Text field contract for binary payloads: NUL-terminated within
 * the field, zero-padded past the NUL; nonempty unless allowed. */
static int restrictions_text_field(const char* field, size_t size,
                         int allow_empty) {
    const char* nul = memchr(field, '\0', size);
    if (!nul || (nul == field && !allow_empty)) return 0;
    for (const char* p = nul + 1; p < field + size; p++) {
        if (*p != '\0') return 0;
    }
    return 1;
}

int restrictions_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(RestrictionPolicyMsg)) {
        return -1;
    }
    RestrictionPolicyMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!restrictions_text_field(payload.policy,
                                 sizeof(payload.policy), 0) ||
        !isfinite(payload.threshold) || payload.threshold < 0.0f ||
        payload.threshold > 1.0f) {
        return -1;
    }
    return restrictions_add(&state, payload.policy, payload.category,
                            payload.threshold) >= 0 ? 0 : -1;
}
