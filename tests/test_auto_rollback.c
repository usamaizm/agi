/* test_auto_rollback.c -- Milestone D, D4: automatic rollback on
 * a regression signal.
 *
 * Covers: breach below baseline - max_drop with enough samples
 * restores the digest-verified snapshot exactly and marks
 * EXPERIMENT_ROLLED_BACK; at/above the line is no-action; thin
 * samples are insufficient; invalid policy/signal, draft and
 * unknown experiments, breach with no snapshot, breach with a
 * corrupt snapshot, and breach with a legacy digest-less
 * snapshot all fail closed with live state and status untouched;
 * a second trigger after rollback fails closed; counters account
 * for every evaluation exactly once.
 */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "auto_rollback.h"
#include "curiosity.h"
#include "experiments.h"
#include "learning.h"
#include "learning_persistence.h"
#include "metacognition.h"

static LearningState learning;
static curiosity_state curiosity;
static MetacognitionState meta;
static ExperimentsState experiments;
static AutoRollbackState auto_rb;

static const char* snap = "tests/test_auto_rollback.snapshot.dat";

static void init_all(void)
{
    memset(&learning, 0, sizeof(learning));
    memset(&curiosity, 0, sizeof(curiosity));
    memset(&meta, 0, sizeof(meta));
    learning_init(&learning);
    experiments_init(&experiments);
    AutoRollbackPolicy policy = {0.05f, 10};
    assert(auto_rollback_init(&auto_rb, policy) == 0);
}

/* Completed experiment, baseline 0.50, snapshot of the
 * one-skill state attached; live state then gains a second
 * skill (the change a rollback must undo). Returns id. */
static int setup_completed(int attach)
{
    init_all();
    assert(learning_acquire_skill(&learning, "alpha") == 0);
    int id = experiments_create(&experiments, "trial", "learning", 0.5f);
    assert(id > 0);
    if (attach) {
        assert(learning_snapshot_write(&learning, &curiosity, &meta,
                                       snap) == 0);
        assert(experiments_attach_snapshot(&experiments, id, snap) == 0);
    }
    assert(learning_acquire_skill(&learning, "beta") == 0);
    assert(experiments_complete(&experiments, id, 0.55f) == 0);
    assert(learning.skill_count == 2);
    return id;
}

static void assert_counters(long evaluated, long no_action,
                            long insufficient, long triggered,
                            long rejected)
{
    assert(auto_rb.evaluated == evaluated);
    assert(auto_rb.no_action == no_action);
    assert(auto_rb.insufficient == insufficient);
    assert(auto_rb.triggered == triggered);
    assert(auto_rb.rejected == rejected);
    assert(auto_rb.evaluated ==
           auto_rb.no_action + auto_rb.insufficient +
               auto_rb.triggered + auto_rb.rejected);
}

static uint32_t fnv1a(const unsigned char* data, size_t len)
{
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < len; i++) {
        h ^= data[i];
        h *= 16777619u;
    }
    return h;
}

/* Rewrite the snapshot without its final digest section
 * (8-byte section header + 32-byte digest), fixing the header
 * payload length and checksum: a valid legacy digest-less file
 * that learning_load accepts but auto-rollback must refuse. */
static void strip_digest(void)
{
    static unsigned char buf[16384];
    FILE* f = fopen(snap, "rb");
    assert(f);
    size_t n = fread(buf, 1, sizeof(buf), f);
    assert(fclose(f) == 0);
    assert(n > 19 + 40);
    size_t payload_len = n - 19 - 40;
    buf[11] = (unsigned char)(payload_len & 0xffu);
    buf[12] = (unsigned char)((payload_len >> 8) & 0xffu);
    buf[13] = (unsigned char)((payload_len >> 16) & 0xffu);
    buf[14] = (unsigned char)((payload_len >> 24) & 0xffu);
    uint32_t checksum = fnv1a(buf + 19, payload_len);
    buf[15] = (unsigned char)(checksum & 0xffu);
    buf[16] = (unsigned char)((checksum >> 8) & 0xffu);
    buf[17] = (unsigned char)((checksum >> 16) & 0xffu);
    buf[18] = (unsigned char)((checksum >> 24) & 0xffu);
    f = fopen(snap, "wb");
    assert(f);
    assert(fwrite(buf, 1, 19 + payload_len, f) == 19 + payload_len);
    assert(fclose(f) == 0);
}

