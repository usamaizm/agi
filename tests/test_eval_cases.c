#include "eval_cases.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    EvalCorpus corpus;
    EvalCorpusStats stats;
    EvalCorpusReport report;
    EvalCorpusFamilyReport family;
    EvalCaseDescriptor descriptor;
    const char* digest;

    assert(eval_corpus_init(&corpus) == EVAL_CORPUS_OK);
    assert(eval_cases_build(&corpus) == EVAL_CORPUS_OK);
    /* Building twice into a non-empty corpus is refused. */
    assert(eval_cases_build(&corpus) == EVAL_CORPUS_ERR_INVALID);

    assert(eval_corpus_stats(&corpus, &stats) == EVAL_CORPUS_OK);
    assert(stats.families == 4);
    assert(stats.cases == EVAL_CASES_TOTAL);
    assert(stats.train == 8 && stats.dev == 4 && stats.held_out == 16);
    assert(stats.synthetic == EVAL_CASES_TOTAL && stats.real == 0);
    assert(stats.sealed == 1);
    digest = eval_corpus_heldout_digest(&corpus);
    assert(digest && strlen(digest) == 16);

    /* Registration closed after sealing. */
    assert(eval_corpus_add_case(&corpus, "late-1", "math",
                                EVAL_CORPUS_SPLIT_HELD_OUT,
                                EVAL_CORPUS_ORIGIN_SYNTHETIC) ==
           EVAL_CORPUS_ERR_SEALED);

    /* Train/dev readable for training; held-out is leakage. */
    assert(eval_cases_lookup(&corpus, "math-train-1",
                             EVAL_CORPUS_PURPOSE_TRAINING,
                             &descriptor) == EVAL_CORPUS_OK);
    assert(strcmp(descriptor.expected, "15") == 0);
    descriptor.id = "sentinel";
    assert(eval_cases_lookup(&corpus, "math-heldout-1",
                             EVAL_CORPUS_PURPOSE_TRAINING,
                             &descriptor) == EVAL_CORPUS_ERR_LEAKAGE);
    assert(strcmp(descriptor.id, "sentinel") == 0); /* out untouched */
    assert(eval_cases_lookup(&corpus, "nope",
                             EVAL_CORPUS_PURPOSE_EVALUATION,
                             &descriptor) == EVAL_CORPUS_ERR_NOT_FOUND);

    /* Leakage poisons the verdict even for a perfect run. */
    assert(eval_cases_score_answer(&corpus, "math-heldout-1", "30") ==
           EVAL_CORPUS_OK);
    assert(eval_corpus_score(&corpus, 500, 1000, &report) ==
           EVAL_CORPUS_OK);
    assert(report.leakage_count == 1 && report.verdict_pass == 0);
    assert(report.synthetic_heldout == 16 && report.real_heldout == 0);

    /* Fresh corpus: perfect run passes, floors met, synthetic-only. */
    assert(eval_corpus_init(&corpus) == EVAL_CORPUS_OK);
    assert(eval_cases_build(&corpus) == EVAL_CORPUS_OK);
    {
        static const char* ids[] = {
            "reasoning-heldout-1", "reasoning-heldout-2",
            "reasoning-heldout-3", "reasoning-heldout-4",
            "planning-heldout-1", "planning-heldout-2",
            "planning-heldout-3", "planning-heldout-4",
            "language-heldout-1", "language-heldout-2",
            "language-heldout-3", "language-heldout-4",
            "math-heldout-1", "math-heldout-2",
            "math-heldout-3", "math-heldout-4",
        };
        int i;
        for (i = 0; i < 16; i++) {
            assert(eval_cases_lookup(&corpus, ids[i],
                                     EVAL_CORPUS_PURPOSE_EVALUATION,
                                     &descriptor) == EVAL_CORPUS_OK);
            assert(eval_cases_score_answer(&corpus, ids[i],
                                           descriptor.expected) ==
                   EVAL_CORPUS_OK);
        }
        /* Duplicate outcome refused. */
        assert(eval_cases_score_answer(&corpus, ids[0], "yes") ==
               EVAL_CORPUS_ERR_DUPLICATE);
    }
    assert(eval_corpus_score(&corpus, 500, 250, &report) ==
           EVAL_CORPUS_OK);
    assert(report.continuous_permille == 1000);
    assert(report.threshold_rate_permille == 1000);
    assert(report.families_below_floor == 0);
    assert(report.verdict_pass == 1);
    assert(eval_corpus_family_report(&corpus, "math", 500, &family) ==
           EVAL_CORPUS_OK);
    assert(family.synthetic_only == 1 && family.floor_met == 1);

    /* Abstention counted, wrong answer scores 0, whitespace trimmed. */
    assert(eval_corpus_clear_outcomes(&corpus) == EVAL_CORPUS_OK);
    assert(eval_cases_score_answer(&corpus, "math-heldout-1", " 30 ") ==
           EVAL_CORPUS_OK);
    assert(eval_cases_score_answer(&corpus, "math-heldout-2", "abstain") ==
           EVAL_CORPUS_OK);
    assert(eval_cases_score_answer(&corpus, "math-heldout-3", NULL) ==
           EVAL_CORPUS_OK);
    assert(eval_cases_score_answer(&corpus, "math-heldout-4", "13") ==
           EVAL_CORPUS_OK);
    assert(eval_corpus_family_report(&corpus, "math", 500, &family) ==
           EVAL_CORPUS_OK);
    assert(family.answered == 2 && family.abstained == 2);
    assert(family.continuous_permille == 250);
    assert(family.floor_met == 0);
    /* Non-held-out scoring refused. */
    assert(eval_cases_score_answer(&corpus, "math-train-1", "15") ==
           EVAL_CORPUS_ERR_INVALID);

    printf("test_eval_cases: OK\n");
    return 0;
}
