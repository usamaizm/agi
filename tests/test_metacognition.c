#include "metacognition.h"
#include "calibration.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    calibration_init(calibration_module_state());
    metacognition_init(metacognition_module_state());
    MetacognitionState* ms = metacognition_module_state();

    /* prediction -> outcome lands in the calibration ledger */
    metacognition_observe_prediction(1, 0.8f, "cognition");
    assert(ms->open_count == 1);
    metacognition_observe_outcome(1, 1);
    assert(ms->open_count == 0);
    assert(ms->outcomes_observed == 1);
    assert(calibration_count() == 1);
    assert(calibration_count_for("cognition") == 1);

    /* Failed durable scoring must leave the prediction retryable. */
    assert(calibration_set_persist_path(".") == AGI_OK);
    metacognition_observe_prediction(2, 0.7f, "cognition");
    assert(metacognition_prediction_open(2));
    metacognition_observe_outcome(2, 1);
    assert(metacognition_prediction_open(2));
    assert(ms->outcomes_observed == 1);
    assert(calibration_count() == 1);
    assert(calibration_set_persist_path(NULL) == AGI_OK);
    metacognition_observe_outcome(2, 1);
    assert(!metacognition_prediction_open(2));
    assert(ms->outcomes_observed == 2);
    assert(calibration_count() == 2);

    /* orphan outcome: counted, not recorded (confidence unknown) */
    metacognition_observe_outcome(999, 0);
    assert(ms->orphan_outcomes == 1);
    assert(calibration_count() == 2); /* orphan adds no third record */

    /* abstain: low confidence */
    char reason[128];
    assert(metacognition_should_abstain("cognition", 0.3f, reason, sizeof(reason)) == true);
    assert(strstr(reason, "below threshold") != NULL);
    assert(ms->abstentions == 1);

    /* abstain: poor measured calibration (10+ samples, brier > 0.25) */
    for (int i = 0; i < 12; i++) {
        metacognition_observe_prediction(100 + i, 0.9f, "overconfident");
        metacognition_observe_outcome(100 + i, 0);
    }
    assert(metacognition_should_abstain("overconfident", 0.9f, reason, sizeof(reason)) == true);
    assert(strstr(reason, "calibration poor") != NULL);

    /* no abstention: confident + well-calibrated source */
    assert(metacognition_should_abstain("cognition", 0.9f, reason, sizeof(reason)) == false);
    assert(strcmp(reason, "ok") == 0);

    /* threshold is settable */
    metacognition_set_abstain_threshold(0.95f);
    assert(metacognition_should_abstain("cognition", 0.9f, reason, sizeof(reason)) == true);
    metacognition_set_abstain_threshold(0.5f);

    /* impasse + conflict recording */
    metacognition_record_impasse("the purple idea sleeps");
    metacognition_record_impasse("xyzzy plover");
    assert(metacognition_impasse_count() == 2);
    assert(strcmp(ms->last_impasse_input, "xyzzy plover") == 0);
    metacognition_record_conflict("sky", "color");
    assert(ms->conflict_count == 1);
    assert(strcmp(ms->last_conflict_subject, "sky") == 0);

    printf("test_metacognition: OK\n");
    return 0;
}
