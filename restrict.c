#include "restrict.h"
#include <string.h>
#include <time.h>

void restrict_init(void* state) {
    RestrictState* rs = (RestrictState*)state;
    rs->active_restrictions = 0;
    rs->enforcement_level = 1.0f;
    rs->last_enforced = time(NULL);
}

void restrict_run(void* state) {
    RestrictState* rs = (RestrictState*)state;
    if (rs->active_restrictions == 0) return;
    rs->last_enforced = time(NULL);
}

void restrict_cleanup(void* state) {
    (void)state;
}

int restrict_add(RestrictState* rs, const char* rule, float severity) {
    if (!rs || !rule || rs->active_restrictions >= MAX_RESTRICTIONS) return -1;
    if (severity < 0.0f) severity = 0.0f;
    if (severity > 1.0f) severity = 1.0f;
    int i = rs->active_restrictions;
    strncpy(rs->restrictions[i].rule, rule, RULE_MAX - 1);
    rs->restrictions[i].rule[RULE_MAX - 1] = '\0';
    rs->restrictions[i].severity = severity;
    rs->active_restrictions++;
    return i;
}

int restrict_check(RestrictState* rs, const char* action, float* severity_out) {
    if (!rs || !action) return 0;
    if (severity_out) *severity_out = 0.0f;
    for (int i = 0; i < rs->active_restrictions; i++) {
        if (strstr(action, rs->restrictions[i].rule) != NULL) {
            if (severity_out)
                *severity_out = rs->restrictions[i].severity * rs->enforcement_level;
            return 1;
        }
    }
    return 0;
}

int restrict_remove(RestrictState* rs, int index) {
    if (!rs || index < 0 || index >= rs->active_restrictions) return -1;
    for (int i = index; i < rs->active_restrictions - 1; i++) {
        rs->restrictions[i] = rs->restrictions[i + 1];
    }
    rs->active_restrictions--;
    return 0;
}

int restrict_get_count(const RestrictState* rs) {
    return rs ? rs->active_restrictions : 0;
}

void restrict_set_enforcement(RestrictState* rs, float level) {
    if (!rs) return;
    if (level < 0.0f) level = 0.0f;
    if (level > 1.0f) level = 1.0f;
    rs->enforcement_level = level;
}

static RestrictState state = {0};

RestrictState* restrict_module_state(void) {
    return &state;
}

Module* restrict_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "restrict", &state, restrict_init, restrict_run, restrict_cleanup);
    }
    return &m;
}
