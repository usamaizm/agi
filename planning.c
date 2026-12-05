#include "planning.h"
#include "semantic_web.h"
#include "memory_safety.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

static planning_state state;

void planning_init(void) {
    memset(&state, 0, sizeof(state));
    srand((unsigned int)time(NULL));
}

planning_state* planning_get(void) {
    return &state;
}

int planning_create(const char* target_word) {
    if (!target_word || state.plan_count >= MAX_PLANS) return -1;
    int idx = state.plan_count;

    safe_strcpy(state.plans[idx].target_word, target_word, sizeof(state.plans[idx].target_word));
    state.plans[idx].step_count = 0;
    state.plans[idx].current_step = 0;
    state.plans[idx].active = 1;
    state.plans[idx].priority = 0.5f;

    int node = semantic_web_find(target_word);
    if (node < 0) {
        safe_snprintf(state.plans[idx].steps[state.plans[idx].step_count++],
                      sizeof(state.plans[idx].steps[0]),
                      "Ask what %s means.", target_word);
    } else {
        const web_node* wn = semantic_web_node(node);
        if (!wn->definition[0]) {
            safe_snprintf(state.plans[idx].steps[state.plans[idx].step_count++],
                          sizeof(state.plans[idx].steps[0]),
                          "Ask for definition of %s.", target_word);
        }
        int has_meaningful = 0;
        for (int e = 0; e < wn->edge_count; e++) {
            if (wn->edges[e].type != link_related) { has_meaningful = 1; break; }
        }
        if (!has_meaningful) {
            safe_snprintf(state.plans[idx].steps[state.plans[idx].step_count++],
                          sizeof(state.plans[idx].steps[0]),
                          "Ask how %s relates to other concepts.", target_word);
        }
        if (wn->familiarity < 0.5f) {
            safe_snprintf(state.plans[idx].steps[state.plans[idx].step_count++],
                          sizeof(state.plans[idx].steps[0]),
                          "Ask for examples of %s.", target_word);
        }
    }

    if (state.plans[idx].step_count == 0) {
        safe_snprintf(state.plans[idx].steps[state.plans[idx].step_count++],
                      sizeof(state.plans[idx].steps[0]),
                      "Ask what %s means.", target_word);
    }

    state.plan_count++;
    return idx;
}

int planning_next_action(char* output, int output_size) {
    if (!output) return -1;

    for (int p = 0; p < state.plan_count; p++) {
        if (!state.plans[p].active) continue;
        if (state.plans[p].current_step >= state.plans[p].step_count) {
            state.plans[p].active = 0;
            state.plans_completed++;
            continue;
        }

        int step = state.plans[p].current_step;
        safe_strcpy(output, state.plans[p].steps[step], (size_t)output_size);
        state.plans[p].current_step++;
        return p;
    }

    return -1;
}

void planning_mark_complete(int plan_idx) {
    if (plan_idx < 0 || plan_idx >= state.plan_count) return;
    state.plans[plan_idx].active = 0;
    state.plans_completed++;
}

void planning_tick(void) {
    for (int p = 0; p < state.plan_count; p++) {
        if (!state.plans[p].active) continue;
        int idx = semantic_web_find(state.plans[p].target_word);
        if (idx >= 0) {
            const web_node* wn = semantic_web_node(idx);
            if (wn) {
                state.plans[p].priority = fminf(1.0f, 0.3f + wn->familiarity);
                if (wn->familiarity > 0.7f && wn->definition[0]) {
                    int has_meaningful = 0;
                    for (int e = 0; e < wn->edge_count; e++) {
                        if (wn->edges[e].type != link_related) { has_meaningful = 1; break; }
                    }
                    if (has_meaningful && wn->edge_count > 2) {
                        state.plans[p].active = 0;
                        state.plans_completed++;
                    }
                }
            }
        }
    }
}
