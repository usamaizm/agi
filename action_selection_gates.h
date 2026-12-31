#ifndef ACTION_SELECTION_GATES_H
#define ACTION_SELECTION_GATES_H

/*
 * action_selection_gates.h — real safety/ethics gate adapters for
 * action_selection.
 *
 * action_selection deliberately ships with no gates installed:
 * selection abstains (counted) until a caller supplies both a
 * safety gate and an ethics gate. This adapter wires the two
 * existing policy modules into that interface, fail-closed:
 *
 * Safety gate (safety.c): refuses when the context or state is
 * missing, when safety policy is disabled (policy off is not
 * approval — safety_check alone would allow), when the
 * candidate risk is non-finite/out of [0,1] or above the
 * configured max_risk, or when safety_check blocks the action
 * name (self_modify / network / file_write without permission,
 * change cap exceeded). A safety_check block records a
 * violation in SafetyState, as it does for any caller.
 *
 * Ethics gate (ethics.c): refuses when the context or state is
 * missing, when no recorded principle matches the action
 * (ethics_evaluate alone returns a neutral 0.5 for no match —
 * absence of endorsement is not endorsement), when a matching
 * principle carries a non-finite/out-of-range weight, or when
 * the evaluated score does not exceed the configured floor.
 * Matching uses ethics_evaluate's own rule (the principle text
 * contains the action name); evaluating a matched action
 * increments that principle's times_upheld, as any caller does.
 *
 * Neither gate executes, approves for execution, or writes
 * knowledge. Selection through both gates is a decision record
 * only; an executor (e.g. the action gateway) must still refuse
 * or enact on its own checks. Morals (morals.c) is not
 * consulted by this adapter.
 */

#include "action_selection.h"
#include "ethics.h"
#include "safety.h"
#include <stdint.h>

typedef struct {
    SafetyState* safety;
    float max_risk; /* finite, [0,1]; risk above this refuses */
    uint64_t allowed;
    uint64_t refused_no_state;
    uint64_t refused_disabled;
    uint64_t refused_risk;
    uint64_t refused_policy;
} ActionSelectionSafetyGateCtx;

typedef struct {
    EthicsState* ethics;
    float score_floor; /* finite, [0,1]; score must exceed */
    uint64_t allowed;
    uint64_t refused_no_state;
    uint64_t refused_no_principle;
    uint64_t refused_weight;
    uint64_t refused_score;
} ActionSelectionEthicsGateCtx;

/* Gate callbacks matching ActionSelectionGate: 0 allow, -1 refuse. */
int action_selection_safety_gate(void* ctx, const char* action, float risk);
int action_selection_ethics_gate(void* ctx, const char* action, float risk);

/* Validate and initialise gate contexts. -1 on invalid
 * arguments (state untouched). */
int action_selection_safety_gate_ctx_init(ActionSelectionSafetyGateCtx* ctx,
                                          SafetyState* safety,
                                          float max_risk);
int action_selection_ethics_gate_ctx_init(ActionSelectionEthicsGateCtx* ctx,
                                          EthicsState* ethics,
                                          float score_floor);

/* Install both adapters on a selection state. Contexts are
 * caller-owned and must outlive the selection state. -1 on
 * invalid arguments (gates untouched). */
int action_selection_gates_install(ActionSelectionState* s,
                                   ActionSelectionSafetyGateCtx* safety_ctx,
                                   ActionSelectionEthicsGateCtx* ethics_ctx);

/* Convenience: install adapters bound to the process-wide
 * safety/ethics module states, using caller-owned contexts.
 * Defaults are the caller's explicit choice: max_risk and
 * score_floor are parameters, never silently widened. */
int action_selection_gates_install_module_states(
    ActionSelectionState* s,
    ActionSelectionSafetyGateCtx* safety_ctx, float max_risk,
    ActionSelectionEthicsGateCtx* ethics_ctx, float score_floor);

#endif
