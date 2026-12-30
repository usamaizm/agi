#include "metaprogramming.h"
#include "memory_safety.h"

#include <float.h>
#include <limits.h>
#include <math.h>
#include <string.h>

static MetaProgrammingState meta_state = {0};

/* Text NUL-terminated within the field and zero-padded past
 * the NUL; empty is allowed only when allow_empty. */
static int metapgm_field(const char* field, size_t size,
                         int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int metapgm_rate(float value, float max) {
    return value == -1.0f ||
           (isfinite(value) && value >= 0.0f && value <= max);
}

static int metapgm_counts_valid(const MetaProgrammingState* m) {
    return m->rule_count >= 0 && m->rule_count <= MAX_RULES &&
           m->total_modifications >= 0 &&
           m->successful_modifications >= 0 &&
           m->successful_modifications <= m->total_modifications;
}

static int metapgm_rule_valid(int32_t type, float condition,
                              float strength, int32_t active,
                              int32_t trigger, int32_t success,
                              int32_t failure) {
    return type >= RULE_TYPE_MODIFY_WEIGHT &&
           type <= RULE_TYPE_REWRITE && isfinite(condition) &&
           isfinite(strength) && strength >= 0.0f &&
           (active == 0 || active == 1) && trigger >= 0 &&
           success >= 0 && failure >= 0 &&
           success <= trigger - failure;
}

void metapgm_init(void* state_) {
    MetaProgrammingState* m = (MetaProgrammingState*)state_;
    if (!m) return;
    memset(m, 0, sizeof(*m));
    m->adaptation_rate = -1.0f; /* unreported */
    m->learning_rate = -1.0f;   /* unreported */
}

void metapgm_run(void* state_) {
    /* Ticking reflects on nothing and drifts no rate or
     * rule strength. */
    (void)state_;
}

void metapgm_cleanup(void* state_) {
    metapgm_init(state_);
}

int metapgm_add_rule(MetaProgrammingState* m, const char* name,
                     RuleType type, float condition, float strength) {
    if (!m || !name || name[0] == '\0' ||
        strlen(name) >= RULE_NAME_MAX ||
        !metapgm_counts_valid(m) || m->rule_count >= MAX_RULES ||
        !metapgm_rule_valid((int32_t)type, condition, strength,
                            1, 0, 0, 0)) {
        return -1;
    }
    for (int i = 0; i < m->rule_count; i++) {
        if (strcmp(m->rules[i].name, name) == 0) return -1;
    }
    MetaRule* r = &m->rules[m->rule_count];
    memset(r, 0, sizeof(*r));
    safe_strcpy(r->name, name, sizeof(r->name));
    r->type = type;
    r->condition = condition;
    r->strength = strength;
    r->active = true;
    m->rule_count++;
    return 0;
}

static MetaRule* metapgm_find(MetaProgrammingState* m,
                              const char* name) {
    if (!m || !name || !metapgm_counts_valid(m)) return NULL;
    for (int i = 0; i < m->rule_count; i++) {
        if (strcmp(m->rules[i].name, name) == 0) {
            return &m->rules[i];
        }
    }
    return NULL;
}

int metapgm_remove_rule(MetaProgrammingState* m, const char* name) {
    MetaRule* r = metapgm_find(m, name);
    if (!r) return -1;
    int index = (int)(r - m->rules);
    for (int j = index; j < m->rule_count - 1; j++) {
        m->rules[j] = m->rules[j + 1];
    }
    m->rule_count--;
    memset(&m->rules[m->rule_count], 0, sizeof(MetaRule));
    return 0;
}

int metapgm_enable_rule(MetaProgrammingState* m, const char* name) {
    MetaRule* r = metapgm_find(m, name);
    if (!r) return -1;
    r->active = true;
    return 0;
}

int metapgm_disable_rule(MetaProgrammingState* m, const char* name) {
    MetaRule* r = metapgm_find(m, name);
    if (!r) return -1;
    r->active = false;
    return 0;
}

int metapgm_apply_rule(MetaProgrammingState* m, const char* name,
                       void* target) {
    /* No modification adapter exists; refuse instead of
     * counting a success nothing performed. */
    (void)m;
    (void)name;
    (void)target;
    return -1;
}

int metapgm_evaluate_rules(MetaProgrammingState* m) {
    if (!m || !metapgm_counts_valid(m)) return -1;
    int active = 0;
    for (int i = 0; i < m->rule_count; i++) {
        if (m->rules[i].active) active++;
    }
    return active;
}

int metapgm_write_code(MetaProgrammingState* m, const char* name,
                       const char* code) {
    /* No code-writing adapter exists; refuse instead of
     * claiming a modification nothing wrote. */
    (void)m;
    (void)name;
    (void)code;
    return -1;
}

int metaprogramming_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(MetaprogrammingReportMsg)) {
        return -1;
    }
    MetaprogrammingReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!metapgm_field(payload.name, sizeof(payload.name), 1) ||
        payload.total_modifications < 0 ||
        payload.successful_modifications < 0 ||
        payload.successful_modifications >
            payload.total_modifications ||
        !metapgm_rate(payload.adaptation_rate, 1.0f) ||
        !metapgm_rate(payload.learning_rate, FLT_MAX) ||
        (payload.auto_reflect_enabled != 0 &&
         payload.auto_reflect_enabled != 1) ||
        payload.reflection_interval < 0 ||
        !metapgm_counts_valid(&meta_state)) {
        return -1;
    }
    int append = payload.name[0] != '\0';
    if (append) {
        if (!metapgm_rule_valid(payload.type, payload.condition,
                                payload.strength, payload.active,
                                payload.trigger_count,
                                payload.success_count,
                                payload.failure_count) ||
            meta_state.rule_count >= MAX_RULES) {
            return -1;
        }
        for (int i = 0; i < meta_state.rule_count; i++) {
            if (strcmp(meta_state.rules[i].name, payload.name) == 0) {
                return -1;
            }
        }
    } else if (payload.type != 0 || payload.condition != 0.0f ||
               payload.strength != 0.0f || payload.active != 0 ||
               payload.trigger_count != 0 ||
               payload.success_count != 0 ||
               payload.failure_count != 0) {
        /* A totals-only report carries no rule fields. */
        return -1;
    }
    if (append) {
        MetaRule* r = &meta_state.rules[meta_state.rule_count];
        memset(r, 0, sizeof(*r));
        memcpy(r->name, payload.name, sizeof(r->name));
        r->type = (RuleType)payload.type;
        r->condition = payload.condition;
        r->strength = payload.strength;
        r->active = payload.active == 1;
        r->trigger_count = payload.trigger_count;
        r->success_count = payload.success_count;
        r->failure_count = payload.failure_count;
        meta_state.rule_count++;
    }
    meta_state.total_modifications = payload.total_modifications;
    meta_state.successful_modifications =
        payload.successful_modifications;
    meta_state.adaptation_rate = payload.adaptation_rate;
    meta_state.learning_rate = payload.learning_rate;
    meta_state.auto_reflect_enabled =
        payload.auto_reflect_enabled == 1;
    meta_state.reflection_interval = payload.reflection_interval;
    return 0;
}

MetaProgrammingState* metapgm_module_state(void) {
    return &meta_state;
}

Module* metapgm_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "metaprogramming", &meta_state,
                      metapgm_init, metapgm_run, metapgm_cleanup);
    }
    return &m;
}
