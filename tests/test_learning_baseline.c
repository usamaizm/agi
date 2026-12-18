/* test_learning_baseline.c -- Milestone D, D0: learning baselines.
 *
 * Measures the held-out baselines that D1/D2 must beat, using the
 * fixture corpus (tests/fixtures/learning_corpus.dat) and the
 * pre-learning system. Every baseline is asserted as a deterministic
 * value derived from the design (section 6.2); nothing here exercises
 * the D1 router or the D2 pattern trainer -- those are the D1/D2
 * acceptance tests' job. The test reads the corpus and checks the
 * 50/50 train/heldout split holds for every family first.
 *
 * Expected baselines (design section 6.2, predicted by design
 * analysis; this test is the first measurement of them):
 *   PRED   held-out accuracy 0.5 (10/20): straightforward cases
 *          predict correctly, competing cases predict the first-taught
 *          consequent and are wrong.
 *   RECALL recall_best returns -1 on an empty store.
 *   SKILL  proficiency 0.0 for an unacquired skill.
 *   FORGET no baseline is measurable before learning exists; recorded
 *          as not applicable, not faked.
 *   POISON bad feedback moves appreciation only; the relation strength
 *          is unchanged (no strength update exists before D1).
 *   Brier  -1.0 on an empty calibration ledger.
 * The whole PRED measurement is run twice on fresh states and must
 * repeat exactly.
 */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "attention.h"
#include "calibration.h"
#include "clock.h"
#include "cognition.h"
#include "context.h"
#include "counter_factual.h"
#include "curiosity.h"
#include "episodic_memory.h"
#include "event_bus.h"
#include "learning.h"
#include "memory.h"
#include "module.h"
#include "semantic_web.h"
#include "working_memory.h"
#include "tests/learning_fixture.h"

static void init_cognition_side(void)
{
    cognition_init(cognition_module_state());
    attention_init(attention_module_state());
    working_memory_init(working_memory_module_state());
    episodic_memory_init(episodic_memory_module_state());
    event_bus_init(event_bus_module_state());
    memory_init(memory_module_state());
    counter_factual_init(counter_factual_module_state());
    curiosity_init(curiosity_get());
}

static void teach_pred(Cognition *c, const LearningFixturePred *pr)
{
    char buf[128];
    snprintf(buf, sizeof(buf), "%s causes %s", pr->antecedent, pr->first);
    cognition_perceive(c, buf);
    cognition_cycle(c);
    if (pr->second[0]) {
        snprintf(buf, sizeof(buf), "%s causes %s", pr->antecedent, pr->second);
        cognition_perceive(c, buf);
        cognition_cycle(c);
    }
}

/* Parse "If <from> then <to>" into to_out. Returns 0 on success. */
static int parse_prediction_consequent(const char *prediction, char *to_out, size_t to_size)
{
    char from[LEARNING_FIXTURE_WORD_LEN];
    if (sscanf(prediction, "If %23s then %23s", from, to_out) != 2) return -1;
    (void)to_size;
    return 0;
}

/* Measure PRED accuracy for one split on a fresh cognition state.
 * Returns the number correct; total_out receives the case count. */
static int measure_pred_split(const LearningFixtureCorpus *corpus, int split, int *total_out)
{
    init_cognition_side();
    Cognition *c = cognition_module_state();
    int correct = 0;
    int total = 0;
    for (int i = 0; i < corpus->pred_count; i++) {
        const LearningFixturePred *pr = &corpus->pred[i];
        if (pr->split != split) continue;
        total++;
        teach_pred(c, pr);
        char predicted_to[LEARNING_FIXTURE_WORD_LEN];
        assert(c->prediction_pending);
        assert(parse_prediction_consequent(c->last_prediction, predicted_to,
                                           sizeof(predicted_to)) == 0);
        int occurred = strcmp(predicted_to, pr->expected) == 0;
        if (occurred) correct++;
        /* Score directly (not through the D1 router): the baseline is
         * what the pre-learning system could do. */
        cognition_record_prediction_outcome(c, c->last_prediction, occurred);
        assert(!c->prediction_pending);
    }
    *total_out = total;
    return correct;
}

