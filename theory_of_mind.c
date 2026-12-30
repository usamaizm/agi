#include "theory_of_mind.h"
#include "memory_safety.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static ToMState tom_state = {0};

static int tom_unit_or_unreported(float value) {
    return value == -1.0f ||
           (isfinite(value) && value >= 0.0f && value <= 1.0f);
}

static int tom_field(const char* field, size_t size, int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int tom_counts_valid(const ToMState* ts) {
    if (ts->agent_count < 0 || ts->agent_count > TOM_MAX_AGENTS) {
        return 0;
    }
    for (int i = 0; i < ts->agent_count; i++) {
        if (ts->agents[i].belief_count < 0 ||
            ts->agents[i].belief_count > TOM_MAX_BELIEFS ||
            ts->agents[i].goal_count < 0 ||
            ts->agents[i].goal_count > TOM_MAX_GOALS) {
            return 0;
        }
    }
    return 1;
}

void theory_of_mind_init(void* state) {
    ToMState* ts = (ToMState*)state;
    if (!ts) return;
    memset(ts, 0, sizeof(ToMState));
    /* The self agent is declared; rapport and social
     * awareness are unreported, not invented. */
    safe_strcpy(ts->name, "self", sizeof(ts->name));
    ts->self_index = 0;
    ts->social_awareness = -1.0f;
    safe_strcpy(ts->agents[0].name, "self", sizeof(ts->agents[0].name));
    ts->agents[0].about_agent_index = -1;
    ts->agents[0].rapport = -1.0f;
    ts->agent_count = 1;
}

void theory_of_mind_run(void* state) {
    (void)state;
}

void theory_of_mind_cleanup(void* state) {
    theory_of_mind_init(state);
}

int tom_register_agent(ToMState* ts, const char* name) {
    if (!ts || !name || name[0] == '\0' ||
        strlen(name) >= sizeof(ts->agents[0].name) ||
        !tom_counts_valid(ts)) {
        return -1;
    }
    for (int i = 0; i < ts->agent_count; i++) {
        if (strcmp(ts->agents[i].name, name) == 0) return i;
    }
    if (ts->agent_count >= TOM_MAX_AGENTS) return -1;
    ToMAgent* a = &ts->agents[ts->agent_count];
    memset(a, 0, sizeof(*a));
    safe_strcpy(a->name, name, sizeof(a->name));
    a->about_agent_index = -1;
    a->rapport = -1.0f;
    a->last_seen = time(NULL);
    ts->agent_count++;
    return ts->agent_count - 1;
}

int tom_add_belief(ToMState* ts, int agent_idx, const char* proposition, ToMBeliefValue value, float confidence) {
    if (!ts || !proposition || proposition[0] == '\0' ||
        strlen(proposition) >= TOM_BELIEF_TEXT_MAX ||
        agent_idx < 0 || agent_idx >= ts->agent_count ||
        value < TOM_BELIEF_FALSE || value > TOM_BELIEF_UNKNOWN ||
        !isfinite(confidence) || confidence < 0.0f ||
        confidence > 1.0f || !tom_counts_valid(ts)) {
        return -1;
    }
    ToMAgent* a = &ts->agents[agent_idx];

    for (int i = 0; i < a->belief_count; i++) {
        if (strcmp(a->beliefs[i].proposition, proposition) == 0) {
            a->beliefs[i].value = value;
            a->beliefs[i].confidence = confidence;
            a->beliefs[i].acquired = time(NULL);
            return i;
        }
    }

    if (a->belief_count >= TOM_MAX_BELIEFS) return -1;
    ToMBelief* b = &a->beliefs[a->belief_count];
    memset(b, 0, sizeof(*b));
    safe_strcpy(b->proposition, proposition, sizeof(b->proposition));
    b->value = value;
    b->confidence = confidence;
    b->acquired = time(NULL);
    a->belief_count++;
    return a->belief_count - 1;
}

int tom_add_goal(ToMState* ts, int agent_idx, const char* goal) {
    if (!ts || !goal || goal[0] == '\0' ||
        strlen(goal) >= TOM_BELIEF_TEXT_MAX ||
        agent_idx < 0 || agent_idx >= ts->agent_count ||
        !tom_counts_valid(ts)) {
        return -1;
    }
    ToMAgent* a = &ts->agents[agent_idx];
    for (int i = 0; i < a->goal_count; i++) {
        if (strcmp(a->goals[i], goal) == 0) return -1;
    }
    if (a->goal_count >= TOM_MAX_GOALS) return -1;
    memset(a->goals[a->goal_count], 0, TOM_BELIEF_TEXT_MAX);
    safe_strcpy(a->goals[a->goal_count], goal, sizeof(a->goals[a->goal_count]));
    a->goal_count++;
    return a->goal_count - 1;
}

const char* tom_get_belief_about(ToMState* ts, int agent_idx, const char* proposition) {
    if (!ts || !proposition || agent_idx < 0 ||
        agent_idx >= ts->agent_count || !tom_counts_valid(ts)) {
        return NULL;
    }
    ToMAgent* a = &ts->agents[agent_idx];

    for (int i = 0; i < a->belief_count; i++) {
        if (strcmp(a->beliefs[i].proposition, proposition) == 0) {
            static char result[128];
            snprintf(result, sizeof(result), "%s believes '%s' (confidence: %.0f%%)",
                     a->name, a->beliefs[i].proposition,
                     a->beliefs[i].confidence * 100);
            return result;
        }
    }
    return NULL;
}

int tom_infer_second_order(ToMState* ts, int agent_a, int agent_b, const char* proposition) {
    (void)ts;
    (void)agent_a;
    (void)agent_b;
    (void)proposition;
    return -1;
}

int tom_count_beliefs(ToMState* ts) {
    if (!ts || !tom_counts_valid(ts)) return -1;
    int total = 0;
    for (int i = 0; i < ts->agent_count; i++) {
        total += ts->agents[i].belief_count;
    }
    return total;
}

int tom_count_agents(ToMState* ts) {
    return ts && tom_counts_valid(ts) ? ts->agent_count : -1;
}

float tom_get_awareness(ToMState* ts) {
    return ts ? ts->social_awareness : -1.0f;
}


static int theory_of_mind_handle_command(const Message* msg) {
    if (!msg || msg->is_remote || msg->size != sizeof(TheoryOfMindCmdMsg)) return -1;
    TheoryOfMindCmdMsg p; memcpy(&p, msg->data, sizeof(p));
    if (p.magic != THEORY_OF_MIND_CMD_MAGIC || !tom_field(p.agent_name, sizeof(p.agent_name), 0) ||
        !tom_counts_valid(&tom_state)) return -1;
    if (p.op == THEORY_OF_MIND_CMD_REGISTER_AGENT) {
        for (int i=0;i<tom_state.agent_count;i++) if (!strcmp(tom_state.agents[i].name,p.agent_name)) return -1;
        return tom_register_agent(&tom_state, p.agent_name) >= 0 ? 0 : -1;
    }
    int idx=-1; for (int i=0;i<tom_state.agent_count;i++) if (!strcmp(tom_state.agents[i].name,p.agent_name)) idx=i;
    if (idx < 0 || !tom_field(p.text, sizeof(p.text), 0)) return -1;
    if (p.op == THEORY_OF_MIND_CMD_ADD_BELIEF) {
        if (p.value < TOM_BELIEF_FALSE || p.value > TOM_BELIEF_UNKNOWN) return -1;
        return tom_add_belief(&tom_state, idx, p.text, (ToMBeliefValue)p.value, p.confidence) >= 0 ? 0 : -1;
    }
    if (p.op == THEORY_OF_MIND_CMD_ADD_GOAL) return tom_add_goal(&tom_state, idx, p.text) >= 0 ? 0 : -1;
    if (p.op == THEORY_OF_MIND_CMD_QUERY_BELIEF)
        return tom_get_belief_about(&tom_state, idx, p.text) ? 0 : -1;
    return -1;
}

int theory_of_mind_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return theory_of_mind_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(TheoryOfMindReportMsg)) {
        return -1;
    }
    TheoryOfMindReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    ToMState* ts = &tom_state;
    if (!tom_field(payload.agent_name, sizeof(payload.agent_name), 1) ||
        !tom_field(payload.proposition, sizeof(payload.proposition), 1) ||
        !tom_unit_or_unreported(payload.rapport) ||
        !tom_unit_or_unreported(payload.social_awareness) ||
        payload.interactions < 0 || payload.last_seen < 0 ||
        payload.total_inferences < 0 || payload.cycles < 0 ||
        !tom_counts_valid(ts)) {
        return -1;
    }
    int has_agent = payload.agent_name[0] != '\0';
    int has_belief = payload.proposition[0] != '\0';
    if (!has_agent) {
        if (has_belief || payload.value != 0 ||
            payload.confidence != 0.0f || payload.acquired != 0 ||
            payload.rapport != -1.0f || payload.interactions != 0 ||
            payload.last_seen != 0) {
            return -1;
        }
    } else if (has_belief) {
        if (payload.value < TOM_BELIEF_FALSE ||
            payload.value > TOM_BELIEF_UNKNOWN ||
            !isfinite(payload.confidence) ||
            payload.confidence < 0.0f || payload.confidence > 1.0f ||
            payload.acquired < 0) {
            return -1;
        }
    } else if (payload.value != 0 || payload.confidence != 0.0f ||
               payload.acquired != 0) {
        return -1;
    }

    ToMAgent* agent = NULL;
    if (has_agent) {
        for (int i = 0; i < ts->agent_count; i++) {
            if (strcmp(ts->agents[i].name, payload.agent_name) == 0) {
                agent = &ts->agents[i];
                break;
            }
        }
        if (!agent && ts->agent_count >= TOM_MAX_AGENTS) return -1;
        if (agent && has_belief) {
            if (agent->belief_count >= TOM_MAX_BELIEFS) return -1;
            for (int i = 0; i < agent->belief_count; i++) {
                if (strcmp(agent->beliefs[i].proposition,
                           payload.proposition) == 0) {
                    return -1;
                }
            }
        }
        if (!agent) {
            agent = &ts->agents[ts->agent_count];
            memset(agent, 0, sizeof(*agent));
            memcpy(agent->name, payload.agent_name,
                   sizeof(agent->name));
            agent->about_agent_index = -1;
            ts->agent_count++;
        }
        agent->rapport = payload.rapport;
        agent->interactions = payload.interactions;
        agent->last_seen = (time_t)payload.last_seen;
        if (has_belief) {
            ToMBelief* b = &agent->beliefs[agent->belief_count];
            memset(b, 0, sizeof(*b));
            memcpy(b->proposition, payload.proposition,
                   sizeof(b->proposition));
            b->value = (ToMBeliefValue)payload.value;
            b->confidence = payload.confidence;
            b->acquired = (time_t)payload.acquired;
            agent->belief_count++;
        }
    }
    ts->social_awareness = payload.social_awareness;
    ts->total_inferences = payload.total_inferences;
    ts->cycles = payload.cycles;
    return 0;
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
