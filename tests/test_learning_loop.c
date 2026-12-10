/* test_learning_loop.c -- Milestone D, D1: the terminal prediction loop.
 *
 * Drives the outcome router (cognition_process_outcome) directly and
 * asserts the DQ3 credit-assignment rules: strength ±0.05 clamped
 * [0,1], the 0.1 eligibility floor, double-scoring refusal, orphan
 * and expiry handling, exactly one calibration record per scored
 * outcome, no change without scored outcomes, inferred relations
 * never updated, the typed load event replacing the working-memory
 * penalty, and the corpus acceptance (held-out round-1 accuracy 0.5,
 * round-2 accuracy 1.0).
 *
 * The router is deterministic (no rand()); the only nondeterminism
 * in this file is the working-memory rehearsal draw, which is
 * avoided by testing the load event on an empty working memory
 * (chunk_count == 0 short-circuits the rehearsal branch).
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
#include "learning_bridge.h"
#include "memory.h"
#include "metacognition.h"
#include "module.h"
#include "semantic_web.h"
#include "working_memory.h"
#include "tests/learning_fixture.h"

static void init_all(void)
{
    cognition_init(cognition_module_state());
    attention_init(attention_module_state());
    working_memory_init(working_memory_module_state());
    episodic_memory_init(episodic_memory_module_state());
    event_bus_init(event_bus_module_state());
    memory_init(memory_module_state());
    counter_factual_init(counter_factual_module_state());
    curiosity_init(curiosity_get());
    learning_init(learning_module_state());
    metacognition_init(metacognition_module_state());
    /* Keep repeated cognitive-cycle tests independent of wall-clock speed.
     * The dedicated expiry case below restores the production timeout. */
    metacognition_module_state()->prediction_timeout_ms = 86400000;
    calibration_init(calibration_module_state());
}

/* Teach "A causes B" (one perceive+cycle) and return the relation's
 * strength, or -1 when the relation is absent. */
static float relation_strength(Cognition *c, const char *from, const char *to)
{
    for (int i = 0; i < c->relation_count; i++) {
        if (strcmp(c->relations[i].from, from) == 0 &&
            strcmp(c->relations[i].to, to) == 0) {
            return c->relations[i].strength;
        }
    }
    return -1.0f;
}

static const char *relation_type(Cognition *c, const char *from, const char *to)
{
    for (int i = 0; i < c->relation_count; i++) {
        if (strcmp(c->relations[i].from, from) == 0 &&
            strcmp(c->relations[i].to, to) == 0) {
            return c->relations[i].type;
        }
    }
    return NULL;
}

static void teach(Cognition *c, const char *from, const char *to)
{
    char buf[128];
    snprintf(buf, sizeof(buf), "%s causes %s", from, to);
    cognition_perceive(c, buf);
    cognition_cycle(c);
}

/* Present an input through the terminal loop order (perceive,
 * router, cycle), mirroring main.c's REPL fall-through. Returns the
 * router's result. */
static int feed(Cognition *c, const char *input)
{
    cognition_perceive(c, input);
    int r = cognition_process_outcome(c, input);
    cognition_cycle(c);
    return r;
}

