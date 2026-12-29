/* test_learning_store.c -- Milestone D, D2: the learning store.
 *
 * Covers the bounded supervised pattern trainer (sigmoid update;
 * synthetic two-cluster convergence + corpus-path bounded training),
 * the scored-outcome encoder contract, learning_adapt_rate, the
 * learning.dat v1 round-trip (including corruption and missing-file
 * behaviour), lowest-reward-first eviction, invalid-input rejection,
 * and the skill rules: a skill grows only via scored successes
 * (learning_record_scored_practice) and decays 0.01 per learning_run
 * tick when unpracticed, floored at 0.1; bare practice
 * (learning_practice_skill) records only and never grows proficiency
 * (merged #125 rule, pinned here as well as in
 * test_learning_control).
 *
 * The router is the only producer of encoded experiences, so the
 * corpus-path section drives it (teach + score per train case) and
 * trains on the experiences it logged.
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
#include "learning_persistence.h"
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
    calibration_init(calibration_module_state());
}

static void teach(Cognition *c, const char *from, const char *to)
{
    char buf[128];
    snprintf(buf, sizeof(buf), "%s causes %s", from, to);
    cognition_perceive(c, buf);
    cognition_cycle(c);
}

/* Present an input through the terminal loop order (perceive,
 * router, cycle), mirroring main.c's REPL fall-through. */
static int feed(Cognition *c, const char *input)
{
    cognition_perceive(c, input);
    int r = cognition_process_outcome(c, input);
    cognition_cycle(c);
    return r;
}

static int bounded(const LearningPattern *p)
{
    for (int i = 0; i < 8; i++) {
        if (p->weights[i] < -1.0f || p->weights[i] > 1.0f) return 0;
    }
    return p->bias >= -1.0f && p->bias <= 1.0f;
}

