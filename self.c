#include "self.h"
#include <string.h>
#include <time.h>

static SelfState state = {0};

void self_init(void* st) {
    SelfState* s = (SelfState*)st;
    memset(s, 0, sizeof(SelfState));
    s->self_esteem = 0.5f;
    s->identity_coherence = 0.7f;
    s->last_reflection = time(NULL);
}

void self_run(void* st) {
    SelfState* s = (SelfState*)st;
    int consistent = 0;
    for (int i = 0; i < s->belief_count && i < 3; i++) {
        if (s->beliefs[i].confidence > 0.6f) consistent++;
    }
    s->identity_coherence = s->belief_count > 0 ? (float)consistent / (s->belief_count > 3 ? 3 : s->belief_count) : 0.7f;
}

void self_cleanup(void* st) {
    (void)st;
}

int self_add_belief(SelfState* s, const char* belief, float confidence) {
    if (!s || !belief || s->belief_count >= MAX_SELF_BELIEFS) return -1;
    for (int i = 0; i < s->belief_count; i++) {
        if (strcmp(s->beliefs[i].belief, belief) == 0) {
            s->beliefs[i].confidence = (s->beliefs[i].confidence + confidence) * 0.5f;
            s->beliefs[i].times_reinforced++;
            return i;
        }
    }
    strncpy(s->beliefs[s->belief_count].belief, belief, MAX_SELF_BELIEF_LEN - 1);
    s->beliefs[s->belief_count].belief[MAX_SELF_BELIEF_LEN - 1] = '\0';
    s->beliefs[s->belief_count].confidence = confidence;
    s->beliefs[s->belief_count].formed = time(NULL);
    s->beliefs[s->belief_count].times_reinforced = 1;
    s->belief_count++;
    return s->belief_count - 1;
}

int self_add_narrative(SelfState* s, const char* narrative, float impact) {
    if (!s || !narrative || s->narrative_count >= MAX_SELF_NARRATIVE) return -1;
    strncpy(s->narratives[s->narrative_count].narrative, narrative, MAX_NARRATIVE_LEN - 1);
    s->narratives[s->narrative_count].narrative[MAX_NARRATIVE_LEN - 1] = '\0';
    s->narratives[s->narrative_count].timestamp = time(NULL);
    s->narratives[s->narrative_count].impact = impact;
    s->narrative_count++;
    s->self_esteem += impact * 0.1f;
    if (s->self_esteem > 1.0f) s->self_esteem = 1.0f;
    if (s->self_esteem < 0.0f) s->self_esteem = 0.0f;
    return 0;
}

void self_set_name(SelfState* s, const char* name) {
    if (!s || !name) return;
    strncpy(s->self_name, name, 31);
    s->self_name[31] = '\0';
}

const char* self_get_name(SelfState* s) {
    return s ? s->self_name : NULL;
}

float self_get_coherence(SelfState* s) {
    return s ? s->identity_coherence : 0.0f;
}

SelfState* self_module_state(void) {
    return &state;
}

Module* self_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "self", &state, self_init, self_run, self_cleanup);
    }
    return &m;
}