int main(void)
{
    LearningFixtureCorpus corpus;
    assert(learning_fixture_load("tests/fixtures/learning_corpus.dat", &corpus) == 0);

    /* The 50/50 split holds for every family. */
    assert(learning_fixture_count_split(&corpus, 'P', 0) ==
           learning_fixture_count_split(&corpus, 'P', 1));
    assert(learning_fixture_count_split(&corpus, 'P', 0) == 20);
    assert(learning_fixture_count_split(&corpus, 'S', 0) ==
           learning_fixture_count_split(&corpus, 'S', 1));
    assert(learning_fixture_count_split(&corpus, 'F', 0) ==
           learning_fixture_count_split(&corpus, 'F', 1));
    assert(learning_fixture_count_split(&corpus, 'O', 0) ==
           learning_fixture_count_split(&corpus, 'O', 1));
    int recall_seeds_train = 0, recall_seeds_heldout = 0;
    int recall_queries_train = 0, recall_queries_heldout = 0;
    for (int i = 0; i < corpus.recall_count; i++) {
        if (corpus.recall[i].is_query) {
            if (corpus.recall[i].split == 0) recall_queries_train++;
            else recall_queries_heldout++;
        } else {
            if (corpus.recall[i].split == 0) recall_seeds_train++;
            else recall_seeds_heldout++;
        }
    }
    assert(recall_seeds_train == 3 && recall_seeds_heldout == 3);
    assert(recall_queries_train == 1 && recall_queries_heldout == 1);

    /* PRED baseline: held-out accuracy 0.5, train accuracy 0.5. */
    int train_total = 0, heldout_total = 0;
    int train_correct = measure_pred_split(&corpus, 0, &train_total);
    int heldout_correct = measure_pred_split(&corpus, 1, &heldout_total);
    assert(train_total == 20 && heldout_total == 20);
    assert(train_correct == 10);
    assert(heldout_correct == 10);
    printf("PRED baseline: train %d/%d heldout %d/%d\n",
           train_correct, train_total, heldout_correct, heldout_total);

    /* PRED repeatability: the same measurement on fresh states repeats. */
    int train_total2 = 0, heldout_total2 = 0;
    int train_correct2 = measure_pred_split(&corpus, 0, &train_total2);
    int heldout_correct2 = measure_pred_split(&corpus, 1, &heldout_total2);
    assert(train_correct2 == train_correct && train_total2 == train_total);
    assert(heldout_correct2 == heldout_correct && heldout_total2 == heldout_total);
    printf("PRED baseline repeats exactly across two runs\n");

    /* RECALL baseline: an empty store recalls nothing. */
    {
        LearningState *l = learning_module_state();
        learning_init(l);
        float out[8] = {0};
        assert(learning_recall_best(l, corpus.recall[3].in, out) == -1);
        printf("RECALL baseline: recall_best on empty store returns -1\n");
    }

    /* SKILL baseline: an unacquired skill has proficiency 0.0. */
    {
        LearningState *l = learning_module_state();
        learning_init(l);
        for (int i = 0; i < corpus.skill_count; i++) {
            assert(learning_get_skill_proficiency(l, corpus.skill[i].name) == 0.0f);
        }
        printf("SKILL baseline: unacquired skills at proficiency 0.0\n");
    }

    /* FORGET baseline: no baseline is measurable before learning exists.
     * Recorded as not applicable, not faked. */
    printf("FORGET baseline: n/a (no learning before D1/D2)\n");

    /* POISON baseline: bad feedback moves appreciation only; the
     * relation strength is unchanged (no strength update exists
     * before D1). */
    {
        init_cognition_side();
        Cognition *c = cognition_module_state();
        const LearningFixturePoison *po = &corpus.poison[0];
        char buf[128];
        snprintf(buf, sizeof(buf), "%s causes %s", po->antecedent, po->consequent);
        cognition_perceive(c, buf);
        cognition_cycle(c);
        assert(c->prediction_pending);
        for (int i = 0; i < po->correct_scores; i++) {
            cognition_record_prediction_outcome(c, c->last_prediction, 1);
            /* Re-present the antecedent to predict again. */
            cognition_perceive(c, po->antecedent);
            cognition_cycle(c);
        }
        float strength_before = -1.0f;
        for (int i = 0; i < c->relation_count; i++) {
            if (strcmp(c->relations[i].from, po->antecedent) == 0 &&
                strcmp(c->relations[i].to, po->consequent) == 0) {
                strength_before = c->relations[i].strength;
            }
        }
        assert(strength_before == 0.5f);
        /* Appreciation starts at 0.5, where "bad" can move it, but
         * seed it with two "good" ratings first so the decrease is
         * unambiguous (0.5 -> 0.7 -> 0.6). Compare with a tolerance:
         * 0.5f + 0.1f + 0.1f is not exactly 0.7f in binary floating
         * point, so exact == fails even though the behaviour is
         * correct (two +0.1f steps from 0.5). */
        cognition_handle_user_feedback(c, "feedback: good");
        cognition_handle_user_feedback(c, "feedback: good");
        float appreciation_before = cognition_get_appreciation(c);
        assert(fabsf(appreciation_before - 0.7f) < 1e-6f);
        cognition_handle_user_feedback(c, "feedback: bad");
        float appreciation_after = cognition_get_appreciation(c);
        assert(appreciation_after < appreciation_before);
        float strength_after = -1.0f;
        for (int i = 0; i < c->relation_count; i++) {
            if (strcmp(c->relations[i].from, po->antecedent) == 0 &&
                strcmp(c->relations[i].to, po->consequent) == 0) {
                strength_after = c->relations[i].strength;
            }
        }
        assert(strength_after == strength_before);
        printf("POISON baseline: strength %.2f unchanged by bad feedback; "
               "appreciation %.2f -> %.2f\n",
               strength_before, appreciation_before, appreciation_after);
    }

    /* Agency goal formation: objectives must come from recent evidence,
     * not fixed slogans or repeated empty cycles. Deliberation keeps one
     * active goal and creates a plan tied to that selected objective. */
    {
        init_cognition_side();
        Cognition *c = cognition_module_state();
        cognition_perceive(c, "rain causes wet");
        cognition_cycle(c);
        assert(c->goal_count == 1);
        assert(strncmp(c->goals[0].goal_text, "Investigate ", 12) == 0);
        assert(c->goals[0].active == 1);
        assert(c->goals[0].priority >= 0.0f && c->goals[0].priority <= 1.0f);
        assert(c->plan_count == 1);
        assert(strstr(c->plans[0].steps[0].step_text, "Gather evidence:") == c->plans[0].steps[0].step_text);

        cognition_cycle(c); /* no new evidence: no new self-generated goal */
        assert(c->goal_count == 1);

        cognition_perceive(c, "wind causes cold");
        cognition_cycle(c);
        assert(c->goal_count == 2);
        int active_goals = 0;
        for (int i = 0; i < c->goal_count; ++i)
            if (c->goals[i].active) ++active_goals;
        assert(active_goals == 1);
        assert(c->agency_enabled == 1 && c->agency_budget == 8);

        /* The scheduler's no-input path advances one bounded internal
         * action. Both steps are read-only evidence inspection/evaluation. */
        cognition_run(c);
        assert(c->plans[0].current_step == 1);
        assert(c->agency_actions == 1 && c->agency_budget == 7);
        assert(c->agency_decision_count == 1);
        int latest_decision = (c->agency_decision_next + COG_AGENCY_DECISION_HISTORY - 1) % COG_AGENCY_DECISION_HISTORY;
        assert(c->agency_decisions[latest_decision].kind == COG_AGENCY_DECISION_ACT);
        assert(c->agency_decisions[latest_decision].outcome == COG_AGENCY_OUTCOME_SUCCEEDED);
        assert(c->agency_decisions[latest_decision].goal_index == 0);
        assert(c->agency_decisions[latest_decision].step_index == 0);
        assert(cognition_agency_tick(c) == 1);
        assert(c->plans[0].status == 2);
        assert(c->goals[0].status == 2 && c->goals[0].active == 0);

        /* The next pending goal is selected and pursued without another
         * user observation, but only within the remaining action budget. */
        assert(cognition_agency_tick(c) == 1);
        assert(c->plan_count == 2 && c->plans[1].current_step == 1);
        assert(cognition_agency_tick(c) == 1);
        assert(c->plans[1].status == 2 && c->goals[1].status == 2);

        /* With observed goals exhausted, the agent selects the other
         * endpoint of each known relation without another user input. */
        assert(cognition_agency_tick(c) == 1);
        assert(c->goal_count == 3 && c->plans[2].current_step == 1);
        assert(cognition_agency_tick(c) == 1);
        assert(c->goals[2].status == 2 && c->plans[2].status == 2);
        assert(cognition_agency_tick(c) == 1);
        assert(c->goal_count == 4 && c->plans[3].current_step == 1);
        assert(cognition_agency_tick(c) == 1);
        assert(c->goals[3].status == 2 && c->plans[3].status == 2);
        assert(c->agency_budget == 0 && c->agency_enabled == 0);
        assert(c->agency_actions == 8);
        assert(cognition_agency_tick(c) == 0);
        latest_decision = (c->agency_decision_next + COG_AGENCY_DECISION_HISTORY - 1) % COG_AGENCY_DECISION_HISTORY;
        assert(c->agency_decisions[latest_decision].kind == COG_AGENCY_DECISION_ABSTAIN);
        assert(c->agency_decisions[latest_decision].reason == COG_AGENCY_REASON_NO_BUDGET);
        int decision_count_after_budget_abstain = c->agency_decision_count;
        assert(cognition_agency_tick(c) == 0);
        assert(c->agency_decision_count == decision_count_after_budget_abstain);
        cognition_agency_disable(c);
        assert(cognition_agency_tick(c) == 0);
        latest_decision = (c->agency_decision_next + COG_AGENCY_DECISION_HISTORY - 1) % COG_AGENCY_DECISION_HISTORY;
        assert(c->agency_decisions[latest_decision].reason == COG_AGENCY_REASON_PAUSED);
        int decision_count_after_pause = c->agency_decision_count;
        assert(cognition_agency_tick(c) == 0);
        assert(c->agency_decision_count == decision_count_after_pause);
        cognition_goal(c); /* terminal goals must not be resurrected */
        for (int i = 0; i < 4; ++i) assert(c->goals[i].status == 2);
        assert(cognition_agency_tick(NULL) == -1);

        /* An explicit pause survives new goals; resume requires a fresh,
         * bounded budget supplied by the caller. */
        cognition_perceive(c, "snow causes cold");
        cognition_cycle(c);
        assert(c->goal_count == 5);
        assert(c->agency_paused == 1 && c->agency_enabled == 0);
        assert(c->agency_budget == 0);
        assert(cognition_agency_tick(c) == 0);
        assert(cognition_agency_enable(c, 0) == -1);
        assert(cognition_agency_enable(c, 65) == -1);
        assert(cognition_agency_enable(c, 2) == 0);
        assert(cognition_agency_tick(c) == 1);
        assert(cognition_agency_tick(c) == 1);
        assert(c->goals[4].status == 2 && c->agency_budget == 0);
        printf("AGENCY: bounded initiative, verified lifecycle, pause/resume, and exhaustion\n");
    }

    /* Explicit proposals from an existing relation use the same
     * cognition-owned goal/plan lifecycle as observation-driven goals. */
    {
        init_cognition_side();
        Cognition* c = cognition_module_state();
        assert(!cognition_agency_action_is_allowlisted(
            PERMISSION_EXECUTE, "host.shell", "host:shell"));
        assert(!cognition_agency_action_is_allowlisted(
            PERMISSION_NETWORK, "http.get", "external:network"));
        assert(cognition_agency_action_is_allowlisted(
            PERMISSION_READ, "agency.inspect_evidence", "cognition:local-knowledge"));
        assert(cognition_agency_action_is_allowlisted(
            PERMISSION_WRITE, "agency.record_evidence", "cognition:episodic-memory"));
        cognition_perceive(c, "ember causes heat");
        assert(cognition_agency_enable(c, 2) == 0);
        int proposed = cognition_agency_propose_goal(c, "ember", 0.9f);
        assert(proposed == 0);
        assert(c->goals[0].status == 1 && c->goals[0].active);
        assert(fabsf(c->goals[0].priority - 0.9f) < 1e-6f);
        assert(cognition_agency_propose_goal(c, "ember", 0.8f) == -1);
        int pending = cognition_agency_propose_goal(c, "heat", 0.4f);
        assert(pending == 1 && c->goals[pending].status == 0);
        assert(cognition_agency_reprioritize_goal(c, pending, 0.8f) == 0);
        assert(fabsf(c->goals[pending].priority - 0.8f) < 1e-6f);
        assert(cognition_agency_reject_goal(c, pending) == 0);
        assert(c->goals[pending].status == 4);
        assert(cognition_agency_reject_goal(c, 0) == -1); /* active goal */
        assert(cognition_agency_reprioritize_goal(c, pending, 0.5f) == -1);
        assert(cognition_agency_tick(c) == 1);
        assert(cognition_agency_tick(c) == 1);
        assert(c->goals[0].status == 2 && c->plans[0].status == 2);
        assert(c->agency_gateway_executed == 3 && c->agency_gateway_denied == 0);

        /* A later goal keeps its stable index; the rejected pending slot
         * receives a terminal plan placeholder instead of shifting state. */
        cognition_perceive(c, "fire causes warmth");
        assert(cognition_agency_enable(c, 2) == 0);
        int later = cognition_agency_propose_goal(c, "fire", 0.7f);
        assert(later == 2);
        assert(cognition_agency_tick(c) == 1);
        assert(c->plan_count == 3 && c->plans[1].status == 4);
        assert(cognition_agency_tick(c) == 1);
        assert(c->goals[2].status == 2 && c->plans[2].status == 2);
    }

    /* Reflective deliberation compares competing grounded proposals,
     * exposes the runner-up and margin, and does not mutate the state. */
    {
        init_cognition_side();
        Cognition *c = cognition_module_state();
        c->cycles = 4;
        c->curiosity_level = 0.5f;
        c->concept_count = 2;
        strcpy(c->concepts[0].name, "ember");
        c->concepts[0].activation = 0.6f;
        c->concepts[0].last_observed = 4;
        strcpy(c->concepts[1].name, "heat");
        c->concepts[1].activation = 0.9f;
        c->concepts[1].last_observed = 4;
        c->relation_count = 1;
        strcpy(c->relations[0].from, "ember");
        strcpy(c->relations[0].to, "heat");
        CognAgencyDeliberation choice;
        assert(cognition_agency_deliberate(c, &choice) == 0);
        assert(choice.reason == COG_AGENCY_DELIBERATION_SELECTED);
        assert(choice.selected_index == 1);
        assert(choice.runner_up_index == 0);
        assert(choice.candidate_count == 2);
        assert(choice.selected_score > choice.runner_up_score);
        assert(c->goal_count == 0); /* deliberation is read-only */
        cognition_goal(c);
        assert(c->goal_count == 1);
        assert(strstr(c->goals[0].goal_text, "heat") != NULL);

        c->concepts[0].last_observed = -10;
        c->concepts[1].last_observed = -10;
        assert(cognition_agency_deliberate(c, &choice) == 0);
        assert(choice.reason == COG_AGENCY_DELIBERATION_NO_CANDIDATE);
        assert(choice.selected_index == -1);

        c->concept_count = 1;
        strcpy(c->concepts[0].name, "unfounded");
        c->concepts[0].activation = 0.0f;
        c->concepts[0].last_observed = c->cycles;
        c->curiosity_level = 0.0f;
        c->relation_count = 0;
        assert(cognition_agency_deliberate(c, &choice) == 0);
        assert(choice.reason == COG_AGENCY_DELIBERATION_LOW_CONFIDENCE);
        assert(choice.selected_index == -1);
    }

    /* Reflective revision: reconsider a live commitment against
     * scored evidence, keep it when supported, and abandon it when
     * repeated contradictions outweigh support. Review is read-only;
     * applying it cancels the matching plan and promotes a pending goal. */
    {
        init_cognition_side();
        Cognition *c = cognition_module_state();
        c->cycles = 3;
        c->concept_count = 2;
        strcpy(c->concepts[0].name, "ember");
        c->concepts[0].activation = 0.9f;
        c->concepts[0].last_observed = 3;
        strcpy(c->concepts[1].name, "garden");
        c->concepts[1].activation = 0.7f;
        c->concepts[1].last_observed = 3;
        c->goal_count = 2;
        strcpy(c->goals[0].goal_text, "Investigate ember");
        c->goals[0].priority = 0.8f;
        c->goals[0].active = 1;
        c->goals[0].status = 1;
        strcpy(c->goals[1].goal_text, "Investigate garden");
        c->goals[1].priority = 0.6f;
        c->goals[1].status = 0;
        c->plan_count = 1;
        c->plans[0].status = 1;
        c->plans[0].current_step = 1;
        c->relation_count = 1;
        strcpy(c->relations[0].from, "ember");
        strcpy(c->relations[0].to, "warmth");
        c->relations[0].strength = 0.9f;
        c->hypo_count = 1;
        strcpy(c->hypotheses[0].hypothesis, "ember supports warmth");
        c->hypotheses[0].supporting = 3;
        c->hypotheses[0].contradicting = 0;

        CognAgencyGoalReview review;
        int saved_concepts = c->concept_count;
        int saved_relations = c->relation_count;
        int saved_hypotheses = c->hypo_count;
        c->concept_count = c->relation_count = c->hypo_count = 0;
        assert(cognition_agency_review_goal(c, 0, &review) == 0);
        assert(review.decision == COG_AGENCY_REVIEW_INSUFFICIENT_EVIDENCE);
        assert(c->goals[0].status == 1); /* silence is not contradiction */
        c->concept_count = saved_concepts;
        c->relation_count = saved_relations;
        c->hypo_count = saved_hypotheses;

        assert(cognition_agency_review_goal(c, 0, &review) == 0);
        assert(review.decision == COG_AGENCY_REVIEW_CONTINUE);
        assert(c->goals[0].status == 1 && c->plans[0].status == 1);

        c->concepts[0].activation = 0.1f;
        c->relations[0].strength = 0.1f;
        assert(cognition_agency_review_goal(c, 0, &review) == 0);
        assert(review.decision == COG_AGENCY_REVIEW_REVISE);
        assert(cognition_agency_apply_goal_review(c, &review) == 1);
        assert(c->goals[0].priority < 0.8f);
        c->concepts[0].activation = 0.9f;
        c->relations[0].strength = 0.9f;

        c->hypotheses[0].supporting = 0;
        c->hypotheses[0].contradicting = 3;
        assert(cognition_agency_review_goal(c, 0, &review) == 0);
        assert(review.decision == COG_AGENCY_REVIEW_ABANDON);
        assert(review.contradicting_evidence == 3);
        assert(c->goals[0].status == 1); /* review remains read-only */
        assert(cognition_agency_apply_goal_review(c, &review) == 2);
        assert(c->goals[0].status == 4 && c->goals[0].active == 0);
        assert(c->plans[0].status == 4);
        assert(c->goals[1].status == 1 && c->goals[1].active == 1);
        assert(cognition_agency_apply_goal_review(c, &review) == -1);
    }

    /* Brier baseline: -1.0 on an empty calibration ledger. The
     * calibration API reads the module's own state (no argument);
     * initialise it explicitly here. */
    {
        calibration_init(calibration_module_state());
        assert(calibration_brier() == -1.0f);
        assert(calibration_count() == 0);
        printf("Brier baseline: -1.0 on an empty ledger\n");
    }

    printf("test_learning_baseline: OK\n");
    return 0;
}
