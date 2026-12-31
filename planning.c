#include "planning.h"
#include "protocols.h"  /* ProtoReplyMsg correlated replies */
#include "semantic_web.h"
#include "memory_safety.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <limits.h>
#include <stdint.h>

static planning_state state;

/* Monotonic per-offer identity. Tokens are never reused within a process
 * run. 0 is reserved for no offer and marks an exhausted counter; after
 * ULLONG_MAX we stop issuing rather than wrap and recycle old tokens. */
static unsigned long long next_offer_token = 1;

void planning_init(void) {
    memset(&state, 0, sizeof(state));
}

planning_state* planning_get(void) {
    return &state;
}

int planning_create(const char* target_word) {
    if (!target_word || !target_word[0] ||
        strlen(target_word) >= sizeof(state.plans[0].target_word) ||
        state.plan_count < 0 || state.plan_count >= MAX_PLANS) return -1;
    int idx = state.plan_count;

    safe_strcpy(state.plans[idx].target_word, target_word, sizeof(state.plans[idx].target_word));
    state.plans[idx].step_count = 0;
    state.plans[idx].current_step = 0;
    state.plans[idx].step_offered = 0;
    state.plans[idx].offer_token = 0;
    state.plans[idx].active = 1;
    state.plans[idx].priority = 0.5f;
    state.plans[idx].status = PLAN_ACTIVE;

    int node = semantic_web_find(target_word);
    if (node < 0) {
        safe_snprintf(state.plans[idx].steps[state.plans[idx].step_count++],
                      sizeof(state.plans[idx].steps[0]),
                      "Ask what %s means.", target_word);
    } else {
        const web_node* wn = semantic_web_node(node);
        if (!wn) return -1;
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
    if (!output || output_size <= 0) return -1;
    output[0] = '\0';

    for (int p = 0; p < state.plan_count; p++) {
        learning_plan* plan = &state.plans[p];
        if (!plan->active || plan->status != PLAN_ACTIVE) continue;
        if (plan->current_step < 0 || plan->current_step >= plan->step_count)
            continue;

        const char* step = plan->steps[plan->current_step];
        if (strlen(step) >= (size_t)output_size) return -1;
        safe_strcpy(output, step, (size_t)output_size);
        /* Never recycle a token: after the final representable token,
         * future offers fail closed instead of making ancient outcomes
         * valid again. */
        if (next_offer_token == 0) return -1;
        plan->step_offered = 1;
        /* A fresh token per offer supersedes any earlier offer. */
        plan->offer_token = next_offer_token;
        if (next_offer_token == ULLONG_MAX) next_offer_token = 0;
        else next_offer_token++;
        /* Merely presenting a proposal never advances execution state. */
        return p;
    }

    return -1;
}

unsigned long long planning_offer_token(int plan_idx) {
    if (plan_idx < 0 || plan_idx >= state.plan_count) return 0;
    learning_plan* plan = &state.plans[plan_idx];
    if (!plan->active || plan->status != PLAN_ACTIVE || !plan->step_offered)
        return 0;
    return plan->offer_token;
}

int planning_mark_step_result(int plan_idx, unsigned long long offer_token, bool succeeded) {
    if (plan_idx < 0 || plan_idx >= state.plan_count) return -1;
    learning_plan* plan = &state.plans[plan_idx];
    /* Every rejection path returns before any mutation: a stale,
     * duplicate, wrong-plan, wrong-step, or post-cancel outcome leaves
     * step, status, counters, and the outstanding offer untouched. */
    if (!plan->active || plan->status != PLAN_ACTIVE || !plan->step_offered ||
        offer_token == 0 || offer_token != plan->offer_token ||
        plan->current_step < 0 || plan->current_step >= plan->step_count)
        return -1;
    /* Consume the offer exactly once: the token is void after this
     * report, so the same outcome can never be applied twice. */
    plan->step_offered = 0;
    plan->offer_token = 0;
    if (!succeeded) {
        plan->active = 0;
        plan->status = PLAN_FAILED;
        return 0;
    }
    plan->current_step++;
    if (plan->current_step == plan->step_count) {
        plan->active = 0;
        plan->status = PLAN_COMPLETED;
        state.plans_completed++;
    }
    return 0;
}

int planning_cancel(int plan_idx) {
    if (plan_idx < 0 || plan_idx >= state.plan_count) return -1;
    learning_plan* plan = &state.plans[plan_idx];
    if (!plan->active || plan->status != PLAN_ACTIVE) return -1;
    plan->step_offered = 0;
    plan->offer_token = 0;
    plan->active = 0;
    plan->status = PLAN_CANCELLED;
    return 0;
}

unsigned long long planning_next_offer_token(void) {
    return next_offer_token;
}

int planning_restore_next_offer_token(unsigned long long next_token) {
    /* Restore may advance a fresh process to a persisted high-water mark,
     * but it must never rewind or revive an exhausted counter. */
    if (next_token == 0 || next_offer_token == 0 ||
        next_token < next_offer_token) return -1;
    for (int p = 0; p < state.plan_count; p++) {
        if (state.plans[p].step_offered &&
            state.plans[p].offer_token >= next_token)
            return -1;
    }
    next_offer_token = next_token;
    return 0;
}

void planning_tick(void) {
    for (int p = 0; p < state.plan_count; p++) {
        if (!state.plans[p].active) continue;
        int idx = semantic_web_find(state.plans[p].target_word);
        if (idx >= 0) {
            const web_node* wn = semantic_web_node(idx);
            if (wn) {
                state.plans[p].priority = fminf(1.0f, 0.3f + wn->familiarity);
                /* Knowledge familiarity is a priority hint, not proof of goal completion. */
            }
        }
    }
}

int planning_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_REQUEST || msg->is_remote ||
        msg->size != sizeof(PlanningCmdMsg)) return -1;
    PlanningCmdMsg p; memcpy(&p, msg->data, sizeof(p));
    if (p.magic != PLANNING_CMD_MAGIC) return -1;
    int result = -1; int64_t value_i = 0; const char* text = NULL;
    char out[128] = {0};
    switch ((PlanningCmdOp)p.op) {
        case PLANNING_CMD_CREATE:
            if (memchr(p.target_word,0,sizeof p.target_word) && p.target_word[0]) {
                int idx = planning_create(p.target_word);
                result = idx >= 0 ? 0 : -1; value_i = idx >= 0 ? idx : 0;
                text = result == 0 ? p.target_word : NULL;
            }
            break;
        case PLANNING_CMD_NEXT: {
            int idx = planning_next_action(out, sizeof(out));
            result = idx >= 0 ? 0 : -1; value_i = idx >= 0 ? idx : 0;
            text = result == 0 ? out : NULL;
            break;
        }
        case PLANNING_CMD_RESULT:
            if (p.succeeded == 0 || p.succeeded == 1)
                result = planning_mark_step_result(p.plan_idx, p.offer_token, p.succeeded != 0);
            value_i = p.plan_idx;
            break;
        case PLANNING_CMD_CANCEL:
            result = planning_cancel(p.plan_idx); value_i = p.plan_idx;
            break;
        default: break;
    }
    proto_reply_module("planning", msg, p.op, result, value_i, 0, text);
    return result;
}