int main(void)
{
    Cognition *c = cognition_module_state();
    LearningState *l = learning_module_state();
    MetacognitionState *m = metacognition_module_state();

    /* --- A: scored-correct raises strength by exactly 0.05;
     * scored-wrong lowers it by exactly 0.05. --- */
    {
        init_all();
        teach(c, "rain", "wet");
        assert(c->prediction_pending);
        assert(relation_strength(c, "rain", "wet") == 0.5f);
        assert(feed(c, "wet") == 1);
        assert(relation_strength(c, "rain", "wet") == 0.55f);
        assert(c->predictions_scored == 1 && c->predictions_correct == 1);
        /* Score the same relation wrong: re-present the antecedent
         * to predict again, then negate the consequent. */
        assert(feed(c, "rain") == 0);
        assert(c->prediction_pending);
        assert(feed(c, "not wet") == 1);
        assert(relation_strength(c, "rain", "wet") == 0.5f);
        assert(c->predictions_scored == 2 && c->predictions_correct == 1);
        printf("A: strength moves exactly +-0.05 per scored outcome\n");
    }

    /* --- B: bounds hold at 0.05 and 1.0. The 0.1 floor bounds the
     * lower end through scoring: eight scored wrong outcomes drive
     * the strength from 0.5 to 0.09999996... in binary float — below
     * the floor — so a ninth prediction is never created and a
     * ninth wrong cannot be scored. The decimal story (nine wrongs
     * -> 0.05) does not survive float accumulation; what the floor
     * guarantees is that scoring stops at the floor, and the
     * strength therefore never reaches 0.0 through the router; the
     * [0,1] clamp's lower bound is defensive only. --- */
    {
        init_all();
        teach(c, "rain", "wet");
        for (int i = 0; i < 8; i++) {
            assert(feed(c, "rain") == 0);
            assert(c->prediction_pending);
            assert(feed(c, "not wet") == 1);
        }
        assert(relation_strength(c, "rain", "wet") < 0.1f);
        assert(relation_strength(c, "rain", "wet") > 0.0f);
        /* Below the floor: no new prediction is created. */
        cognition_perceive(c, "rain");
        cognition_cycle(c);
        assert(!c->prediction_pending);
        init_all();
        teach(c, "rain", "wet");
        for (int i = 0; i < 10; i++) {
            assert(feed(c, "rain") == 0);
            assert(feed(c, "wet") == 1);
        }
        assert(relation_strength(c, "rain", "wet") == 1.0f);
        assert(feed(c, "rain") == 0);
        assert(feed(c, "wet") == 1);
        assert(relation_strength(c, "rain", "wet") == 1.0f);
        printf("B: strength clamps at 1.0; the floor stops prediction below 0.1\n");
    }

    /* --- C: double-scoring is a no-op. --- */
    {
        init_all();
        teach(c, "rain", "wet");
        assert(feed(c, "wet") == 1);
        assert(c->predictions_scored == 1);
        /* The pending prediction is gone; a second scoring of the
         * same input finds no pending prediction and changes
         * nothing. */
        assert(cognition_process_outcome(c, "wet") == 0);
        assert(c->predictions_scored == 1);
        assert(relation_strength(c, "rain", "wet") == 0.55f);
        /* Direct double-score through record_prediction_outcome is
         * also refused (it requires a pending prediction). */
        cognition_record_prediction_outcome(c, c->last_prediction, 1);
        assert(c->predictions_scored == 1);
        printf("C: double-scoring is a no-op\n");
    }

    /* --- D: feedback with no pending prediction is an orphan:
     * counted, not recorded; no state change except appreciation. --- */
    {
        init_all();
        long orphans_before = m->orphan_outcomes;
        long scored_before = c->predictions_scored;
        float appreciation_before = cognition_get_appreciation(c);
        /* Mirror the REPL: appreciation first, then the router. */
        cognition_handle_user_feedback(c, "feedback: good");
        assert(cognition_process_outcome(c, "feedback: good") == 0);
        assert(m->orphan_outcomes == orphans_before + 1);
        assert(c->predictions_scored == scored_before);
        assert(calibration_count() == 0);
        assert(cognition_get_appreciation(c) > appreciation_before);
        assert(l->exp_count == 0);
        printf("D: feedback with no pending prediction is an orphan\n");
    }

    /* --- E: timeout expiry is not scored, and the pending slot is
     * freed (a later presentation predicts again). --- */
    {
        init_all();
        teach(c, "rain", "wet");
        assert(c->prediction_pending);
        m->prediction_timeout_ms = 60000;
        /* Age the single open entry past the 60 s timeout. */
        int found = 0;
        for (int i = 0; i < METACOGNITION_MAX_OPEN; i++) {
            if (m->open[i].active) {
                m->open[i].opened_ms = clock_now_ms() - 100000;
                found++;
            }
        }
        assert(found == 1);
        long expired_before = m->expired_predictions;
        long orphans_before = m->orphan_outcomes;
        metacognition_run(m);
        assert(m->expired_predictions == expired_before + 1);
        assert(c->predictions_scored == 0);
        /* Present the consequent: the router must NOT score the
         * expired prediction, but must free the pending slot. */
        assert(cognition_process_outcome(c, "wet") == 0);
        assert(!c->prediction_pending);
        assert(c->predictions_scored == 0);
        assert(m->orphan_outcomes == orphans_before + 1);
        assert(relation_strength(c, "rain", "wet") == 0.5f);
        /* The freed slot predicts again on the next presentation. */
        assert(feed(c, "rain") == 0);
        assert(c->prediction_pending);
        printf("E: expired predictions are not scored; the slot is freed\n");
    }

    /* --- F: cycles with no scored outcomes leave every §4.6
     * structure unchanged. --- */
    {
        init_all();
        teach(c, "rain", "wet");
        /* Score one outcome so there is state to preserve, then run
         * 20 cycles on neutral inputs (no outcomes). */
        assert(feed(c, "wet") == 1);
        float strength = relation_strength(c, "rain", "wet");
        int exp_count = l->exp_count;
        int scored = c->predictions_scored;
        int correct = c->predictions_correct;
        long cal = calibration_count();
        int skill_count = l->skill_count;
        float lr = l->learning_rate;
        for (int i = 0; i < 20; i++) {
            char buf[32];
            snprintf(buf, sizeof(buf), "neutral input %d", i);
            cognition_perceive(c, buf);
            cognition_cycle(c);
        }
        assert(relation_strength(c, "rain", "wet") == strength);
        assert(l->exp_count == exp_count);
        assert(c->predictions_scored == scored);
        assert(c->predictions_correct == correct);
        assert(calibration_count() == cal);
        assert(l->skill_count == skill_count);
        assert(l->learning_rate == lr);
        printf("F: unscored cycles leave the learning structures unchanged\n");
    }

    /* --- G: inferred relations are never updated by scoring. --- */
    {
        init_all();
        teach(c, "rain", "wet");
        teach(c, "wet", "damp");
        /* The second cycle runs reason (even cycles) and infers
         * rain -> damp as type "inferred". */
        assert(relation_strength(c, "rain", "damp") == 0.225f);
        assert(strcmp(relation_type(c, "rain", "damp"), "inferred") == 0);
        /* Score the causal rain -> wet prediction correct. */
        assert(feed(c, "wet") == 1);
        assert(relation_strength(c, "rain", "wet") == 0.55f);
        assert(relation_strength(c, "rain", "damp") == 0.225f);
        printf("G: inferred relations are never updated by scoring\n");
    }

    /* --- H: exactly one calibration record per scored outcome. --- */
    {
        init_all();
        teach(c, "rain", "wet");
        assert(feed(c, "wet") == 1);
        assert(calibration_count() == 1);
        assert(feed(c, "rain") == 0);
        assert(feed(c, "not wet") == 1);
        assert(calibration_count() == 2);
        assert(feed(c, "rain") == 0);
        assert(feed(c, "wet") == 1);
        assert(calibration_count() == 3);
        /* The Brier score over the three scored outcomes, whose
         * confidences are the strengths at prediction creation
         * (0.5 correct, 0.55 wrong, 0.5 correct):
         * ((0.5-1)^2 + (0.55-0)^2 + (0.5-1)^2)/3 = 0.2675. */
        float brier = calibration_brier();
        assert(fabsf(brier - 0.2675f) < 0.01f);
        printf("H: exactly one calibration record per scored outcome (n=3, brier=%.3f)\n",
               (double)brier);
    }

    /* --- I: the floor — a relation driven below 0.1 stops
     * predicting. Eight wrong outcomes take it just below the
     * floor (0.09999996... in binary float), the lowest strength
     * reachable through scoring. --- */
    {
        init_all();
        teach(c, "rain", "wet");
        for (int i = 0; i < 8; i++) {
            assert(feed(c, "rain") == 0);
            assert(feed(c, "not wet") == 1);
        }
        assert(relation_strength(c, "rain", "wet") < 0.1f);
        assert(relation_strength(c, "rain", "wet") > 0.0f);
        cognition_perceive(c, "rain");
        cognition_cycle(c);
        assert(!c->prediction_pending);
        printf("I: a relation below 0.1 stops predicting (floor)\n");
    }

    /* --- J: the typed load event replaces the working-memory
     * penalty. --- */
    {
        WorkingMemory *wm = working_memory_module_state();
        EventBusState *bus = event_bus_module_state();
        working_memory_init(wm);
        event_bus_init(bus);
        assert(event_bus_count(bus) == 0);
        wm->central_executive_load = 90;
        working_memory_run(wm);
        assert(event_bus_count(bus) == 1);
        const EventBusEvent *ev = event_bus_latest(bus);
        assert(ev && ev->type == EVENT_BUS_LOAD_HIGH);
        assert(strcmp(ev->payload, "load=90") == 0);
        assert(strcmp(ev->source, "working_memory") == 0);
        /* Below the threshold, no event is published. */
        working_memory_init(wm);
        event_bus_init(bus);
        wm->central_executive_load = 80;
        working_memory_run(wm);
        assert(event_bus_count(bus) == 0);
        printf("J: load excursions publish EVENT_BUS_LOAD_HIGH (no penalty)\n");
    }

    /* --- K: corpus acceptance. Round 1 held-out accuracy 0.5,
     * round 2 held-out accuracy 1.0. --- */
    {
        LearningFixtureCorpus corpus;
        assert(learning_fixture_load("tests/fixtures/learning_corpus.dat", &corpus) == 0);
        init_all();
        /* Round 1: teach each heldout case, score the first
         * prediction. Straightforward cases score correct (present
         * the expected consequent); competing cases score incorrect
         * (present "not <first>"). */
        int scored_before = c->predictions_scored;
        int correct_before = c->predictions_correct;
        for (int i = 0; i < corpus.pred_count; i++) {
            const LearningFixturePred *pr = &corpus.pred[i];
            if (pr->split != 1) continue;
            teach(c, pr->antecedent, pr->first);
            if (pr->second[0]) teach(c, pr->antecedent, pr->second);
            assert(c->prediction_pending);
            if (pr->second[0]) {
                char neg[32];
                snprintf(neg, sizeof(neg), "not %s", pr->first);
                assert(feed(c, neg) == 1);
            } else {
                assert(feed(c, pr->expected) == 1);
            }
        }
        int round1_scored = c->predictions_scored - scored_before;
        int round1_correct = c->predictions_correct - correct_before;
        assert(round1_scored == 20 && round1_correct == 10);
        printf("K round 1: held-out accuracy %d/%d\n", round1_correct, round1_scored);
        /* Round 2: re-present each antecedent (a new prediction is
         * created: competing cases now predict the second
         * consequent, whose strength 0.5 exceeds the first's 0.45),
         * then score it correct by presenting the expected
         * consequent. */
        scored_before = c->predictions_scored;
        correct_before = c->predictions_correct;
        for (int i = 0; i < corpus.pred_count; i++) {
            const LearningFixturePred *pr = &corpus.pred[i];
            if (pr->split != 1) continue;
            assert(feed(c, pr->antecedent) == 0);
            assert(c->prediction_pending);
            assert(feed(c, pr->expected) == 1);
        }
        int round2_scored = c->predictions_scored - scored_before;
        int round2_correct = c->predictions_correct - correct_before;
        assert(round2_scored == 20 && round2_correct == 20);
        printf("K round 2: held-out accuracy %d/%d\n", round2_correct, round2_scored);
    }

    printf("test_learning_loop: OK\n");
    return 0;
}
