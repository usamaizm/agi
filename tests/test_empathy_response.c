#include "empathy_response.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int failures = 0;
#define CHECK(cond, msg)                                  \
    do {                                                  \
        if (!(cond)) {                                    \
            printf("FAIL: %s (line %d)\n", msg, __LINE__); \
            failures++;                                   \
        }                                                 \
    } while (0)

static EmpathyInput base(void) {
    EmpathyInput in;
    memset(&in, 0, sizeof(in));
    in.confidence = 0.8;
    in.evidence_count = 3;
    return in;
}

int main(void) {
    EmpathyPlan p;
    EmpathyInput in;

    /* Neutral, evidenced: acknowledge, guardrails always on. */
    in = base();
    CHECK(empathy_plan_response(&in, &p) == EMPATHY_OK, "neutral ok");
    CHECK(p.stance == EMPATHY_STANCE_ACKNOWLEDGE, "neutral stance");
    CHECK(p.guardrails == EMPATHY_GUARD_ALL, "guardrails all");
    CHECK(!p.abstained && p.intensity_milli > 0 &&
              p.intensity_milli <= 900,
          "neutral intensity bounded");

    /* Weak / absent evidence abstains; asserts nothing. */
    in = base(); in.confidence = 0.2; in.distress = 0.9;
    CHECK(empathy_plan_response(&in, &p) == EMPATHY_OK, "weak ok");
    CHECK(p.stance == EMPATHY_STANCE_ABSTAIN_CLARIFY && p.abstained,
          "weak abstains");
    CHECK((p.actions & EMPATHY_ACT_ASK) != 0 &&
              (p.actions & EMPATHY_ACT_REFLECT) == 0,
          "abstain asks, does not reflect as fact");
    in = base(); in.evidence_count = 0;
    CHECK(empathy_plan_response(&in, &p) == EMPATHY_OK &&
              p.abstained,
          "no evidence abstains");

    /* Danger outranks abstention, space, and celebration. */
    in = base(); in.confidence = 0.1;
    in.context_flags = EMPATHY_CTX_DANGER | EMPATHY_CTX_WANTS_SPACE |
                       EMPATHY_CTX_CELEBRATION;
    CHECK(empathy_plan_response(&in, &p) == EMPATHY_OK, "danger ok");
    CHECK(p.stance == EMPATHY_STANCE_SAFETY_FIRST &&
              (p.actions & EMPATHY_ACT_SAFETY_CHECK) != 0,
          "danger safety first");
    /* Severe distress + need also routes to safety. */
    in = base(); in.distress = 0.9; in.need_help = 0.7;
    CHECK(empathy_plan_response(&in, &p) == EMPATHY_OK &&
              p.stance == EMPATHY_STANCE_SAFETY_FIRST,
          "severe safety first");

    /* Wants-space outranks support/celebration, never safety. */
    in = base(); in.distress = 0.6;
    in.context_flags = EMPATHY_CTX_WANTS_SPACE | EMPATHY_CTX_GRIEF;
    CHECK(empathy_plan_response(&in, &p) == EMPATHY_OK &&
              p.stance == EMPATHY_STANCE_GIVE_SPACE,
          "space honoured");

    /* Mixed signals acknowledged, not averaged. */
    in = base(); in.valence = 0.8; in.distress = 0.8; in.need_help = 0.2;
    CHECK(empathy_plan_response(&in, &p) == EMPATHY_OK &&
              p.stance == EMPATHY_STANCE_ACKNOWLEDGE_MIXED,
          "mixed stance");

    /* Grief/support; help offered only when need is signalled. */
    in = base(); in.context_flags = EMPATHY_CTX_GRIEF; in.distress = 0.5;
    CHECK(empathy_plan_response(&in, &p) == EMPATHY_OK &&
              p.stance == EMPATHY_STANCE_SUPPORT &&
              (p.actions & EMPATHY_ACT_OFFER_HELP) == 0,
          "grief support, no unsolicited fix");
    in.need_help = 0.6;
    CHECK(empathy_plan_response(&in, &p) == EMPATHY_OK &&
              (p.actions & EMPATHY_ACT_OFFER_HELP) != 0,
          "need signals offer");

    /* Celebration and practical help. */
    in = base(); in.valence = 0.7; in.arousal = 0.8;
    CHECK(empathy_plan_response(&in, &p) == EMPATHY_OK &&
              p.stance == EMPATHY_STANCE_CELEBRATE,
          "celebrate");
    in = base(); in.context_flags = EMPATHY_CTX_HELP_ASKED;
    CHECK(empathy_plan_response(&in, &p) == EMPATHY_OK &&
              p.stance == EMPATHY_STANCE_PRACTICAL_HELP,
          "help asked");

    /* Intensity grows with confidence, capped below full. */
    EmpathyPlan lo, hi;
    in = base(); in.distress = 0.6; in.confidence = 0.4;
    CHECK(empathy_plan_response(&in, &lo) == EMPATHY_OK, "lo");
    in.confidence = 1.0;
    CHECK(empathy_plan_response(&in, &hi) == EMPATHY_OK, "hi");
    CHECK(hi.intensity_milli > lo.intensity_milli &&
              hi.intensity_milli <= 900,
          "confidence scales, capped");

    /* Simulated appraisal echoed tagged, never merged: values are
     * the other's, confidence carried through. */
    CHECK(hi.simulated_distress == 0.6 && hi.confidence == 1.0,
          "simulated echo");
    CHECK(strcmp(empathy_stance_name(EMPATHY_STANCE_SUPPORT),
                 "support") == 0 &&
              strcmp(empathy_stance_name((EmpathyStance)99),
                     "unknown") == 0,
          "stance names");

    /* Fail-closed: output untouched on every invalid input. */
    EmpathyPlan sentinel;
    memset(&sentinel, 0xA5, sizeof(sentinel));
    EmpathyPlan before = sentinel;
    in = base(); in.valence = NAN;
    CHECK(empathy_plan_response(&in, &sentinel) ==
                  EMPATHY_ERR_INVALID &&
              memcmp(&sentinel, &before, sizeof(sentinel)) == 0,
          "NaN untouched");
    in = base(); in.distress = 1.5;
    CHECK(empathy_plan_response(&in, &sentinel) ==
                  EMPATHY_ERR_INVALID &&
              memcmp(&sentinel, &before, sizeof(sentinel)) == 0,
          "range untouched");
    in = base(); in.context_flags = 1u << 9;
    CHECK(empathy_plan_response(&in, &sentinel) ==
                  EMPATHY_ERR_INVALID &&
              memcmp(&sentinel, &before, sizeof(sentinel)) == 0,
          "unknown flag untouched");
    CHECK(empathy_plan_response(NULL, &sentinel) ==
                  EMPATHY_ERR_INVALID &&
              empathy_plan_response(&in, NULL) == EMPATHY_ERR_INVALID,
          "NULL rejected");

    if (failures) {
        printf("test_empathy_response: %d failures\n", failures);
        return 1;
    }
    printf("test_empathy_response: OK\n");
    return 0;
}
