/* test_learning_rollback.c -- Milestone D, D4: explicit forgetting
 * and rollback snapshots.
 *
 * Covers: learning_forget_skill (removal + compaction, learned
 * skills forgettable only explicitly), learning_forget_pattern
 * (deactivation; recognition/prediction/training refuse it),
 * protected counters (forget paths never touch total_learnings,
 * successful_learnings or run_ticks), and the rollback snapshot
 * round-trip (write, mutate, read restores baseline skill
 * proficiencies, pattern weights and counters exactly), plus
 * corrupt/missing snapshot rejection with live state untouched.
 *
 * Scope honesty: this proves the forgetting and snapshot
 * mechanism only. There is no promotion loop yet (D3 is blocked
 * on the promotion evidence bar), so nothing here demonstrates
 * promote -> regress -> roll back end to end, and the snapshot
 * integrity check is the format's FNV-1a checksum, not a digest.
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "curiosity.h"
#include "learning.h"
#include "learning_persistence.h"
#include "metacognition.h"

static LearningState state;
static curiosity_state curiosity;
static MetacognitionState meta;

static void init_all(void)
{
    memset(&state, 0, sizeof(state));
    memset(&curiosity, 0, sizeof(curiosity));
    memset(&meta, 0, sizeof(meta));
    learning_init(&state);
}

int main(void)
{
    /* --- A: forget skill removes and compacts; counters kept. --- */
    {
        init_all();
        assert(learning_acquire_skill(&state, "alpha") == 0);
        assert(learning_acquire_skill(&state, "beta") == 0);
        assert(learning_acquire_skill(&state, "gamma") == 0);
        for (int i = 0; i < 15; i++)
            assert(learning_record_scored_practice(&state, "beta") == 0);
        assert(state.skills[1].learned);
        assert(state.skills[1].proficiency > 0.8f);
        float in[8] = {0}, out[4] = {0};
        assert(learning_add_experience(&state, in, out, 0.9f) == 0);
        int total = state.total_learnings;
        int successful = state.successful_learnings;
        int ticks = state.run_ticks;

        /* A learned skill is forgettable, but only explicitly. */
        assert(learning_forget_skill(&state, "beta") == 0);
        assert(state.skill_count == 2);
        assert(strcmp(state.skills[0].name, "alpha") == 0);
        assert(strcmp(state.skills[1].name, "gamma") == 0);
        assert(learning_get_skill_proficiency(&state, "beta") == 0.0f);
        assert(state.total_learnings == total);
        assert(state.successful_learnings == successful);
        assert(state.run_ticks == ticks);

        /* Missing/invalid: -1, no state change. */
        assert(learning_forget_skill(&state, "beta") == -1);
        assert(learning_forget_skill(&state, "") == -1);
        assert(learning_forget_skill(&state, NULL) == -1);
        assert(learning_forget_skill(NULL, "alpha") == -1);
        assert(state.skill_count == 2);

        /* A forgotten name can be re-acquired at the floor. */
        assert(learning_acquire_skill(&state, "beta") == 0);
        assert(learning_get_skill_proficiency(&state, "beta") == 0.1f);
        printf("A: forget skill removes/compacts, counters protected\n");
    }

    /* --- B: forget pattern deactivates; all pattern paths refuse. --- */
    {
        init_all();
        float w[8] = {0.5f, 0, 0, 0, 0, 0, 0, 0};
        assert(learning_add_pattern(&state, w, 0.0f) == 0);
        assert(learning_add_pattern(&state, w, 0.0f) == 0);
        float in[8] = {1.0f, 0, 0, 0, 0, 0, 0, 0};
        float prob = 0.0f;
        assert(learning_recognize_pattern(&state, in) == 0);
        assert(learning_pattern_predict(&state, 0, in, &prob) == 0);

        assert(learning_forget_pattern(&state, 0) == 0);
        assert(state.pattern_count == 2); /* slot retained */
        assert(!state.patterns[0].active);
        assert(learning_recognize_pattern(&state, in) == 1);
        assert(learning_pattern_predict(&state, 0, in, &prob) == -1);
        assert(learning_train_pattern(&state, 0, in, 1.0f, 0.1f) == -1);
        LearningCheckpoint cp;
        assert(learning_checkpoint_pattern(&state, 0, &cp) == -1);

        /* Already forgotten / out of range: -1, no change. */
        assert(learning_forget_pattern(&state, 0) == -1);
        assert(learning_forget_pattern(&state, 2) == -1);
        assert(learning_forget_pattern(&state, -1) == -1);
        assert(learning_forget_pattern(NULL, 1) == -1);
        assert(state.patterns[1].active);
        printf("B: forget pattern deactivates, slot retained\n");
    }

    /* --- C: snapshot round-trip restores the baseline exactly. --- */
    {
        init_all();
        assert(learning_acquire_skill(&state, "wet") == 0);
        for (int i = 0; i < 15; i++)
            assert(learning_record_scored_practice(&state, "wet") == 0);
        float w[8] = {0.25f, -0.5f, 0, 0, 0, 0, 0, 0};
        assert(learning_add_pattern(&state, w, 0.125f) == 0);
        float in[8] = {0}, out[4] = {0};
        assert(learning_add_experience(&state, in, out, 0.9f) == 0);
        meta.predictions_observed = 7;
        meta.outcomes_observed = 5;

        float proficiency = state.skills[0].proficiency;
        int total = state.total_learnings;
        assert(learning_snapshot_write(&state, &curiosity, &meta,
                                       "rollback-test.dat") == 0);

        /* Mutate everything the snapshot covers. */
        assert(learning_forget_skill(&state, "wet") == 0);
        assert(learning_forget_pattern(&state, 0) == 0);
        assert(learning_add_experience(&state, in, out, -0.9f) == 0);
        meta.predictions_observed = 99;
        assert(state.skill_count == 0);
        assert(state.total_learnings == total + 1);

        /* Roll back: baseline restored exactly, failed change gone
         * from live state but the snapshot file itself remains. */
        assert(learning_snapshot_read(&state, &curiosity, &meta,
                                      "rollback-test.dat") == 0);
        assert(state.skill_count == 1);
        assert(strcmp(state.skills[0].name, "wet") == 0);
        assert(state.skills[0].proficiency == proficiency);
        assert(state.skills[0].learned);
        assert(state.patterns[0].active);
        assert(state.patterns[0].weights[0] == 0.25f);
        assert(state.patterns[0].weights[1] == -0.5f);
        assert(state.patterns[0].bias == 0.125f);
        assert(state.total_learnings == total);
        assert(meta.predictions_observed == 7);
        assert(meta.outcomes_observed == 5);
        printf("C: snapshot round-trip restores baseline exactly\n");
    }

    /* --- D: corrupt/missing snapshot rejected, state untouched. --- */
    {
        init_all();
        assert(learning_acquire_skill(&state, "keep") == 0);
        assert(learning_snapshot_write(&state, &curiosity, &meta,
                                       "rollback-test.dat") == 0);
        FILE* f = fopen("rollback-test.dat", "r+b");
        assert(f != NULL);
        assert(fseek(f, 40, SEEK_SET) == 0);
        int byte = fgetc(f);
        assert(byte != EOF);
        assert(fseek(f, 40, SEEK_SET) == 0);
        assert(fputc(byte ^ 0xff, f) != EOF);
        assert(fclose(f) == 0);

        assert(learning_snapshot_read(&state, &curiosity, &meta,
                                      "rollback-test.dat") == -1);
        assert(state.skill_count == 1);
        assert(strcmp(state.skills[0].name, "keep") == 0);
        assert(learning_snapshot_read(&state, &curiosity, &meta,
                                      "rollback-missing.dat") == -1);
        assert(state.skill_count == 1);
        assert(learning_snapshot_write(NULL, &curiosity, &meta,
                                       "rollback-test.dat") == -1);
        assert(learning_snapshot_read(&state, NULL, &meta,
                                      "rollback-test.dat") == -1);
        remove("rollback-test.dat");
        printf("D: corrupt/missing snapshot rejected, state untouched\n");
    }

    printf("test_learning_rollback: all passed\n");
    return 0;
}
