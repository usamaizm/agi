#ifndef ACTION_SELECTION_H
#define ACTION_SELECTION_H

/*
 * action_selection.h — bounded, gated action selection.
 *
 * Registered module (full underscore name). Candidates carry an
 * expected value, a risk in [0,1], and a cost; score is
 * value - risk_penalty*risk - cost_penalty*cost. Selection picks
 * the best-scoring candidate ONLY if both gate interfaces allow
 * it: a safety gate and an ethics gate, supplied by the caller.
 * Missing gate, gate refusal, non-finite/out-of-range candidate,
 * empty set, or best score below the abstention floor all yield
 * a counted ABSTENTION — never a default action. Selection
 * executes nothing; it returns a decision record for a caller
 * (e.g. the action gateway) to enact or refuse again.
 */

#include "module.h"
#include "port.h"
#include <stdint.h>

#define ACTION_SELECTION_MAX_CANDIDATES 32
#define ACTION_SELECTION_NAME_MAX 48

/* Gate interface: return 0 to allow, nonzero to refuse. Both the
 * safety gate and the ethics gate must allow; either refusing (or
 * being absent) abstains. Gates must be fail-closed themselves. */
typedef int (*ActionSelectionGate)(void* ctx, const char* action, float risk);

typedef struct {
    char name[ACTION_SELECTION_NAME_MAX];
    float expected_value; /* finite */
    float risk;           /* [0,1] */
    float cost;           /* >=0, finite */
} ActionSelectionCandidate;

typedef struct {
    float risk_penalty;   /* >=0, default 1.0 */
    float cost_penalty;   /* >=0, default 0.1 */
    float abstain_floor;  /* finite, default 0.0: score must exceed */
    ActionSelectionGate safety_gate;
    void* safety_ctx;
    ActionSelectionGate ethics_gate;
    void* ethics_ctx;
    uint64_t selected;
    uint64_t abstained_no_candidate;
    uint64_t abstained_below_floor;
    uint64_t abstained_safety;
    uint64_t abstained_ethics;
    uint64_t abstained_no_gate;
    uint64_t rejected_candidate;
    char last_selected[ACTION_SELECTION_NAME_MAX];
} ActionSelectionState;

typedef struct {
    char name[ACTION_SELECTION_NAME_MAX];
    float score;
    float risk;
    int candidate_index;
} ActionSelectionDecision;

void action_selection_init(void* state);
void action_selection_run(void* state);
void action_selection_cleanup(void* state);

int action_selection_configure(ActionSelectionState* s, float risk_penalty,
                               float cost_penalty, float abstain_floor);
int action_selection_set_gates(ActionSelectionState* s,
                               ActionSelectionGate safety_gate, void* safety_ctx,
                               ActionSelectionGate ethics_gate, void* ethics_ctx);
/* 0 selected (*out written), 1 abstained (counted, *out untouched),
 * -1 invalid arguments. Invalid candidates are counted and skipped;
 * if every candidate is invalid that is a no-candidate abstention. */
int action_selection_select(ActionSelectionState* s,
                            const ActionSelectionCandidate* candidates,
                            int candidate_count,
                            ActionSelectionDecision* out);

/* Binary MSG_REQUEST payload: one candidate to evaluate alone.
 * Name NUL-terminated, zero-padded. Handler returns 0 only when
 * the candidate is selected through both gates, -1 otherwise
 * (abstention/refusal/malformed/remote). Nothing is executed. */
typedef struct {
    uint32_t magic; /* ACTION_SELECTION_CANDIDATE_MAGIC */
    char name[ACTION_SELECTION_NAME_MAX];
    float expected_value;
    float risk;
    float cost;
} ActionSelectionCandidateMsg;
#define ACTION_SELECTION_CANDIDATE_MAGIC UINT32_C(0x41435453) /* "ACTS" */

int action_selection_handle_message(const Message* msg);

ActionSelectionState* action_selection_module_state(void);
Module* action_selection_module(void);

#endif
