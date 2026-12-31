#include "../eval_real_cases.h"

#include <stdio.h>
#include <string.h>

static int failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);       \
            failures++;                                                 \
        }                                                               \
    } while (0)

int main(void) {
    EvalCorpus corpus;
    EvalCorpusStats stats;
    EvalCorpusFamilyReport family;
    EvalRealCaseDescriptor descriptor;
    EvalRealCaseProvenance provenance;
    int i;
    int held_out = 0;

    /* The static table validates: counts, unique ids/prompts,
     * complete provenance, public-domain year bound. */
    CHECK(eval_real_cases_validate() == EVAL_CORPUS_OK);
    for (i = 0; i < EVAL_REAL_CASES_TOTAL; i++) {
        CHECK(eval_real_cases_provenance_at(i, &provenance) ==
              EVAL_CORPUS_OK);
        CHECK(provenance.id && provenance.id[0]);
        CHECK(provenance.source_author && provenance.source_author[0]);
        CHECK(provenance.source_title && provenance.source_title[0]);
        CHECK(provenance.public_domain_basis &&
              provenance.public_domain_basis[0]);
        CHECK(provenance.adaptation && provenance.adaptation[0]);
        CHECK(provenance.source_year <=
              EVAL_REAL_CASES_MAX_SOURCE_YEAR);
        if (provenance.split == EVAL_CORPUS_SPLIT_HELD_OUT)
            held_out++;
    }
    CHECK(held_out == 16);
    CHECK(eval_real_cases_provenance_at(-1, &provenance) ==
          EVAL_CORPUS_ERR_INVALID);
    CHECK(eval_real_cases_provenance_at(EVAL_REAL_CASES_TOTAL,
                                        &provenance) ==
          EVAL_CORPUS_ERR_INVALID);
    CHECK(eval_real_cases_provenance_at(0, NULL) ==
          EVAL_CORPUS_ERR_INVALID);

    /* Real-only corpus: register + seal by hand. */
    CHECK(eval_corpus_init(&corpus) == EVAL_CORPUS_OK);
    CHECK(eval_real_cases_register(&corpus) == EVAL_CORPUS_OK);
    CHECK(eval_corpus_seal(&corpus) == EVAL_CORPUS_OK);
    CHECK(eval_corpus_stats(&corpus, &stats) == EVAL_CORPUS_OK);
    CHECK(stats.families == 4 && stats.cases == 28);
    CHECK(stats.train == 8 && stats.dev == 4 && stats.held_out == 16);
    CHECK(stats.real == 28 && stats.synthetic == 0 && stats.sealed);
    CHECK(eval_corpus_family_report(&corpus, "logic", 500, &family) ==
          EVAL_CORPUS_OK);
    CHECK(family.real_heldout == 4 && family.synthetic_heldout == 0);
    CHECK(family.synthetic_only == 0);

    /* Train lookup carries provenance; held-out training access
     * is leakage and leaves the output untouched. */
    CHECK(eval_real_cases_lookup(&corpus, "logic-train-1",
                                 EVAL_CORPUS_PURPOSE_TRAINING,
                                 &descriptor) == EVAL_CORPUS_OK);
    CHECK(strcmp(descriptor.source_author, "Lewis Carroll") == 0);
    CHECK(descriptor.source_year == 1896);
    memset(&descriptor, 0, sizeof(descriptor));
    descriptor.id = "sentinel";
    CHECK(eval_real_cases_lookup(&corpus, "logic-heldout-1",
                                 EVAL_CORPUS_PURPOSE_TRAINING,
                                 &descriptor) ==
          EVAL_CORPUS_ERR_LEAKAGE);
    CHECK(strcmp(descriptor.id, "sentinel") == 0);
    CHECK(eval_real_cases_lookup(&corpus, "no-such-case",
                                 EVAL_CORPUS_PURPOSE_EVALUATION,
                                 &descriptor) ==
          EVAL_CORPUS_ERR_NOT_FOUND);
    CHECK(eval_real_cases_lookup(&corpus, NULL,
                                 EVAL_CORPUS_PURPOSE_EVALUATION,
                                 &descriptor) ==
          EVAL_CORPUS_ERR_INVALID);

    /* Scoring: exact match (trimmed), abstention counted, wrong
     * answer zero, duplicate refused, non-held-out refused. */
    CHECK(eval_real_cases_score_answer(&corpus, "geometry-heldout-3",
                                       "  40 feet ") ==
          EVAL_CORPUS_OK);
    CHECK(eval_real_cases_score_answer(&corpus, "geometry-heldout-3",
                                       "40 feet") ==
          EVAL_CORPUS_ERR_DUPLICATE);
    CHECK(eval_real_cases_score_answer(&corpus, "number-heldout-3",
                                       "abstain") == EVAL_CORPUS_OK);
    CHECK(eval_real_cases_score_answer(&corpus, "logic-heldout-1",
                                       "My poultry are officers") ==
          EVAL_CORPUS_OK);
    CHECK(eval_real_cases_score_answer(&corpus, "logic-train-1",
                                       "Babies cannot manage "
                                       "crocodiles") ==
          EVAL_CORPUS_ERR_INVALID);

    /* Combined corpus: synthetic seed + real cases, sealed. */
    CHECK(eval_corpus_init(&corpus) == EVAL_CORPUS_OK);
    CHECK(eval_real_cases_build(&corpus) == EVAL_CORPUS_OK);
    CHECK(eval_corpus_stats(&corpus, &stats) == EVAL_CORPUS_OK);
    CHECK(stats.families == 8 && stats.cases == 56);
    CHECK(stats.train == 16 && stats.dev == 8);
    CHECK(stats.held_out == 32);
    CHECK(stats.synthetic == 28 && stats.real == 28 && stats.sealed);
    CHECK(eval_corpus_heldout_digest(&corpus) != NULL);
    /* Rebuilding into a non-empty corpus is refused. */
    CHECK(eval_real_cases_build(&corpus) == EVAL_CORPUS_ERR_INVALID);
    CHECK(eval_real_cases_build(NULL) == EVAL_CORPUS_ERR_INVALID);
    CHECK(eval_real_cases_register(NULL) == EVAL_CORPUS_ERR_INVALID);

    if (failures) {
        printf("test_eval_real_cases: %d failures\n", failures);
        return 1;
    }
    printf("test_eval_real_cases: OK\n");
    return 0;
}
