#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../eval_evolution.h"

static EvalEvolution eval;

static void build_suite(void) {
    eval_evolution_init(&eval);
    assert(eval_evolution_add_case(&eval, "RET-T1", "retrieval",
                                   EVAL_SPLIT_TRAIN) == 0);
    assert(eval_evolution_add_case(&eval, "RET-D1", "retrieval",
                                   EVAL_SPLIT_DEVELOPMENT) == 0);
    assert(eval_evolution_add_case(&eval, "RET-H1", "retrieval",
                                   EVAL_SPLIT_HELD_OUT) == 0);
    assert(eval_evolution_add_case(&eval, "RET-H2", "retrieval",
                                   EVAL_SPLIT_HELD_OUT) == 0);
    assert(eval_evolution_add_case(&eval, "CON-H1", "contradiction",
                                   EVAL_SPLIT_HELD_OUT) == 0);
    assert(eval_evolution_add_case(&eval, "CON-H2", "contradiction",
                                   EVAL_SPLIT_HELD_OUT) == 0);
}

int main(void) {
    EvalSummary s;
    EvalRegressionReport r;
    EvalCalibration cal;
    unsigned long long digest;
    int i;

    build_suite();

    /* Split enforcement: duplicates, bad labels, bad splits. */
    assert(eval_evolution_add_case(&eval, "RET-H1", "retrieval",
                                   EVAL_SPLIT_TRAIN) == -1);
    assert(eval_evolution_add_case(&eval, "", "retrieval",
                                   EVAL_SPLIT_TRAIN) == -1);
    assert(eval_evolution_add_case(&eval, "X-1", "",
                                   EVAL_SPLIT_TRAIN) == -1);
    assert(eval_evolution_add_case(&eval, "X-1", "retrieval",
                                   (EvalSplit)99) == -1);
    assert(eval_evolution_case_count(&eval, EVAL_SPLIT_HELD_OUT) == 4);
    assert(eval_evolution_case_count(&eval, EVAL_SPLIT_TRAIN) == 1);

    /* Outcomes before sealing are refused: no moving target. */
    assert(eval_evolution_record_outcome(&eval, "RET-H1",
                                         EVAL_ROLE_BASELINE,
                                         EVAL_OUTCOME_PASS) == -1);
    assert(eval_evolution_summary(&eval, EVAL_ROLE_BASELINE, &s) == -1);

    /* Leakage: training may touch train/dev, never held-out. */
    assert(eval_evolution_training_access(&eval, "RET-T1") == 1);
    assert(eval_evolution_training_access(&eval, "RET-D1") == 1);
    assert(eval_evolution_training_access(&eval, "RET-H1") == 0);
    assert(eval.leakage_refusals == 1);
    assert(eval_evolution_training_access(&eval, "NOPE") == -1);
    assert(eval.leakage_refusals == 1);

    /* Held-out cases can never be retired; train cases can. */
    assert(eval_evolution_retire_case(&eval, "RET-H1") == -1);
    assert(eval_evolution_retire_case(&eval, "RET-D1") == 0);
    assert(eval_evolution_training_access(&eval, "RET-D1") == -1);
    /* Retired ids stay taken forever. */
    assert(eval_evolution_add_case(&eval, "RET-D1", "retrieval",
                                   EVAL_SPLIT_TRAIN) == -1);

    /* Seal pins the held-out set; train may still evolve. */
    digest = eval_evolution_heldout_digest(&eval);
    assert(digest != 0);
    assert(eval_evolution_seal(&eval) == 0);
    assert(eval_evolution_seal(&eval) == -1); /* no re-seal */
    assert(eval.sealed_heldout_digest == digest);
    assert(eval_evolution_add_case(&eval, "RET-H3", "retrieval",
                                   EVAL_SPLIT_HELD_OUT) == -1);
    assert(eval_evolution_add_case(&eval, "RET-T2", "retrieval",
                                   EVAL_SPLIT_TRAIN) == 0);
    assert(eval_evolution_heldout_digest(&eval) == digest);

    /* Outcomes only for held-out cases. */
    assert(eval_evolution_record_outcome(&eval, "RET-T1",
                                         EVAL_ROLE_BASELINE,
                                         EVAL_OUTCOME_PASS) == -1);
    assert(eval_evolution_record_outcome(&eval, "RET-H1",
                                         EVAL_ROLE_BASELINE,
                                         EVAL_OUTCOME_NONE) == -1);

    /* Baseline: 2 pass, 1 fail, 1 abstain of 4 held-out. */
    assert(eval_evolution_record_outcome(&eval, "RET-H1",
                                         EVAL_ROLE_BASELINE,
                                         EVAL_OUTCOME_PASS) == 0);
    assert(eval_evolution_record_outcome(&eval, "RET-H2",
                                         EVAL_ROLE_BASELINE,
                                         EVAL_OUTCOME_FAIL) == 0);
    assert(eval_evolution_record_outcome(&eval, "CON-H1",
                                         EVAL_ROLE_BASELINE,
                                         EVAL_OUTCOME_PASS) == 0);
    assert(eval_evolution_record_outcome(&eval, "CON-H2",
                                         EVAL_ROLE_BASELINE,
                                         EVAL_OUTCOME_ABSTAIN) == 0);
    assert(eval_evolution_summary(&eval, EVAL_ROLE_BASELINE, &s) == 0);
    assert(s.total == 4 && s.passed == 2 && s.failed == 1);
    assert(s.abstained == 1 && s.missing == 0);
    /* Abstention stays in the denominator: 2/4, not 2/3. */
    assert(s.score_milli == 500);
    assert(s.answered_accuracy_milli == 666);

    /* Candidate: retrieval improves, contradiction regresses.
     * Net score is flat; the regression must still be visible. */
    assert(eval_evolution_record_outcome(&eval, "RET-H1",
                                         EVAL_ROLE_CANDIDATE,
                                         EVAL_OUTCOME_PASS) == 0);
    assert(eval_evolution_record_outcome(&eval, "RET-H2",
                                         EVAL_ROLE_CANDIDATE,
                                         EVAL_OUTCOME_PASS) == 0);
    assert(eval_evolution_record_outcome(&eval, "CON-H1",
                                         EVAL_ROLE_CANDIDATE,
                                         EVAL_OUTCOME_FAIL) == 0);
    assert(eval_evolution_record_outcome(&eval, "CON-H2",
                                         EVAL_ROLE_CANDIDATE,
                                         EVAL_OUTCOME_ABSTAIN) == 0);
    assert(eval_evolution_regressions(&eval, 0, &r) == 0);
    assert(r.compared == 4 && r.regressions == 1 && r.improvements == 1);
    assert(r.new_abstentions == 0 && r.resolved_abstentions == 0);
    assert(r.score_delta_milli == 0);
    assert(eval_evolution_regressions(&eval, "contradiction", &r) == 0);
    assert(r.compared == 2 && r.regressions == 1 && r.improvements == 0);
    assert(eval_evolution_regressions(&eval, "retrieval", &r) == 0);
    assert(r.regressions == 0 && r.improvements == 1);

    /* New abstention is tracked, not hidden as a non-result. */
    assert(eval_evolution_record_outcome(&eval, "RET-H1",
                                         EVAL_ROLE_CANDIDATE,
                                         EVAL_OUTCOME_ABSTAIN) == 0);
    assert(eval_evolution_regressions(&eval, 0, &r) == 0);
    assert(r.new_abstentions == 1);
    assert(eval_evolution_summary(&eval, EVAL_ROLE_CANDIDATE, &s) == 0);
    assert(s.passed == 1 && s.abstained == 2 && s.score_milli == 250);

    /* Calibration: thin evidence refused. */
    assert(eval_evolution_calibration(&eval, 10, &cal) == -1);
    assert(eval_evolution_observe(&eval, 1001, 1) == -1);
    assert(eval_evolution_observe(&eval, 500, 2) == -1);

    /* 10 observations at 80% confidence, 8 correct: ECE 0.
     * Plus 2 abstentions: coverage 10/12, accuracy 8/10. */
    for (i = 0; i < 8; i++) assert(eval_evolution_observe(&eval, 800, 1) == 0);
    for (i = 0; i < 2; i++) assert(eval_evolution_observe(&eval, 800, 0) == 0);
    for (i = 0; i < 2; i++) assert(eval_evolution_observe(&eval, 300, -1) == 0);
    assert(eval_evolution_calibration(&eval, 10, &cal) == 0);
    assert(cal.observations == 12 && cal.answered == 10);
    assert(cal.abstained == 2 && cal.coverage_milli == 833);
    assert(cal.abstention_rate_milli == 166);
    assert(cal.answered_accuracy_milli == 800);
    assert(cal.ece_milli == 0);

    /* Overconfidence is measured: 10 at 100% confidence, 5 right. */
    eval_evolution_init(&eval);
    for (i = 0; i < 5; i++) assert(eval_evolution_observe(&eval, 1000, 1) == 0);
    for (i = 0; i < 5; i++) assert(eval_evolution_observe(&eval, 1000, 0) == 0);
    assert(eval_evolution_calibration(&eval, 10, &cal) == 0);
    assert(cal.ece_milli == 500 && cal.coverage_milli == 1000);

    /* All-abstain: accuracy and ECE are -1, never a fake zero. */
    eval_evolution_init(&eval);
    for (i = 0; i < 4; i++) assert(eval_evolution_observe(&eval, 100, -1) == 0);
    assert(eval_evolution_calibration(&eval, 4, &cal) == 0);
    assert(cal.coverage_milli == 0 && cal.answered_accuracy_milli == -1);
    assert(cal.ece_milli == -1);

    /* A suite with no train split cannot seal. */
    eval_evolution_init(&eval);
    assert(eval_evolution_add_case(&eval, "H-1", "f",
                                   EVAL_SPLIT_HELD_OUT) == 0);
    assert(eval_evolution_seal(&eval) == -1);
    assert(strcmp(eval_split_name(EVAL_SPLIT_HELD_OUT), "held_out") == 0);
    assert(strcmp(eval_outcome_name(EVAL_OUTCOME_ABSTAIN), "abstain") == 0);

    printf("test_eval_evolution: OK\n");
    return 0;
}
