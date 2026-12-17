#include "theory_of_mind.h"
#include "memory_safety.h"
#include "context.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

static ToMState tom_state = {0};

void theory_of_mind_init(void* state) {
    ToMState* ts = (ToMState*)state;
    if (!ts) return;
    memset(ts, 0, sizeof(ToMState));
    safe_strcpy(ts->name, "self", sizeof(ts->name));
    ts->self_index = 0;
    ts->social_awareness = 0.3f;

    safe_strcpy(ts->agents[0].name, "self", sizeof(ts->agents[0].name));
    ts->agents[0].rapport = 1.0f;
    ts->agent_count = 1;
}

void theory_of_mind_run(void* state) {
    ToMState* ts = (ToMState*)state;
    if (!ts) return;
    ts->cycles++;

    for (int i = 0; i < ts->agent_count; i++) {
        for (int j = 0; j < ts->agents[i].belief_count; j++) {
            if (ts->agents[i].beliefs[j].confidence > 0.0f) {
                ts->agents[i].beliefs[j].confidence = fmaxf(0.0f, ts->agents[i].beliefs[j].confidence - 0.001f);
            }
        }
    }

    if (ts->agent_count > 1) {
        ts->social_awareness = fminf(1.0f, ts->social_awareness + 0.001f);
    }

    SystemContext* ctx = agi_context();
    if (ctx && ts->agent_count > 1) {
        emit_action(ctx, ACTION_REWARD, ts->social_awareness * 0.05f, 0);
    }
}

void theory_of_mind_cleanup(void* state) {
    ToMState* ts = (ToMState*)state;
    if (ts) {
        printf("[ToM] Tracked %d agents, %d total beliefs, %d inferences\n",
               ts->agent_count, tom_count_beliefs(ts), ts->total_inferences);
    }
}

int tom_register_agent(ToMState* ts, const char* name) {
    if (!ts || !name || ts->agent_count >= TOM_MAX_AGENTS) return -1;
    for (int i = 0; i < ts->agent_count; i++) {
        if (strcmp(ts->agents[i].name, name) == 0) return i;
    }
    ToMAgent* a = &ts->agents[ts->agent_count];
    safe_strcpy(a->name, name, sizeof(a->name));
    a->belief_count = 0;
    a->goal_count = 0;
    a->about_agent_index = -1;
    a->rapport = 0.5f;
    a->interactions = 0;
    a->last_seen = time(NULL);
    ts->agent_count++;
    return ts->agent_count - 1;
}

int tom_add_belief(ToMState* ts, int agent_idx, const char* proposition, ToMBeliefValue value, float confidence) {
    if (!ts || !proposition || agent_idx < 0 || agent_idx >= ts->agent_count) return -1;
    ToMAgent* a = &ts->agents[agent_idx];

    for (int i = 0; i < a->belief_count; i++) {
        if (strcmp(a->beliefs[i].proposition, proposition) == 0) {
            a->beliefs[i].value = value;
            a->beliefs[i].confidence = fminf(1.0f, a->beliefs[i].confidence + confidence * 0.5f);
            a->beliefs[i].acquired = time(NULL);
            return i;
        }
    }

    if (a->belief_count >= TOM_MAX_BELIEFS) return -1;
    ToMBelief* b = &a->beliefs[a->belief_count++];
    safe_strcpy(b->proposition, proposition, sizeof(b->proposition));
    b->value = value;
    b->confidence = confidence;
    b->acquired = time(NULL);

    if (agent_idx != ts->self_index) {
        ts->agents[ts->self_index].interactions++;
    }
    return a->belief_count - 1;
}

int tom_add_goal(ToMState* ts, int agent_idx, const char* goal) {
    if (!ts || !goal || agent_idx < 0 || agent_idx >= ts->agent_count) return -1;
    ToMAgent* a = &ts->agents[agent_idx];
    if (a->goal_count >= TOM_MAX_GOALS) return -1;
    safe_strcpy(a->goals[a->goal_count], goal, TOM_BELIEF_TEXT_MAX);
    a->goal_count++;
    return a->goal_count - 1;
}

const char* tom_get_belief_about(ToMState* ts, int agent_idx, const char* proposition) {
    if (!ts || !proposition || agent_idx < 0 || agent_idx >= ts->agent_count) return NULL;
    ToMAgent* a = &ts->agents[agent_idx];

    for (int i = 0; i < a->belief_count; i++) {
        if (strcmp(a->beliefs[i].proposition, proposition) == 0) {
            static char result[128];
            safe_snprintf(result, sizeof(result), "%s believes '%s' (confidence: %.0f%%)",
                          a->name, a->beliefs[i].proposition, a->beliefs[i].confidence * 100);
            return result;
        }
    }
    return NULL;
}

int tom_infer_second_order(ToMState* ts, int agent_a, int agent_b, const char* proposition) {
    if (!ts || !proposition || agent_a < 0 || agent_a >= ts->agent_count ||
        agent_b < 0 || agent_b >= ts->agent_count) return -1;

    char buf[TOM_BELIEF_TEXT_MAX];
    safe_snprintf(buf, sizeof(buf), "%s believes %s", ts->agents[agent_b].name, proposition);

    int idx = tom_add_belief(ts, agent_a, buf, TOM_BELIEF_TRUE, 0.5f);
    if (idx >= 0) {
        ts->total_inferences++;
    }
    return idx;
}

int tom_count_beliefs(ToMState* ts) {
    if (!ts) return 0;
    int total = 0;
    for (int i = 0; i < ts->agent_count; i++) {
        total += ts->agents[i].belief_count;
    }
    return total;
}

int tom_count_agents(ToMState* ts) {
    return ts ? ts->agent_count : 0;
}

float tom_get_awareness(ToMState* ts) {
    return ts ? ts->social_awareness : 0.0f;
}

ToMState* theory_of_mind_module_state(void) {
    return &tom_state;
}

Module* theory_of_mind_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "theory_of_mind", &tom_state, theory_of_mind_init, theory_of_mind_run, theory_of_mind_cleanup);
    }
    return &m;
}
