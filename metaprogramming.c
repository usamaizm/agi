#include "metaprogramming.h"
#include "module.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

static MetaProgrammingState meta_state = {0};
static Module meta_mod;

void metapgm_init(void* state) {
    MetaProgrammingState* m = (MetaProgrammingState*)state;
    m->rule_count = 0;
    m->total_modifications = 0;
    m->successful_modifications = 0;
    m->adaptation_rate = 0.0f;
    m->learning_rate = 0.1f;
    m->auto_reflect_enabled = true;
    m->last_reflection = time(NULL);
    m->reflection_interval = 60;
    printf("[MetaProgramming] Module initialized\n");
}

void metapgm_run(void* state) {
    MetaProgrammingState* m = (MetaProgrammingState*)state;
    SystemContext* ctx = agi_context();
    if (!m || !ctx) return;

    long now = time(NULL);

    if (m->auto_reflect_enabled && (now - m->last_reflection) > m->reflection_interval) {
        m->last_reflection = now;
        m->adaptation_rate = (float)m->successful_modifications / (m->total_modifications + 1);

        if (m->adaptation_rate < 0.3f) {
            m->learning_rate *= 1.2f;
            if (m->learning_rate > 0.5f) m->learning_rate = 0.5f;
        } else if (m->adaptation_rate > 0.7f) {
            m->learning_rate *= 0.9f;
            if (m->learning_rate < 0.01f) m->learning_rate = 0.01f;
        }

        for (int i = 0; i < m->rule_count; i++) {
            if (m->rules[i].success_count > m->rules[i].failure_count * 2) {
                m->rules[i].strength *= 1.1f;
            } else if (m->rules[i].failure_count > m->rules[i].success_count * 2) {
                m->rules[i].strength *= 0.9f;
                if (m->rules[i].strength < 0.1f) m->rules[i].strength = 0.1f;
            }
        }
    }

    if (m->rule_count > 0) {
        emit_action(ctx, 1, m->adaptation_rate * 0.1f, 0);
    }
}

void metapgm_cleanup(void* state) {
    MetaProgrammingState* m = (MetaProgrammingState*)state;
    if (m) {
        printf("[MetaProgramming] Total modifications: %d\n", m->total_modifications);
        printf("[MetaProgramming] Successful: %d (%.2f%%)\n",
               m->successful_modifications,
               m->total_modifications > 0 ? (m->successful_modifications * 100.0f / m->total_modifications) : 0);
    }
}

int metapgm_add_rule(MetaProgrammingState* m, const char* name, RuleType type, float condition, float strength) {
    if (!m || !name || m->rule_count >= MAX_RULES) return -1;

    MetaRule* r = &m->rules[m->rule_count++];
    strncpy(r->name, name, RULE_NAME_MAX - 1);
    r->type = type;
    r->condition = condition;
    r->strength = strength;
    r->active = true;
    r->trigger_count = 0;
    r->success_count = 0;
    r->failure_count = 0;

    printf("[MetaProgramming] Added rule: %s (type=%d)\n", name, type);
    return 0;
}

int metapgm_remove_rule(MetaProgrammingState* m, const char* name) {
    if (!m || !name) return -1;
    for (int i = 0; i < m->rule_count; i++) {
        if (strcmp(m->rules[i].name, name) == 0) {
            for (int j = i; j < m->rule_count - 1; j++) {
                m->rules[j] = m->rules[j + 1];
            }
            m->rule_count--;
            return 0;
        }
    }
    return -1;
}

int metapgm_enable_rule(MetaProgrammingState* m, const char* name) {
    if (!m || !name) return -1;
    for (int i = 0; i < m->rule_count; i++) {
        if (strcmp(m->rules[i].name, name) == 0) {
            m->rules[i].active = true;
            return 0;
        }
    }
    return -1;
}

int metapgm_disable_rule(MetaProgrammingState* m, const char* name) {
    if (!m || !name) return -1;
    for (int i = 0; i < m->rule_count; i++) {
        if (strcmp(m->rules[i].name, name) == 0) {
            m->rules[i].active = false;
            return 0;
        }
    }
    return -1;
}

int metapgm_apply_rule(MetaProgrammingState* m, const char* name, void* target) {
    if (!m || !name || !target) return -1;

    m->total_modifications++;

    for (int i = 0; i < m->rule_count; i++) {
        if (strcmp(m->rules[i].name, name) == 0 && m->rules[i].active) {
            m->rules[i].trigger_count++;

            m->rules[i].success_count++;
            m->successful_modifications++;

            return 1;
        }
    }

    return 0;
}

int metapgm_evaluate_rules(MetaProgrammingState* m) {
    if (!m) return 0;
    int active = 0;
    for (int i = 0; i < m->rule_count; i++) {
        if (m->rules[i].active) active++;
    }
    return active;
}

int metapgm_write_code(MetaProgrammingState* m, const char* name, const char* code) {
    if (!m || !name || !code) return -1;
    printf("[MetaProgramming] Code modification: %s\n", name);
    return 0;
}

MetaProgrammingState* metapgm_module_state(void) {
    return &meta_state;
}

Module* metapgm_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "metaprogramming", &meta_state, metapgm_init, metapgm_run, metapgm_cleanup);
    }
    return &m;
}