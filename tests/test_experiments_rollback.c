/* test_experiments_rollback.c -- Milestone D, D4: experiment
 * rollback via pre-experiment learning snapshots.
 *
 * Covers: attach + rollback restores the exact pre-experiment
 * learning state and marks EXPERIMENT_ROLLED_BACK; rollback with
 * no snapshot attached, unknown id, double rollback, and a
 * corrupt snapshot all fail with -1, live state untouched, and
 * the experiment's status unchanged.
 *
 * Scope honesty: rollback is explicit only; nothing triggers it
 * automatically, and it restores the learning store only, never
 * knowledge-graph assertions. Snapshot integrity is the format's
 * FNV-1a checksum, not a digest.
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "curiosity.h"
#include "experiments.h"
#include "learning.h"
#include "learning_persistence.h"
#include "metacognition.h"

static LearningState learning;
static curiosity_state curiosity;
static MetacognitionState meta;
static ExperimentsState experiments;

static void init_all(void)
{
    memset(&learning, 0, sizeof(learning));
    memset(&curiosity, 0, sizeof(curiosity));
    memset(&meta, 0, sizeof(meta));
    learning_init(&learning);
    experiments_init(&experiments);
}

int main(void)
{
    const char* snap = "tests/test_experiments_rollback.snapshot.dat";

    /* --- A: happy path restores pre-experiment state exactly. --- */
    {
        init_all();
        assert(learning_acquire_skill(&learning, "alpha") == 0);
        for (int i = 0; i < 5; i++)
            assert(learning_record_scored_practice(&learning, "alpha") == 0);
        float proficiency_before = learning.skills[0].proficiency;
        int total_before = learning.total_learnings;

        int id = experiments_create(&experiments, "trial", "learning", 0.5f);
        assert(id > 0);
        assert(learning_snapshot_write(&learning, &curiosity, &meta, snap) == 0);
        assert(experiments_attach_snapshot(&experiments, id, snap) == 0);

        /* Experiment's changes: new skill, more practice. */
        assert(learning_acquire_skill(&learning, "beta") == 0);
        for (int i = 0; i < 15; i++)
            assert(learning_record_scored_practice(&learning, "alpha") == 0);
        assert(learning.skill_count == 2);
        assert(experiments_complete(&experiments, id, 0.4f) == 0);

        assert(experiments_rollback(&experiments, id, &learning,
                                    &curiosity, &meta) == 0);
        assert(learning.skill_count == 1);
        assert(strcmp(learning.skills[0].name, "alpha") == 0);
        assert(learning.skills[0].proficiency == proficiency_before);
        assert(learning.total_learnings == total_before);
        const Experiment* e = experiments_latest(&experiments);
        assert(e && e->status == EXPERIMENT_ROLLED_BACK);

        /* Double rollback refuses, state untouched. */
        assert(experiments_rollback(&experiments, id, &learning,
                                    &curiosity, &meta) == -1);
        assert(learning.skill_count == 1);
        assert(experiments_attach_snapshot(&experiments, id, snap) == -1);
    }

    /* --- B: no snapshot / unknown id refuse, nothing changes. --- */
    {
        init_all();
        assert(learning_acquire_skill(&learning, "alpha") == 0);
        int id = experiments_create(&experiments, "bare", "learning", 0.5f);
        assert(id > 0);
        assert(experiments_rollback(&experiments, id, &learning,
                                    &curiosity, &meta) == -1);
        assert(experiments_rollback(&experiments, 9999, &learning,
                                    &curiosity, &meta) == -1);
        assert(experiments_attach_snapshot(&experiments, 9999, snap) == -1);
        assert(experiments_attach_snapshot(&experiments, id, "") == -1);
        assert(learning.skill_count == 1);
        const Experiment* e = experiments_latest(&experiments);
        assert(e && e->status == EXPERIMENT_DRAFT);
    }

    /* --- C: corrupt snapshot rejected, state + status untouched. --- */
    {
        init_all();
        assert(learning_acquire_skill(&learning, "alpha") == 0);
        int id = experiments_create(&experiments, "corrupt", "learning", 0.5f);
        assert(id > 0);
        assert(learning_snapshot_write(&learning, &curiosity, &meta, snap) == 0);
        assert(experiments_attach_snapshot(&experiments, id, snap) == 0);
        assert(experiments_complete(&experiments, id, 0.4f) == 0);

        /* Corrupt the snapshot payload. */
        FILE* f = fopen(snap, "r+b");
        assert(f);
        assert(fseek(f, 40, SEEK_SET) == 0);
        int byte = fgetc(f);
        assert(byte != EOF);
        assert(fseek(f, 40, SEEK_SET) == 0);
        assert(fputc(byte ^ 0xFF, f) != EOF);
        assert(fclose(f) == 0);

        assert(learning_acquire_skill(&learning, "beta") == 0);
        assert(experiments_rollback(&experiments, id, &learning,
                                    &curiosity, &meta) == -1);
        assert(learning.skill_count == 2);
        const Experiment* e = experiments_latest(&experiments);
        assert(e && e->status == EXPERIMENT_COMPLETE);
    }

    remove(snap);
    printf("test_experiments_rollback: all assertions passed\n");
    return 0;
}
