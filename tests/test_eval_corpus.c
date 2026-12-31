#include "eval_corpus.h"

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

static void build(EvalCorpus* c) {
    eval_corpus_init(c);
    eval_corpus_add_family(c, "reasoning", 500, 2);
    eval_corpus_add_family(c, "memory", 600, 2);
    eval_corpus_add_case(c, "r-train", "reasoning",
                         EVAL_CORPUS_SPLIT_TRAIN,
                         EVAL_CORPUS_ORIGIN_SYNTHETIC);
    eval_corpus_add_case(c, "m-dev", "memory", EVAL_CORPUS_SPLIT_DEV,
                         EVAL_CORPUS_ORIGIN_REAL);
    eval_corpus_add_case(c, "r1", "reasoning",
                         EVAL_CORPUS_SPLIT_HELD_OUT,
                         EVAL_CORPUS_ORIGIN_REAL);
    eval_corpus_add_case(c, "r2", "reasoning",
                         EVAL_CORPUS_SPLIT_HELD_OUT,
                         EVAL_CORPUS_ORIGIN_SYNTHETIC);
    eval_corpus_add_case(c, "m1", "memory", EVAL_CORPUS_SPLIT_HELD_OUT,
                         EVAL_CORPUS_ORIGIN_REAL);
    eval_corpus_add_case(c, "m2", "memory", EVAL_CORPUS_SPLIT_HELD_OUT,
                         EVAL_CORPUS_ORIGIN_REAL);
}

