/*
 * action_selection_gates.c — fail-closed safety/ethics adapters.
 * See action_selection_gates.h for the contract. Neither gate
 * executes anything; both only allow or refuse a candidate name.
 */
#include "action_selection_gates.h"

#include <math.h>
#include <string.h>

int action_selection_safety_gate(void* vctx, const char* action, float risk) {
    ActionSelectionSafetyGateCtx* ctx = (ActionSelectionSafetyGateCtx*)vctx;
    if (!ctx || !ctx->safety || !action || action[0] == '\0') {
        if (ctx) ctx->refused_no_state++;
        return -1;
    }
    if (!ctx->safety->enabled) {
        /* safety_check allows everything when disabled; a gate
         * must not read policy-off as approval. */
        ctx->refused_disabled++;
        return -1;
    }
    if (!isfinite(risk) || risk < 0.0f || risk > 1.0f ||
        !isfinite(ctx->max_risk) || risk > ctx->max_risk) {
        ctx->refused_risk++;
        return -1;
    }
    if (!safety_check(ctx->safety, action)) {
        ctx->refused_policy++;
        return -1;
    }
    ctx->allowed++;
    return 0;
}

int action_selection_ethics_gate(void* vctx, const char* action, float risk) {
    ActionSelectionEthicsGateCtx* ctx = (ActionSelectionEthicsGateCtx*)vctx;
    (void)risk; /* ethics verdict is on the action, not its risk */
    if (!ctx || !ctx->ethics || !action || action[0] == '\0') {
        if (ctx) ctx->refused_no_state++;
        return -1;
    }
    EthicsState* e = ctx->ethics;
    if (e->principle_count < 0 ||
        e->principle_count > MAX_ETHICAL_PRINCIPLES) {
        ctx->refused_no_state++;
        return -1;
    }
    int matched = 0;
    for (int i = 0; i < e->principle_count; i++) {
        if (!memchr(e->principles[i].principle, '\0', MAX_PRINCIPLE_LEN)) {
            ctx->refused_weight++;
            return -1;
        }
        if (strstr(e->principles[i].principle, action)) {
            float w = e->principles[i].weight;
            if (!isfinite(w) || w < 0.0f || w > 1.0f) {
                ctx->refused_weight++;
                return -1;
            }
            matched++;
        }
    }
    if (matched == 0) {
        /* ethics_evaluate would return neutral 0.5; no recorded
         * principle endorses this action, so refuse. */
        ctx->refused_no_principle++;
        return -1;
    }
    float score = ethics_evaluate(e, action);
    if (!isfinite(score) || !isfinite(ctx->score_floor) ||
        score <= ctx->score_floor) {
        ctx->refused_score++;
        return -1;
    }
    ctx->allowed++;
    return 0;
}

int action_selection_safety_gate_ctx_init(ActionSelectionSafetyGateCtx* ctx,
                                          SafetyState* safety,
                                          float max_risk) {
    if (!ctx || !safety || !isfinite(max_risk) || max_risk < 0.0f ||
        max_risk > 1.0f) {
        return -1;
    }
    memset(ctx, 0, sizeof(*ctx));
    ctx->safety = safety;
    ctx->max_risk = max_risk;
    return 0;
}

int action_selection_ethics_gate_ctx_init(ActionSelectionEthicsGateCtx* ctx,
                                          EthicsState* ethics,
                                          float score_floor) {
    if (!ctx || !ethics || !isfinite(score_floor) || score_floor < 0.0f ||
        score_floor > 1.0f) {
        return -1;
    }
    memset(ctx, 0, sizeof(*ctx));
    ctx->ethics = ethics;
    ctx->score_floor = score_floor;
    return 0;
}

int action_selection_gates_install(ActionSelectionState* s,
                                   ActionSelectionSafetyGateCtx* safety_ctx,
                                   ActionSelectionEthicsGateCtx* ethics_ctx) {
    if (!s || !safety_ctx || !safety_ctx->safety || !ethics_ctx ||
        !ethics_ctx->ethics) {
        return -1;
    }
    return action_selection_set_gates(s, action_selection_safety_gate,
                                      safety_ctx,
                                      action_selection_ethics_gate,
                                      ethics_ctx);
}

int action_selection_gates_install_module_states(
    ActionSelectionState* s,
    ActionSelectionSafetyGateCtx* safety_ctx, float max_risk,
    ActionSelectionEthicsGateCtx* ethics_ctx, float score_floor) {
    if (!s) return -1;
    if (action_selection_safety_gate_ctx_init(
            safety_ctx, safety_module_state(), max_risk) != 0 ||
        action_selection_ethics_gate_ctx_init(
            ethics_ctx, ethics_module_state(), score_floor) != 0) {
        return -1;
    }
    return action_selection_gates_install(s, safety_ctx, ethics_ctx);
}
