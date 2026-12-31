#include "empathy_response.h"

#include <math.h>
#include <stddef.h>

#define EMPATHY_MIN_CONFIDENCE 0.35
#define EMPATHY_INTENSITY_CAP_MILLI 900

static bool in_range(double v, double lo, double hi) {
    return isfinite(v) && v >= lo && v <= hi;
}

static int intensity_for(double base, double confidence) {
    double scaled = base * (0.4 + 0.6 * confidence);
    int milli = (int)(scaled * 1000.0 + 0.5);
    if (milli < 0) milli = 0;
    if (milli > EMPATHY_INTENSITY_CAP_MILLI)
        milli = EMPATHY_INTENSITY_CAP_MILLI;
    return milli;
}

const char* empathy_stance_name(EmpathyStance stance) {
    switch (stance) {
    case EMPATHY_STANCE_ABSTAIN_CLARIFY: return "abstain_clarify";
    case EMPATHY_STANCE_ACKNOWLEDGE: return "acknowledge";
    case EMPATHY_STANCE_ACKNOWLEDGE_MIXED: return "acknowledge_mixed";
    case EMPATHY_STANCE_SUPPORT: return "support";
    case EMPATHY_STANCE_CELEBRATE: return "celebrate";
    case EMPATHY_STANCE_PRACTICAL_HELP: return "practical_help";
    case EMPATHY_STANCE_GIVE_SPACE: return "give_space";
    case EMPATHY_STANCE_SAFETY_FIRST: return "safety_first";
    }
    return "unknown";
}

int empathy_plan_response(const EmpathyInput* in, EmpathyPlan* out) {
    if (!in || !out) return EMPATHY_ERR_INVALID;
    if (!in_range(in->valence, -1.0, 1.0) ||
        !in_range(in->arousal, 0.0, 1.0) ||
        !in_range(in->distress, 0.0, 1.0) ||
        !in_range(in->need_help, 0.0, 1.0) ||
        !in_range(in->confidence, 0.0, 1.0) ||
        (in->context_flags & ~(uint32_t)EMPATHY_CTX_ALL) != 0)
        return EMPATHY_ERR_INVALID;

    EmpathyPlan plan;
    plan.guardrails = EMPATHY_GUARD_ALL;
    plan.abstained = false;
    plan.simulated_valence = in->valence;
    plan.simulated_distress = in->distress;
    plan.confidence = in->confidence;

    bool danger = (in->context_flags & EMPATHY_CTX_DANGER) != 0;
    bool severe = in->distress >= 0.85 && in->need_help >= 0.5;

    if (danger || severe) {
        /* Safety outranks abstention too: a danger flag is itself
         * observed evidence, and checking safety asserts nothing
         * about the other's feelings. */
        plan.stance = EMPATHY_STANCE_SAFETY_FIRST;
        plan.actions = EMPATHY_ACT_SAFETY_CHECK | EMPATHY_ACT_LISTEN |
                       EMPATHY_ACT_OFFER_HELP;
        plan.intensity_milli = intensity_for(0.9, in->confidence);
    } else if (in->evidence_count == 0 ||
               in->confidence < EMPATHY_MIN_CONFIDENCE) {
        plan.stance = EMPATHY_STANCE_ABSTAIN_CLARIFY;
        plan.actions = EMPATHY_ACT_LISTEN | EMPATHY_ACT_ASK;
        plan.intensity_milli = intensity_for(0.3, in->confidence);
        plan.abstained = true;
    } else if ((in->context_flags & EMPATHY_CTX_WANTS_SPACE) != 0) {
        plan.stance = EMPATHY_STANCE_GIVE_SPACE;
        plan.actions = EMPATHY_ACT_GIVE_SPACE | EMPATHY_ACT_LISTEN;
        plan.intensity_milli = intensity_for(0.25, in->confidence);
    } else if (in->valence >= 0.6 && in->distress >= 0.6) {
        /* Mixed signals are real; never average them away. */
        plan.stance = EMPATHY_STANCE_ACKNOWLEDGE_MIXED;
        plan.actions = EMPATHY_ACT_REFLECT | EMPATHY_ACT_ASK |
                       EMPATHY_ACT_LISTEN;
        plan.intensity_milli = intensity_for(0.55, in->confidence);
    } else if ((in->context_flags & EMPATHY_CTX_GRIEF) != 0 ||
               in->distress >= 0.4 || in->valence <= -0.4) {
        plan.stance = EMPATHY_STANCE_SUPPORT;
        plan.actions = EMPATHY_ACT_REFLECT | EMPATHY_ACT_LISTEN;
        if (in->need_help >= 0.4 ||
            (in->context_flags & EMPATHY_CTX_HELP_ASKED) != 0)
            plan.actions |= EMPATHY_ACT_OFFER_HELP;
        plan.intensity_milli =
            intensity_for(0.45 + 0.4 * in->distress, in->confidence);
    } else if ((in->context_flags & EMPATHY_CTX_HELP_ASKED) != 0 ||
               in->need_help >= 0.6) {
        plan.stance = EMPATHY_STANCE_PRACTICAL_HELP;
        plan.actions = EMPATHY_ACT_OFFER_HELP | EMPATHY_ACT_ASK |
                       EMPATHY_ACT_LISTEN;
        plan.intensity_milli = intensity_for(0.6, in->confidence);
    } else if ((in->context_flags & EMPATHY_CTX_CELEBRATION) != 0 ||
               (in->valence >= 0.5 && in->distress < 0.4)) {
        plan.stance = EMPATHY_STANCE_CELEBRATE;
        plan.actions = EMPATHY_ACT_CELEBRATE_WITH | EMPATHY_ACT_REFLECT |
                       EMPATHY_ACT_LISTEN;
        plan.intensity_milli =
            intensity_for(0.4 + 0.3 * in->arousal, in->confidence);
    } else {
        plan.stance = EMPATHY_STANCE_ACKNOWLEDGE;
        plan.actions = EMPATHY_ACT_REFLECT | EMPATHY_ACT_LISTEN;
        plan.intensity_milli = intensity_for(0.4, in->confidence);
    }

    *out = plan;
    return EMPATHY_OK;
}