int main(void) {
    static EvalCorpus c;
    static EvalCorpus c2;
    EvalCorpusStats stats;
    EvalCorpusReport report;
    EvalCorpusFamilyReport family;
    EvalCorpusCaseInfo info;
    char digest[17];
    int i;

    CHECK(eval_corpus_init(NULL) == EVAL_CORPUS_ERR_INVALID, "init null");
    CHECK(eval_corpus_seal(&c) == EVAL_CORPUS_ERR_INVALID, "seal empty");

    build(&c);

    /* Registration rejects leave state untouched. */
    CHECK(eval_corpus_add_family(&c, "reasoning", 0, 1) ==
              EVAL_CORPUS_ERR_DUPLICATE,
          "duplicate family");
    CHECK(eval_corpus_add_family(&c, "bad name", 0, 1) ==
              EVAL_CORPUS_ERR_INVALID,
          "invalid family name");
    CHECK(eval_corpus_add_family(&c, "x", 1001, 1) ==
              EVAL_CORPUS_ERR_INVALID,
          "floor out of range");
    CHECK(eval_corpus_add_family(&c, "x", 0, 0) ==
              EVAL_CORPUS_ERR_INVALID,
          "min heldout zero");
    CHECK(eval_corpus_add_case(&c, "r1", "memory",
                               EVAL_CORPUS_SPLIT_HELD_OUT,
                               EVAL_CORPUS_ORIGIN_REAL) ==
              EVAL_CORPUS_ERR_DUPLICATE,
          "duplicate case id");
    CHECK(eval_corpus_add_case(&c, "z1", "ghost",
                               EVAL_CORPUS_SPLIT_HELD_OUT,
                               EVAL_CORPUS_ORIGIN_REAL) ==
              EVAL_CORPUS_ERR_NOT_FOUND,
          "unknown family");
    CHECK(eval_corpus_add_case(&c, "z1", "memory", 9,
                               EVAL_CORPUS_ORIGIN_REAL) ==
              EVAL_CORPUS_ERR_INVALID,
          "invalid split");
    CHECK(eval_corpus_stats(&c, &stats) == EVAL_CORPUS_OK &&
              stats.families == 2 && stats.cases == 6 && stats.train == 1 &&
              stats.dev == 1 && stats.held_out == 4 &&
              stats.synthetic == 2 && stats.real == 4 && !stats.sealed,
          "exact accounting");

    /* Premature evaluation access and unsealed scoring refused. */
    memset(&info, 0x5a, sizeof(info));
    CHECK(eval_corpus_access(&c, "r1", EVAL_CORPUS_PURPOSE_EVALUATION,
                             &info) == EVAL_CORPUS_ERR_NOT_SEALED,
          "premature held-out access");
    CHECK((unsigned char)info.id[0] == 0x5a, "info untouched on refuse");
    CHECK(eval_corpus_score(&c, 500, 250, &report) ==
              EVAL_CORPUS_ERR_NOT_SEALED,
          "score unsealed");
    CHECK(eval_corpus_record_score(&c, "r1", 900) ==
              EVAL_CORPUS_ERR_NOT_SEALED,
          "record unsealed");
    CHECK(eval_corpus_heldout_digest(&c) == NULL, "no digest unsealed");

    /* Training access to train/dev is fine; to held-out is leakage. */
    CHECK(eval_corpus_access(&c, "r-train", EVAL_CORPUS_PURPOSE_TRAINING,
                             &info) == EVAL_CORPUS_OK &&
              info.split == EVAL_CORPUS_SPLIT_TRAIN &&
              info.origin == EVAL_CORPUS_ORIGIN_SYNTHETIC &&
              strcmp(info.family, "reasoning") == 0,
          "train access labelled synthetic");
    CHECK(eval_corpus_access(&c, "r1", EVAL_CORPUS_PURPOSE_TRAINING,
                             &info) == EVAL_CORPUS_ERR_LEAKAGE,
          "held-out training access is leakage");

    CHECK(eval_corpus_seal(&c) == EVAL_CORPUS_OK, "seal");
    CHECK(eval_corpus_seal(&c) == EVAL_CORPUS_ERR_SEALED, "reseal refused");
    CHECK(eval_corpus_add_case(&c, "late", "memory",
                               EVAL_CORPUS_SPLIT_HELD_OUT,
                               EVAL_CORPUS_ORIGIN_REAL) ==
              EVAL_CORPUS_ERR_SEALED,
          "registration closed at seal");
    CHECK(eval_corpus_heldout_digest(&c) != NULL &&
              strlen(eval_corpus_heldout_digest(&c)) == 16,
          "digest pinned");
    strcpy(digest, eval_corpus_heldout_digest(&c));

    /* Same registration order, same digest; different held-out, new. */
    build(&c2);
    CHECK(eval_corpus_seal(&c2) == EVAL_CORPUS_OK &&
              strcmp(eval_corpus_heldout_digest(&c2), digest) == 0,
          "digest deterministic");

    /* Outcome rules. */
    CHECK(eval_corpus_record_score(&c, "r-train", 900) ==
              EVAL_CORPUS_ERR_INVALID,
          "outcome for train case refused");
    CHECK(eval_corpus_record_score(&c, "ghost", 900) ==
              EVAL_CORPUS_ERR_NOT_FOUND,
          "outcome unknown case");
    CHECK(eval_corpus_record_score(&c, "r1", 1001) ==
              EVAL_CORPUS_ERR_INVALID,
          "score out of range");
    CHECK(eval_corpus_record_score(&c, "r1", 900) == EVAL_CORPUS_OK,
          "score r1");
    CHECK(eval_corpus_record_abstention(&c, "r1") ==
              EVAL_CORPUS_ERR_DUPLICATE,
          "second outcome refused");
    CHECK(eval_corpus_record_abstention(&c, "r2") == EVAL_CORPUS_OK,
          "abstain r2");
    CHECK(eval_corpus_record_score(&c, "m1", 800) == EVAL_CORPUS_OK,
          "score m1");
    CHECK(eval_corpus_record_score(&c, "m2", 400) == EVAL_CORPUS_OK,
          "score m2");

    /* Continuous + threshold pair, abstention in denominator. */
    CHECK(eval_corpus_score(&c, 500, 250, &report) == EVAL_CORPUS_OK,
          "score run");
    CHECK(report.held_out == 4 && report.answered == 3 &&
              report.abstained == 1 && report.missing == 0,
          "outcome accounting");
    CHECK(report.continuous_permille == 525, "continuous over all held-out");
    CHECK(report.answered_permille == 700, "answered mean separate");
    CHECK(report.threshold_pass == 2 &&
              report.threshold_rate_permille == 500,
          "threshold twin");
    CHECK(report.synthetic_heldout == 1 && report.real_heldout == 3,
          "origin labelled in report");
    CHECK(report.families_below_floor == 1, "reasoning below floor");
    CHECK(report.leakage_count == 1 && !report.verdict_pass,
          "leakage and floor fail verdict");

    CHECK(eval_corpus_family_report(&c, "reasoning", 500, &family) ==
                  EVAL_CORPUS_OK &&
              family.continuous_permille == 450 && !family.floor_met &&
              family.synthetic_heldout == 1 && !family.synthetic_only,
          "family floor report");
    CHECK(eval_corpus_family_report(&c, "memory", 500, &family) ==
                  EVAL_CORPUS_OK &&
              family.continuous_permille == 600 && family.floor_met,
          "floor met exactly");
    CHECK(eval_corpus_family_report(&c, "ghost", 500, &family) ==
              EVAL_CORPUS_ERR_NOT_FOUND,
          "family report unknown");

    /* Next run: outcomes clear, leakage persists and still poisons. */
    CHECK(eval_corpus_clear_outcomes(&c) == EVAL_CORPUS_OK, "clear run");
    eval_corpus_record_score(&c, "r1", 1000);
    eval_corpus_record_score(&c, "r2", 1000);
    eval_corpus_record_score(&c, "m1", 1000);
    eval_corpus_record_score(&c, "m2", 1000);
    CHECK(eval_corpus_score(&c, 500, 0, &report) == EVAL_CORPUS_OK &&
              report.continuous_permille == 1000 &&
              report.families_below_floor == 0 && !report.verdict_pass,
          "leakage poisons later verdict");
    CHECK(eval_corpus_stats(&c, &stats) == EVAL_CORPUS_OK &&
              stats.run_count == 1 && stats.leakage_count == 1 &&
              stats.premature_count == 1,
          "counters persist");

    /* Clean corpus: verdict passes; missing and abstain cap block it. */
    build(&c2);
    eval_corpus_seal(&c2);
    eval_corpus_record_score(&c2, "r1", 1000);
    eval_corpus_record_score(&c2, "m1", 900);
    eval_corpus_record_score(&c2, "m2", 900);
    CHECK(eval_corpus_score(&c2, 500, 250, &report) == EVAL_CORPUS_OK &&
              report.missing == 1 && !report.verdict_pass,
          "missing outcome blocks verdict");
    eval_corpus_record_abstention(&c2, "r2");
    CHECK(eval_corpus_score(&c2, 500, 100, &report) == EVAL_CORPUS_OK &&
              !report.verdict_pass,
          "abstention cap blocks verdict");
    CHECK(eval_corpus_score(&c2, 500, 250, &report) == EVAL_CORPUS_OK &&
              report.verdict_pass && report.continuous_permille == 700,
          "clean verdict passes");

    /* Seal refuses a family below its minimum; synthetic-only flag. */
    eval_corpus_init(&c2);
    eval_corpus_add_family(&c2, "synth", 0, 2);
    eval_corpus_add_case(&c2, "s1", "synth", EVAL_CORPUS_SPLIT_HELD_OUT,
                         EVAL_CORPUS_ORIGIN_SYNTHETIC);
    CHECK(eval_corpus_seal(&c2) == EVAL_CORPUS_ERR_INVALID,
          "seal below family minimum refused");
    eval_corpus_add_case(&c2, "s2", "synth", EVAL_CORPUS_SPLIT_HELD_OUT,
                         EVAL_CORPUS_ORIGIN_SYNTHETIC);
    CHECK(eval_corpus_seal(&c2) == EVAL_CORPUS_OK, "seal synthetic family");
    CHECK(eval_corpus_family_report(&c2, "synth", 500, &family) ==
                  EVAL_CORPUS_OK &&
              family.synthetic_only && family.real_heldout == 0,
          "synthetic-only flagged");

    /* Bounds: families fill exactly, then refuse. */
    eval_corpus_init(&c2);
    for (i = 0; i < EVAL_CORPUS_MAX_FAMILIES; i++) {
        char name[16];
        snprintf(name, sizeof(name), "fam%d", i);
        CHECK(eval_corpus_add_family(&c2, name, 0, 1) == EVAL_CORPUS_OK,
              "fill families");
    }
    CHECK(eval_corpus_add_family(&c2, "overflow", 0, 1) ==
              EVAL_CORPUS_ERR_FULL,
          "family bound");

    if (failures == 0) printf("test_eval_corpus: OK\n");
    return failures ? 1 : 0;
}