int main(void)
{
    LearningState *l = learning_module_state();

    /* --- A: the bounded supervised pattern trainer converges on
     * synthetic two-cluster data (pattern 0 = "input[0] is 1"). The
     * trainer is main's sigmoid update (target + learning rate);
     * 10 epochs at lr 0.1 give in-sample accuracy 0.95. --- */
    {
        learning_init(l);
        float zero[8] = {0};
        int p0 = learning_add_pattern(l, zero, 0.0f);
        assert(p0 == 0);
        float pos[8] = {1, 0, 0, 0, 0, 0, 0, 0};
        float neg[8] = {0, 1, 0, 0, 0, 0, 0, 0};
        for (int epoch = 0; epoch < 10; epoch++) {
            assert(learning_train_pattern(l, 0, pos, 1.0f, 0.1f) == 0);
            assert(learning_train_pattern(l, 0, neg, 0.0f, 0.1f) == 0);
        }
        LearningPattern *p = &l->patterns[0];
        assert(p->sample_count == 20);
        assert(p->accuracy > 0.85f);
        assert(learning_recognize_pattern(l, pos) == 0);
        assert(learning_recognize_pattern(l, neg) == -1);
        assert(bounded(p));
        printf("A: supervised trainer converges (accuracy %.2f, weights bounded)\n",
               (double)p->accuracy);
    }

    /* --- B: corpus-path training runs with bounded weights only.
     * The corpus encodings are weakly separated (they differ mostly
     * in the scored fraction, accuracy, and cycle count), so no
     * accuracy claim is made here; convergence is asserted on the
     * synthetic data in A, where the labels are exact. --- */
    {
        LearningFixtureCorpus corpus;
        assert(learning_fixture_load("tests/fixtures/learning_corpus.dat", &corpus) == 0);
        init_all();
        Cognition *c = cognition_module_state();
        float zero[8] = {0};
        assert(learning_add_pattern(l, zero, 0.0f) == 0);
        int trained = 0;
        for (int i = 0; i < corpus.pred_count; i++) {
            const LearningFixturePred *pr = &corpus.pred[i];
            if (pr->split != 0) continue;
            int exp_before = l->exp_count;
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
            /* The router logged exactly one experience for this
             * scored outcome; train pattern 0 on it with the
             * case-kind label (straightforward 1, competing 0). */
            assert(l->exp_count == exp_before + 1);
            int expected = pr->second[0] ? 0 : 1;
            assert(learning_train_pattern(l, 0, l->experiences[l->exp_count - 1].input, (float)expected, 0.1f) == 0);
            trained++;
        }
        assert(trained == 20);
        assert(l->patterns[0].sample_count == 20);
        assert(bounded(&l->patterns[0]));
        printf("B: corpus-path training runs (20 train cases, weights bounded)\n");
    }

    /* --- C: learning_recall_best returns the highest-reward
     * experience. --- */
    {
        learning_init(l);
        float in[8] = {0}, out[4] = {0};
        assert(learning_recall_best(l, in, out) == -1);
        float in1[8] = {0.3f, 0, 0, 0, 0, 0, 0, 0};
        float out1[4] = {0, 0, 0, 0};
        float in2[8] = {0.9f, 0, 0, 0, 0, 0, 0, 0};
        float out2[4] = {1, 0, 0, 0};
        float in3[8] = {0.6f, 0, 0, 0, 0, 0, 0, 0};
        float out3[4] = {0, 1, 0, 0};
        assert(learning_add_experience(l, in1, out1, 0.3f) == 0);
        assert(learning_add_experience(l, in2, out2, 0.9f) == 0);
        assert(learning_add_experience(l, in3, out3, 0.6f) == 0);
        float got_in[8] = {0}, got_out[4] = {0};
        assert(learning_recall_best(l, got_in, got_out) == 0);
        assert(got_in[0] == 0.9f && got_out[0] == 1.0f);
        printf("C: recall_best returns the highest-reward experience\n");
    }

    /* --- D: skills grow only via scored successes. --- */
    {
        /* D1: one scored-correct outcome, driven through the router,
         * practices the consequent's skill once. */
        init_all();
        Cognition *c = cognition_module_state();
        teach(c, "rain", "wet");
        assert(feed(c, "wet") == 1);
        /* The router adapts 0.10 -> 0.12 before step 9 records this
         * success, so proficiency is 0.10 + 0.12 * 0.90 = 0.208. */
        assert(fabsf(learning_get_skill_proficiency(l, "wet") - 0.208f) < 0.001f);
        assert(fabsf(l->learning_rate - 0.12f) < 1e-6f);
        assert(!l->skills[0].learned);
        printf("D1: scored success uses the adapted learning rate (0.208)\n");

        /* D2: 20 unscored learning_run ticks move nothing; 15
         * scored successes cross 0.8. Bare practice in between
         * records only (merged #125 rule) and does not grow it. */
        learning_init(l);
        assert(learning_acquire_skill(l, "cold") == 0);
        for (int i = 0; i < 20; i++) learning_run(l);
        assert(learning_get_skill_proficiency(l, "cold") == 0.1f);
        assert(!l->skills[0].learned);
        for (int i = 0; i < 3; i++) {
            assert(learning_practice_skill(l, "cold") == 0);
        }
        assert(learning_get_skill_proficiency(l, "cold") == 0.1f);
        for (int i = 0; i < 15; i++) {
            assert(learning_record_scored_practice(l, "cold") == 0);
        }
        assert(learning_get_skill_proficiency(l, "cold") > 0.8f);
        assert(l->skills[0].learned);
        printf("D2: unscored ticks move nothing; bare practice records only; 15 scored successes cross 0.8\n");
    }

    /* --- E: the learned state survives a restart (learning.dat
     * v1 round-trip), and a corrupt file fails without touching
     * the live state. --- */
    {
        learning_init(l);
        curiosity_state *cs = curiosity_get();
        curiosity_init(cs);
        MetacognitionState *m = metacognition_module_state();
        metacognition_init(m);

        float in[8] = {0.1f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f, 0.7f, 0.8f};
        float out[4] = {1, 0, 0, 0};
        assert(learning_add_experience(l, in, out, 0.9f) == 0);
        float w[8] = {0.1f, -0.2f, 0, 0, 0, 0, 0, 0};
        assert(learning_add_pattern(l, w, 0.2f) == 0);
        assert(learning_acquire_skill(l, "wet") == 0);
        for (int i = 0; i < 5; i++) {
            assert(learning_record_scored_practice(l, "wet") == 0);
        }
        l->run_ticks = 7;
        curiosity_update_reward(cs, "rain", 0.7f);
        cs->drive_level = 0.6f;
        cs->questions_asked = 3;
        cs->knowledge_gained = 2;
        metacognition_observe_prediction(1, 0.5f, "cognition");
        metacognition_observe_outcome(1, 1);
        metacognition_observe_outcome(999, 1); /* orphan */
        assert(m->predictions_observed == 1 && m->outcomes_observed == 1);
        assert(m->orphan_outcomes == 1 && m->expired_predictions == 0);

        assert(learning_save(l, cs, m, "learning.dat") == 0);

        /* A checksum does not make malformed model values trustworthy. */
        LearningState invalid_state = *l;
        invalid_state.learning_rate = NAN;
        assert(learning_save(&invalid_state, cs, m, "learning-invalid.dat") == -1);
        invalid_state = *l;
        invalid_state.patterns[0].weights[0] = INFINITY;
        assert(learning_save(&invalid_state, cs, m, "learning-invalid.dat") == -1);
        invalid_state = *l;
        invalid_state.patterns[0].active = false;
        assert(learning_save(&invalid_state, cs, m, "learning-forgotten.dat") == 0);
        remove("learning-forgotten.dat");
        curiosity_state invalid_curiosity = *cs;
        invalid_curiosity.drive_level = NAN;
        assert(learning_save(l, &invalid_curiosity, m, "learning-invalid.dat") == -1);
        MetacognitionState invalid_meta = *m;
        invalid_meta.outcomes_observed = invalid_meta.predictions_observed + 1;
        assert(learning_save(l, cs, &invalid_meta, "learning-invalid.dat") == -1);

        /* Fresh state, then load. */
        learning_init(l);
        curiosity_init(cs);
        metacognition_init(m);
        assert(learning_load(l, cs, m, "learning.dat") == 0);
        assert(l->exp_count == 1);
        assert(l->experiences[0].input[0] == 0.1f);
        assert(l->experiences[0].reward == 0.9f);
        assert(l->pattern_count == 1);
        assert(l->patterns[0].weights[0] == 0.1f);
        assert(l->patterns[0].weights[1] == -0.2f);
        assert(l->patterns[0].bias == 0.2f);
        assert(l->skill_count == 1);
        assert(fabsf(learning_get_skill_proficiency(l, "wet") - 0.468559f) < 0.001f);
        assert(l->run_ticks == 7);
        assert(cs->known_count == 1);
        assert(strcmp(cs->known[0].word, "rain") == 0);
        assert(cs->known[0].total_reward == 0.7f);
        assert(cs->drive_level == 0.6f);
        assert(cs->questions_asked == 3 && cs->knowledge_gained == 2);
        assert(m->predictions_observed == 1 && m->outcomes_observed == 1);
        assert(m->orphan_outcomes == 1 && m->expired_predictions == 0);
        printf("E: learning.dat round-trip preserves state\n");

        /* Corrupt one payload byte: the checksum must catch it and
         * the live state must be untouched. */
        FILE *f = fopen("learning.dat", "r+b");
        assert(f != NULL);
        assert(fseek(f, 30, SEEK_SET) == 0);
        int byte = fgetc(f);
        assert(byte != EOF);
        assert(fseek(f, 30, SEEK_SET) == 0);
        assert(fputc(byte ^ 0xff, f) != EOF);
        assert(fclose(f) == 0);
        assert(learning_load(l, cs, m, "learning.dat") == -1);
        assert(l->exp_count == 1);
        assert(fabsf(learning_get_skill_proficiency(l, "wet") - 0.468559f) < 0.001f);
        assert(m->predictions_observed == 1);
        printf("E: a corrupt learning.dat fails the load, live state untouched\n");

        assert(learning_load(l, cs, m, "no_such_learning.dat") == -1);
        remove("learning.dat");
    }

    /* --- F: eviction prefers unsuccessful experiences. --- */
    {
        learning_init(l);
        float in[8] = {0}, out[4] = {0};
        for (int i = 0; i < MAX_EXPERIENCES; i++) {
            in[0] = (float)i;
            assert(learning_add_experience(l, in, out, i < 32 ? 0.9f : 0.1f) == 0);
        }
        assert(l->exp_count == MAX_EXPERIENCES);
        in[0] = 100.0f;
        assert(learning_add_experience(l, in, out, 0.5f) == 0);
        assert(l->exp_count == MAX_EXPERIENCES);
        int successful = 0, unsuccessful = 0, has_new = 0, has_evicted = 0;
        for (int i = 0; i < l->exp_count; i++) {
            if (l->experiences[i].reward == 0.9f) successful++;
            if (l->experiences[i].reward == 0.1f) unsuccessful++;
            if (l->experiences[i].input[0] == 100.0f) has_new++;
            if (l->experiences[i].input[0] == 32.0f) has_evicted++;
        }
        assert(successful == 32);
        assert(unsuccessful == 31);
        assert(has_new == 1);
        assert(has_evicted == 0);
        printf("F: eviction takes the lowest-reward experience (slot 32), never a successful one\n");
    }

    /* --- G: invalid inputs are rejected with no state change. --- */
    {
        learning_init(l);
        float zero[8] = {0};
        assert(learning_add_pattern(l, zero, 0.0f) == 0);
        float nan_in[8] = {0};
        nan_in[0] = nanf("");
        float big_in[8] = {0};
        big_in[0] = 1.5f;
        float good_in[8] = {1, 0, 0, 0, 0, 0, 0, 0};
        int samples_before = l->patterns[0].sample_count;
        float rate_before = l->learning_rate;
        assert(learning_train_pattern(l, 0, nan_in, 1.0f, 0.1f) == -1);
        assert(learning_train_pattern(l, 0, big_in, 1.0f, 0.1f) == -1);
        assert(learning_train_pattern(l, 0, good_in, 2.0f, 0.1f) == -1);
        assert(learning_train_pattern(l, 99, good_in, 1.0f, 0.1f) == -1);
        assert(learning_train_pattern(l, -1, good_in, 1.0f, 0.1f) == -1);
        assert(learning_train_pattern(NULL, 0, good_in, 1.0f, 0.1f) == -1);
        assert(learning_adapt_rate(l, nanf("")) == -1);
        assert(learning_adapt_rate(l, 1.5f) == -1);
        assert(learning_adapt_rate(l, -0.1f) == -1);
        assert(learning_adapt_rate(NULL, 0.5f) == -1);
        assert(l->patterns[0].sample_count == samples_before);
        assert(l->learning_rate == rate_before);
        Cognition *c = cognition_module_state();
        cognition_init(c);
        float ein[8], eout[4];
        assert(learning_encode_scored_outcome(NULL, "rain", "wet", 0.5f, 0.55f, true, ein, eout) == -1);
        assert(learning_encode_scored_outcome(c, "rain", "wet", 1.5f, 0.55f, true, ein, eout) == -1);
        assert(learning_encode_scored_outcome(c, "rain", "wet", 0.5f, 0.55f, true, NULL, eout) == -1);
        printf("G: invalid trainer/encoder/rate inputs are rejected with no state change\n");
    }

    /* --- H: skill decay floors at 0.1 and clears learned. --- */
    {
        learning_init(l);
        assert(learning_acquire_skill(l, "wet") == 0);
        for (int i = 0; i < 15; i++) {
            assert(learning_record_scored_practice(l, "wet") == 0);
        }
        assert(learning_get_skill_proficiency(l, "wet") > 0.8f);
        assert(l->skills[0].learned);
        /* 100 run ticks: the first is a grace tick (practiced at
         * the current tick), the remaining 99 decay 0.01 each,
         * which takes 0.8147 below the 0.1 floor. */
        for (int i = 0; i < 100; i++) learning_run(l);
        assert(learning_get_skill_proficiency(l, "wet") == 0.1f);
        assert(!l->skills[0].learned);
        printf("H: unpracticed skills decay to the 0.1 floor and stop counting as learned\n");
    }

    /* --- I: the encoder contract (design section 4.3). --- */
    {
        Cognition *c = cognition_module_state();
        cognition_init(c);
        /* The encoder reads concept activations; a bare token is not
         * a concept in this parser, so teach one explicit relation first. */
        cognition_perceive(c, "rain causes wet");
        assert(c->concept_count >= 2);
        for (int i = 0; i < c->concept_count; i++) {
            if (strcmp(c->concepts[i].name, "rain") == 0) c->concepts[i].activation = 0.9f;
            if (strcmp(c->concepts[i].name, "wet") == 0) c->concepts[i].activation = 0.6f;
        }
        c->cycles = 1000;
        c->appreciation = 0.7f;
        c->predictions_scored = 10;
        c->prediction_accuracy = 0.8f;
        float in[8], out[4];
        assert(learning_encode_scored_outcome(c, "rain", "wet", 0.5f, 0.55f, true, in, out) == 0);
        assert(in[0] == 0.5f);
        assert(in[1] == 0.9f);
        assert(in[2] == 0.6f);
        assert(in[3] == 0.5f);
        assert(in[4] == 0.8f);
        assert(in[5] == 0.7f);
        assert(in[6] == 0.5f);
        assert(in[7] == 0.0f);
        assert(out[0] == 1.0f && out[1] == 0.55f && out[2] == 0.0f && out[3] == 0.0f);
        /* Unmeasured accuracy falls back to 0.5; an absent concept
         * has activation 0.0. */
        c->prediction_accuracy = -1.0f;
        assert(learning_encode_scored_outcome(c, "nothere", "wet", 0.5f, 0.45f, false, in, out) == 0);
        assert(in[1] == 0.0f);
        assert(in[4] == 0.5f);
        assert(out[0] == 0.0f && out[1] == 0.45f);
        printf("I: the encoder contract holds (strength before/after, activations, fractions)\n");
    }

    /* --- J: learning_adapt_rate follows the relocated
     * counter_factual rule, clamped to [0.01, 0.5]. --- */
    {
        learning_init(l);
        assert(l->learning_rate == 0.1f);
        assert(learning_adapt_rate(l, 1.0f) == 0);
        assert(fabsf(l->learning_rate - 0.12f) < 0.001f);
        assert(learning_adapt_rate(l, 0.5f) == 0);
        assert(fabsf(l->learning_rate - 0.13f) < 0.001f);
        assert(learning_adapt_rate(l, 0.0f) == 0);
        assert(fabsf(l->learning_rate - 0.13f) < 0.001f);
        l->learning_rate = 0.5f;
        assert(learning_adapt_rate(l, 1.0f) == 0);
        assert(l->learning_rate == 0.5f);
        printf("J: adapt_rate moves at most 0.02 per outcome, clamped to [0.01, 0.5]\n");
    }

    printf("test_learning_store: OK\n");
    return 0;
}
