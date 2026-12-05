#include "morals.h"
#include <string.h>
#include <time.h>

static MoralsState state = {0};

void morals_init(void* st) {
    MoralsState* m = (MoralsState*)st;
    memset(m, 0, sizeof(MoralsState));
    m->moral_compass = 0.5f;
    m->last_dilemma = time(NULL);
}

void morals_run(void* st) {
    MoralsState* m = (MoralsState*)st;
    if (m->rule_count > 0 && m->moral_compass < 1.0f) {
        m->moral_compass += 0.01f;
        if (m->moral_compass > 1.0f) m->moral_compass = 1.0f;
    }
}

void morals_cleanup(void* st) {
    (void)st;
}

int morals_add_rule(MoralsState* m, const char* rule, float strength) {
    if (!m || !rule || m->rule_count >= MAX_MORAL_RULES) return -1;
    strncpy(m->rules[m->rule_count].rule, rule, MAX_RULE_LEN - 1);
    m->rules[m->rule_count].rule[MAX_RULE_LEN - 1] = '\0';
    m->rules[m->rule_count].strength = strength;
    m->rules[m->rule_count].established = time(NULL);
    m->rules[m->rule_count].times_applied = 0;
    m->rule_count++;
    return 0;
}

int morals_evaluate(MoralsState* m, const char* action) {
    if (!m || !action) return 0;
    for (int i = 0; i < m->rule_count; i++) {
        if (strstr(m->rules[i].rule, action)) {
            m->rules[i].times_applied++;
            return m->rules[i].strength > 0.5f ? 1 : -1;
        }
    }
    return 0;
}

float morals_get_compass(MoralsState* m) {
    return m ? m->moral_compass : 0.0f;
}

MoralsState* morals_module_state(void) {
    return &state;
}

Module* morals_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "morals", &state, morals_init, morals_run, morals_cleanup);
    }
    return &m;
}
