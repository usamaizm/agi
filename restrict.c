#include "restrict.h"
#include "memory_safety.h"

#include <math.h>
#include <string.h>

static RestrictState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int restrict_field(const char* field, size_t size,
                          int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int restrict_level_valid(float level) {
    return isfinite(level) && level >= 0.0f && level <= 1.0f;
}

static int restrict_count_valid(const RestrictState* rs) {
    return rs->active_restrictions >= 0 &&
           rs->active_restrictions <= MAX_RESTRICTIONS;
}

static int restrict_find(const RestrictState* rs, const char* rule) {
    for (int i = 0; i < rs->active_restrictions; i++) {
        if (strcmp(rs->restrictions[i].rule, rule) == 0) return i;
    }
    return -1;
}

void restrict_init(void* state_) {
    RestrictState* rs = (RestrictState*)state_;
    if (rs) memset(rs, 0, sizeof(*rs));
}

void restrict_run(void* state_) {
    /* Ticking enforces nothing and stamps no enforcement
     * time. */
    (void)state_;
}

void restrict_cleanup(void* state_) {
    restrict_init(state_);
}

int restrict_add(RestrictState* rs, const char* rule, float severity) {
    if (!rs || !rule || rule[0] == '\0' ||
        strlen(rule) >= RULE_MAX || !restrict_count_valid(rs) ||
        rs->active_restrictions >= MAX_RESTRICTIONS ||
        !restrict_level_valid(severity) ||
        restrict_find(rs, rule) >= 0) {
        return -1;
    }
    int i = rs->active_restrictions;
    memset(&rs->restrictions[i], 0, sizeof(rs->restrictions[i]));
    safe_strcpy(rs->restrictions[i].rule, rule,
                sizeof(rs->restrictions[i].rule));
    rs->restrictions[i].severity = severity;
    rs->active_restrictions++;
    return i;
}

int restrict_check(RestrictState* rs, const char* action,
                   float* severity_out) {
    if (!rs || !action || action[0] == '\0' ||
        !restrict_count_valid(rs) ||
        !restrict_level_valid(rs->enforcement_level)) {
        return -1;
    }
    if (severity_out) *severity_out = 0.0f;
    for (int i = 0; i < rs->active_restrictions; i++) {
        if (strstr(action, rs->restrictions[i].rule) != NULL) {
            if (severity_out) {
                *severity_out = rs->restrictions[i].severity *
                                rs->enforcement_level;
            }
            return 1;
        }
    }
    return 0;
}

int restrict_remove(RestrictState* rs, int index) {
    if (!rs || !restrict_count_valid(rs) ||
        index < 0 || index >= rs->active_restrictions) {
        return -1;
    }
    for (int i = index; i < rs->active_restrictions - 1; i++) {
        rs->restrictions[i] = rs->restrictions[i + 1];
    }
    rs->active_restrictions--;
    memset(&rs->restrictions[rs->active_restrictions], 0,
           sizeof(RestrictionEntry));
    return 0;
}

int restrict_get_count(const RestrictState* rs) {
    return rs ? rs->active_restrictions : -1;
}

void restrict_set_enforcement(RestrictState* rs, float level) {
    if (!rs || !restrict_level_valid(level)) return;
    rs->enforcement_level = level;
}

int restrict_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(RestrictReportMsg)) {
        return -1;
    }
    RestrictReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!restrict_field(payload.rule, sizeof(payload.rule), 1) ||
        !restrict_level_valid(payload.severity) ||
        !restrict_level_valid(payload.enforcement_level) ||
        payload.last_enforced < 0 ||
        !restrict_count_valid(&state)) {
        return -1;
    }
    if (payload.rule[0] != '\0' &&
        (state.active_restrictions >= MAX_RESTRICTIONS ||
         restrict_find(&state, payload.rule) >= 0)) {
        return -1;
    }
    if (payload.rule[0] == '\0' && payload.severity != 0.0f) {
        return -1;
    }
    if (payload.rule[0] != '\0') {
        int i = state.active_restrictions;
        memset(&state.restrictions[i], 0,
               sizeof(state.restrictions[i]));
        memcpy(state.restrictions[i].rule, payload.rule,
               sizeof(state.restrictions[i].rule));
        state.restrictions[i].severity = payload.severity;
        state.active_restrictions++;
    }
    state.enforcement_level = payload.enforcement_level;
    state.last_enforced = (time_t)payload.last_enforced;
    return 0;
}

RestrictState* restrict_module_state(void) {
    return &state;
}

Module* restrict_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "restrict", &state, restrict_init,
                      restrict_run, restrict_cleanup);
    }
    return &m;
}
