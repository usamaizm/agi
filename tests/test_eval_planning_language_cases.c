#include "../eval_planning_language_cases.h"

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
    EvalCorpusReport report;
    EvalCorpusFamilyReport family;
    EvalPlanningLanguageDescriptor descriptor;
    EvalPlanningLanguageProvenance provenance;
    char digest[EVAL_CORPUS_DIGEST_HEX];
    int i;
    int train = 0;
    int dev = 0;
    int held_out = 0;
    int synthetic = 0;
    int real = 0;

    /* The static table validates: split/origin counts, unique
     * ids/prompts, complete provenance, real year bound,
     * synthetic self-labelling. */
    CHECK(eval_planning_language_cases_validate() ==
          EVAL_CORPUS_OK);
    for (i = 0; i < EVAL_PLANNING_LANGUAGE_TOTAL; i++) {
        CHECK(eval_planning_language_cases_provenance_at(
                  i, &provenance) == EVAL_CORPUS_OK);
        CHECK(provenance.id && provenance.id[0]);
        CHECK(provenance.source_author &&
              provenance.source_author[0]);
        CHECK(provenance.source_title &&
              provenance.source_title[0]);
        CHECK(provenance.provenance_basis &&
              provenance.provenance_basis[0]);
        CHECK(provenance.adaptation && provenance.adaptation[0]);
        if (provenance.origin == EVAL_CORPUS_ORIGIN_REAL) {
            real++;
            CHECK(provenance.source_year <=
                  EVAL_PLANNING_LANGUAGE_MAX_SOURCE_YEAR);
        } else {
            synthetic++;
            CHECK(provenance.origin ==
                  EVAL_CORPUS_ORIGIN_SYNTHETIC);
            CHECK(strstr(provenance.provenance_basis,
                         "Synthetic") != NULL);
        }
        if (provenance.split == EVAL_CORPUS_SPLIT_TRAIN) train++;
        if (provenance.split == EVAL_CORPUS_SPLIT_DEV) dev++;
        if (provenance.split == EVAL_CORPUS_SPLIT_HELD_OUT)
            held_out++;
    }
    CHECK(train == 4);
    CHECK(dev == 2);
    CHECK(held_out == 8);
    CHECK(synthetic == 6);
    CHECK(real == 8);
    CHECK(eval_planning_language_cases_provenance_at(
              EVAL_PLANNING_LANGUAGE_TOTAL, &provenance) ==
          EVAL_CORPUS_ERR_INVALID);
    CHECK(eval_planning_language_cases_provenance_at(-1, NULL) ==
          EVAL_CORPUS_ERR_INVALID);

    /* Build seals both families with a pinned held-out digest. */
    CHECK(eval_corpus_init(&corpus) == EVAL_CORPUS_OK);
    CHECK(eval_planning_language_cases_build(&corpus) ==
          EVAL_CORPUS_OK);
    CHECK(eval_corpus_stats(&corpus, &stats) == EVAL_CORPUS_OK);
    CHECK(stats.families == 2);
    CHECK(stats.cases == EVAL_PLANNING_LANGUAGE_TOTAL);
    CHECK(stats.train == 4);
    CHECK(stats.dev == 2);
    CHECK(stats.held_out == 8);
    CHECK(stats.synthetic == 6);
    CHECK(stats.real == 8);
    CHECK(stats.sealed == 1);
    CHECK(eval_corpus_heldout_digest(&corpus) != NULL);
    memcpy(digest, eval_corpus_heldout_digest(&corpus),
           sizeof(digest));
    CHECK(strlen(digest) == 16);
    /* Rebuilding into a non-empty corpus is refused. */
    CHECK(eval_planning_language_cases_build(&corpus) ==
          EVAL_CORPUS_ERR_INVALID);
    CHECK(eval_planning_language_cases_register(NULL) ==
          EVAL_CORPUS_ERR_INVALID);

    /* Train/dev access is open for training; held-out training
     * access is leakage, refused, output untouched. */
    CHECK(eval_planning_language_cases_lookup(
              &corpus, "planning-train-2",
              EVAL_CORPUS_PURPOSE_TRAINING, &descriptor) ==
          EVAL_CORPUS_OK);
    CHECK(descriptor.origin == EVAL_CORPUS_ORIGIN_REAL);
    CHECK(strcmp(descriptor.expected, "7") == 0);
    memset(&descriptor, 0, sizeof(descriptor));
    descriptor.id = "sentinel";
    CHECK(eval_planning_language_cases_lookup(
              &corpus, "language-heldout-1",
              EVAL_CORPUS_PURPOSE_TRAINING, &descriptor) ==
          EVAL_CORPUS_ERR_LEAKAGE);
    CHECK(strcmp(descriptor.id, "sentinel") == 0);
    CHECK(eval_planning_language_cases_lookup(
              &corpus, "no-such-case",
              EVAL_CORPUS_PURPOSE_EVALUATION, &descriptor) ==
          EVAL_CORPUS_ERR_NOT_FOUND);

    /* Score every held-out case: exact answers pass, one wrong
     * answer scores 0, abstentions are counted per family and
     * stay in the denominator. */
    CHECK(eval_planning_language_cases_score_answer(
              &corpus, "planning-heldout-1", " 7 ") ==
          EVAL_CORPUS_OK);
    CHECK(eval_planning_language_cases_score_answer(
              &corpus, "planning-heldout-2", "Yes") ==
          EVAL_CORPUS_OK);
    CHECK(eval_planning_language_cases_score_answer(
              &corpus, "planning-heldout-3", "abstain") ==
          EVAL_CORPUS_OK);
    CHECK(eval_planning_language_cases_score_answer(
              &corpus, "planning-heldout-4", NULL) ==
          EVAL_CORPUS_OK);
    CHECK(eval_planning_language_cases_score_answer(
              &corpus, "language-heldout-1", "Sanskrit") ==
          EVAL_CORPUS_OK);
    CHECK(eval_planning_language_cases_score_answer(
              &corpus, "language-heldout-2", "A signified") ==
          EVAL_CORPUS_OK);
    CHECK(eval_planning_language_cases_score_answer(
              &corpus, "language-heldout-3", "na-velek") ==
          EVAL_CORPUS_OK);
    CHECK(eval_planning_language_cases_score_answer(
              &corpus, "language-heldout-4",
              "An activity (energeia)") == EVAL_CORPUS_OK);
    /* A second outcome for one case is a duplicate; scoring a
     * train case is refused. */
    CHECK(eval_planning_language_cases_score_answer(
              &corpus, "planning-heldout-1", "7") ==
          EVAL_CORPUS_ERR_DUPLICATE);
    CHECK(eval_planning_language_cases_score_answer(
              &corpus, "planning-train-1", "A-to-table, B-to-C") ==
          EVAL_CORPUS_ERR_INVALID);

    CHECK(eval_corpus_family_report(&corpus, "planning", 500,
                                    &family) == EVAL_CORPUS_OK);
    CHECK(family.held_out == 4);
    CHECK(family.answered == 2);
    CHECK(family.abstained == 2);
    CHECK(family.missing == 0);
    /* (1000 + 0 + 0 + 0) / 4: abstentions in the denominator. */
    CHECK(family.continuous_permille == 250);
    CHECK(family.synthetic_heldout == 1);
    CHECK(family.real_heldout == 3);
    CHECK(family.synthetic_only == 0);
    CHECK(family.floor_met == 0);

    CHECK(eval_corpus_family_report(&corpus, "language", 500,
                                    &family) == EVAL_CORPUS_OK);
    CHECK(family.held_out == 4);
    CHECK(family.answered == 4);
    CHECK(family.abstained == 0);
    CHECK(family.continuous_permille == 1000);
    CHECK(family.synthetic_heldout == 1);
    CHECK(family.real_heldout == 3);
    CHECK(family.floor_met == 1);

    /* The earlier leakage attempt poisons the verdict even
     * though every outcome is recorded. */
    CHECK(eval_corpus_score(&corpus, 500, 1000, &report) ==
          EVAL_CORPUS_OK);
    CHECK(report.held_out == 8);
    CHECK(report.answered == 6);
    CHECK(report.abstained == 2);
    CHECK(report.missing == 0);
    CHECK(report.synthetic_heldout == 2);
    CHECK(report.real_heldout == 6);
    CHECK(report.leakage_count == 1);
    CHECK(report.verdict_pass == 0);

    /* A fresh corpus with no leakage and all exact answers
     * passes; clearing outcomes keeps leakage history. */
    CHECK(eval_corpus_init(&corpus) == EVAL_CORPUS_OK);
    CHECK(eval_planning_language_cases_build(&corpus) ==
          EVAL_CORPUS_OK);
    CHECK(strcmp(eval_corpus_heldout_digest(&corpus), digest) ==
          0);
    for (i = 0; i < EVAL_PLANNING_LANGUAGE_TOTAL; i++) {
        CHECK(eval_planning_language_cases_provenance_at(
                  i, &provenance) == EVAL_CORPUS_OK);
        if (provenance.split != EVAL_CORPUS_SPLIT_HELD_OUT)
            continue;
        CHECK(eval_planning_language_cases_lookup(
                  &corpus, provenance.id,
                  EVAL_CORPUS_PURPOSE_EVALUATION, &descriptor) ==
              EVAL_CORPUS_OK);
        CHECK(eval_planning_language_cases_score_answer(
                  &corpus, provenance.id, descriptor.expected) ==
              EVAL_CORPUS_OK);
    }
    CHECK(eval_corpus_score(&corpus, 500, 0, &report) ==
          EVAL_CORPUS_OK);
    CHECK(report.continuous_permille == 1000);
    CHECK(report.threshold_rate_permille == 1000);
    CHECK(report.abstained == 0);
    CHECK(report.leakage_count == 0);
    CHECK(report.verdict_pass == 1);

    if (failures) {
        printf("test_eval_planning_language_cases: %d failure(s)\n",
               failures);
        return 1;
    }
    printf("test_eval_planning_language_cases: OK\n");
    return 0;
}