int main(void)
{
    /* Invalid policies refuse, state untouched. */
    {
        AutoRollbackState s;
        memset(&s, 0, sizeof(s));
        AutoRollbackPolicy bad_drop = {-0.1f, 10};
        AutoRollbackPolicy nan_drop = {NAN, 10};
        AutoRollbackPolicy bad_samples = {0.05f, 0};
        assert(auto_rollback_init(&s, bad_drop) == -1);
        assert(auto_rollback_init(&s, nan_drop) == -1);
        assert(auto_rollback_init(&s, bad_samples) == -1);
        assert(auto_rollback_init(NULL, bad_samples) == -1);
        assert(s.initialized == 0);
    }

    /* A: breach with enough samples restores exactly, once. */
    {
        int id = setup_completed(1);
        assert(learning_snapshot_verify_digest(snap) == 0);
        /* 0.40 < 0.50 - 0.05, 25 samples >= 10. */
        assert(auto_rollback_evaluate(&auto_rb, &experiments, id, 0.40f,
                                      25, &learning, &curiosity,
                                      &meta) ==
               AUTO_ROLLBACK_ROLLED_BACK);
        assert(learning.skill_count == 1);
        assert(strcmp(learning.skills[0].name, "alpha") == 0);
        const Experiment* e = experiments_latest(&experiments);
        assert(e && e->status == EXPERIMENT_ROLLED_BACK);
        assert_counters(1, 0, 0, 1, 0);

        /* Second trigger fails closed, nothing changes. */
        assert(auto_rollback_evaluate(&auto_rb, &experiments, id, 0.10f,
                                      25, &learning, &curiosity,
                                      &meta) == -1);
        assert(learning.skill_count == 1);
        assert_counters(2, 0, 0, 1, 1);
    }

    /* B: at/above the line no-action; thin samples insufficient. */
    {
        int id = setup_completed(1);
        /* Exactly on the line is not a breach. */
        assert(auto_rollback_evaluate(&auto_rb, &experiments, id, 0.45f,
                                      25, &learning, &curiosity,
                                      &meta) ==
               AUTO_ROLLBACK_NO_ACTION);
        assert(auto_rollback_evaluate(&auto_rb, &experiments, id, 0.60f,
                                      25, &learning, &curiosity,
                                      &meta) ==
               AUTO_ROLLBACK_NO_ACTION);
        /* Breaching score, but only 3 of 10 required samples. */
        assert(auto_rollback_evaluate(&auto_rb, &experiments, id, 0.10f,
                                      3, &learning, &curiosity, &meta) ==
               AUTO_ROLLBACK_INSUFFICIENT_SAMPLES);
        assert(learning.skill_count == 2);
        const Experiment* e = experiments_latest(&experiments);
        assert(e && e->status == EXPERIMENT_COMPLETE);
        assert_counters(3, 2, 1, 0, 0);
    }

    /* C: invalid signal / draft / unknown fail closed. */
    {
        int id = setup_completed(1);
        assert(auto_rollback_evaluate(&auto_rb, &experiments, id, NAN,
                                      25, &learning, &curiosity,
                                      &meta) == -1);
        assert(auto_rollback_evaluate(&auto_rb, &experiments, id, 0.10f,
                                      -1, &learning, &curiosity,
                                      &meta) == -1);
        assert(auto_rollback_evaluate(&auto_rb, &experiments, 9999,
                                      0.10f, 25, &learning, &curiosity,
                                      &meta) == -1);
        int draft = experiments_create(&experiments, "draft", "learning",
                                       0.5f);
        assert(draft > 0);
        assert(auto_rollback_evaluate(&auto_rb, &experiments, draft,
                                      0.10f, 25, &learning, &curiosity,
                                      &meta) == -1);
        assert(learning.skill_count == 2);
        assert_counters(4, 0, 0, 0, 4);
    }

    /* D: breach with no snapshot fails closed. */
    {
        int id = setup_completed(0);
        assert(auto_rollback_evaluate(&auto_rb, &experiments, id, 0.10f,
                                      25, &learning, &curiosity,
                                      &meta) == -1);
        assert(learning.skill_count == 2);
        const Experiment* e = experiments_latest(&experiments);
        assert(e && e->status == EXPERIMENT_COMPLETE);
        assert_counters(1, 0, 0, 0, 1);
    }

    /* E: breach with a corrupt snapshot fails closed. */
    {
        int id = setup_completed(1);
        FILE* f = fopen(snap, "r+b");
        assert(f);
        assert(fseek(f, 40, SEEK_SET) == 0);
        int byte = fgetc(f);
        assert(byte != EOF);
        assert(fseek(f, 40, SEEK_SET) == 0);
        assert(fputc(byte ^ 0xFF, f) != EOF);
        assert(fclose(f) == 0);
        assert(learning_snapshot_verify_digest(snap) == -1);
        assert(auto_rollback_evaluate(&auto_rb, &experiments, id, 0.10f,
                                      25, &learning, &curiosity,
                                      &meta) == -1);
        assert(learning.skill_count == 2);
        const Experiment* e = experiments_latest(&experiments);
        assert(e && e->status == EXPERIMENT_COMPLETE);
        assert_counters(1, 0, 0, 0, 1);
    }

    /* F: legacy digest-less snapshot loads explicitly but
     * automatic rollback refuses it. */
    {
        int id = setup_completed(1);
        strip_digest();
        assert(learning_snapshot_verify_digest(snap) == -1);
        assert(auto_rollback_evaluate(&auto_rb, &experiments, id, 0.10f,
                                      25, &learning, &curiosity,
                                      &meta) == -1);
        assert(learning.skill_count == 2);
        const Experiment* e = experiments_latest(&experiments);
        assert(e && e->status == EXPERIMENT_COMPLETE);
        assert_counters(1, 0, 0, 0, 1);
        /* Explicit rollback still accepts the legacy file. */
        assert(experiments_rollback(&experiments, id, &learning,
                                    &curiosity, &meta) == 0);
        assert(learning.skill_count == 1);
    }

    remove(snap);
    printf("test_auto_rollback: all assertions passed\n");
    return 0;
}
