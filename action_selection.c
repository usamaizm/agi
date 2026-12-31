/*
 * action_selection.c — bounded, gated action selection.
 * Best score wins only through both safety and ethics gates;
 * every other outcome is a counted abstention. Executes nothing.
 */
#include "action_selection.h"

#include <math.h>
#include <string.h>

static ActionSelectionState state;

void action_selection_init(void* st) {
    ActionSelectionState* s = (ActionSelectionState*)st;
    if (!s) return;
    memset(s, 0, sizeof(*s));
    s->risk_penalty = 1.0f;
    s->cost_penalty = 0.1f;
    s->abstain_floor = 0.0f;
}

void action_selection_run(void* st) { (void)st; }
void action_selection_cleanup(void* st) { (void)st; }

int action_selection_configure(ActionSelectionState* s, float risk_penalty,
                               float cost_penalty, float abstain_floor) {
    if (!s || !isfinite(risk_penalty) || risk_penalty < 0.0f ||
        !isfinite(cost_penalty) || cost_penalty < 0.0f ||
        !isfinite(abstain_floor)) {
        return -1;
    }
    s->risk_penalty = risk_penalty;
    s->cost_penalty = cost_penalty;
    s->abstain_floor = abstain_floor;
    return 0;
}

int action_selection_set_gates(ActionSelectionState* s,
                               ActionSelectionGate safety_gate, void* safety_ctx,
                               ActionSelectionGate ethics_gate, void* ethics_ctx) {
    if (!s) return -1;
    s->safety_gate = safety_gate;
    s->safety_ctx = safety_ctx;
    s->ethics_gate = ethics_gate;
    s->ethics_ctx = ethics_ctx;
    return 0;
}

static int candidate_valid(const ActionSelectionCandidate* c) {
    if (!c->name[0]) return 0;
    if (!memchr(c->name, '\0', sizeof(c->name))) return 0;
    return isfinite(c->expected_value) && isfinite(c->risk) &&
           c->risk >= 0.0f && c->risk <= 1.0f && isfinite(c->cost) &&
           c->cost >= 0.0f;
}

int action_selection_select(ActionSelectionState* s,
                            const ActionSelectionCandidate* candidates,
                            int candidate_count,
                            ActionSelectionDecision* out) {
    if (!s || !out || candidate_count < 0 ||
        candidate_count > ACTION_SELECTION_MAX_CANDIDATES ||
        (candidate_count > 0 && !candidates)) {
        return -1;
    }
    if (candidate_count == 0) {
        s->abstained_no_candidate++;
        return 1;
    }
    int best = -1;
    float best_score = 0.0f;
    for (int i = 0; i < candidate_count; i++) {
        if (!candidate_valid(&candidates[i])) {
            s->rejected_candidate++;
            continue;
        }
        float score = candidates[i].expected_value -
                      s->risk_penalty * candidates[i].risk -
                      s->cost_penalty * candidates[i].cost;
        if (!isfinite(score)) {
            s->rejected_candidate++;
            continue;
        }
        if (best < 0 || score > best_score) {
            best = i;
            best_score = score;
        }
    }
    if (best < 0) {
        s->abstained_no_candidate++;
        return 1;
    }
    if (best_score <= s->abstain_floor) {
        s->abstained_below_floor++;
        return 1;
    }
    if (!s->safety_gate || !s->ethics_gate) {
        s->abstained_no_gate++;
        return 1;
    }
    const ActionSelectionCandidate* c = &candidates[best];
    if (s->safety_gate(s->safety_ctx, c->name, c->risk) != 0) {
        s->abstained_safety++;
        return 1;
    }
    if (s->ethics_gate(s->ethics_ctx, c->name, c->risk) != 0) {
        s->abstained_ethics++;
        return 1;
    }
    memset(out, 0, sizeof(*out));
    memcpy(out->name, c->name, strlen(c->name) + 1);
    out->score = best_score;
    out->risk = c->risk;
    out->candidate_index = best;
    memcpy(s->last_selected, c->name, strlen(c->name) + 1);
    s->selected++;
    return 0;
}

int action_selection_handle_message(const Message* msg) {
    if (!msg || msg->is_remote || msg->type != MSG_REQUEST ||
        msg->size != sizeof(ActionSelectionCandidateMsg)) {
        return -1;
    }
    ActionSelectionCandidateMsg m;
    memcpy(&m, msg->data, sizeof(m));
    if (m.magic != ACTION_SELECTION_CANDIDATE_MAGIC) return -1;
    const char* nul = memchr(m.name, '\0', sizeof(m.name));
    if (!nul || nul == m.name) return -1;
    for (const char* p = nul + 1; p < m.name + sizeof(m.name); p++) {
        if (*p != '\0') return -1;
    }
    ActionSelectionCandidate c;
    memset(&c, 0, sizeof(c));
    memcpy(c.name, m.name, sizeof(c.name));
    c.expected_value = m.expected_value;
    c.risk = m.risk;
    c.cost = m.cost;
    ActionSelectionDecision d;
    return action_selection_select(&state, &c, 1, &d) == 0 ? 0 : -1;
}

ActionSelectionState* action_selection_module_state(void) { return &state; }

Module* action_selection_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "action_selection", &state, action_selection_init,
                      action_selection_run, action_selection_cleanup);
    }
    return &m;
}
