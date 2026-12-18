#include "morals.h"
#include <math.h>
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
    /* No fabricated drift: the compass does not improve itself by
     * ticking. It changes only through recorded experience, which
     * no periodic callback synthesizes. */
    (void)st;
}

void morals_cleanup(void* st) {
    (void)st;
}

int morals_add_rule(MoralsState* m, const char* rule, float strength) {
    if (!m || !rule || m->rule_count >= MAX_MORAL_RULES) return -1;
    size_t rlen = strnlen(rule, MAX_RULE_LEN - 1);
    memcpy(m->rules[m->rule_count].rule, rule, rlen);
    m->rules[m->rule_count].rule[rlen] = '\0';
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

/* Text field contract for binary payloads: NUL-terminated within
 * the field, zero-padded past the NUL; nonempty unless allowed. */
static int morals_text_field(const char* field, size_t size,
                         int allow_empty) {
    const char* nul = memchr(field, '\0', size);
    if (!nul || (nul == field && !allow_empty)) return 0;
    for (const char* p = nul + 1; p < field + size; p++) {
        if (*p != '\0') return 0;
    }
    return 1;
}

int morals_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(MoralRuleMsg)) {
        return -1;
    }
    MoralRuleMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!morals_text_field(payload.rule, sizeof(payload.rule), 0) ||
        !isfinite(payload.strength) || payload.strength < 0.0f ||
        payload.strength > 1.0f) {
        return -1;
    }
    return morals_add_rule(&state, payload.rule, payload.strength);
}
