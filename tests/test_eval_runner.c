#include "eval_runner.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#define CHECK(cond) assert(cond)

static int provider_calls;

static const char* wrong_answer(void* ctx, const char* family,
                                const char* prompt) {
    (void)ctx;
    CHECK(family && family[0]);
    CHECK(prompt && prompt[0]);
    provider_calls++;
    return "definitely wrong";
}

int main(void) {
    EvalRunnerResult result;
    EvalRunnerAnswerSet set;
    FILE* file;
    int i;
    int family_held_out = 0;

    /* Abstain provider (the shipped binary's default): every
     * held-out case abstains, counted in the denominator. */
    memset(&result, 0, sizeof(result));
    CHECK(eval_runner_run_combined(eval_runner_abstain, NULL, 1000, 0,
                                   &result) == 0);
    CHECK(result.stats.families == 8 && result.stats.cases == 56);
    CHECK(result.stats.held_out == 32);
    CHECK(result.report.held_out == 32);
    CHECK(result.report.answered == 0);
    CHECK(result.report.abstained == 32);
    CHECK(result.report.missing == 0);
    CHECK(result.report.continuous_permille == 0);
    CHECK(result.report.answered_permille == -1);
    CHECK(result.report.threshold_pass == 0);
    CHECK(result.report.synthetic_heldout == 16);
    CHECK(result.report.real_heldout == 16);
    CHECK(result.report.leakage_count == 0);
    CHECK(result.report.verdict_pass == 0);
    CHECK(result.heldout_digest[0] != '\0');
    CHECK(result.family_count == 8);
    for (i = 0; i < result.family_count; i++) {
        CHECK(result.family_names[i][0] != '\0');
        CHECK(result.families[i].held_out == 4);
        CHECK(result.families[i].abstained == 4);
        CHECK(result.families[i].floor_met == 0);
        family_held_out += result.families[i].held_out;
    }
    CHECK(family_held_out == 32);

    /* Callback provider is consulted once per held-out case and
     * wrong answers score 0 without becoming abstentions. */
    provider_calls = 0;
    CHECK(eval_runner_run_combined(wrong_answer, NULL, 1000, 1000,
                                   &result) == 0);
    CHECK(provider_calls == 32);
    CHECK(result.report.answered == 32);
    CHECK(result.report.abstained == 0);
    CHECK(result.report.continuous_permille == 0);
    CHECK(result.report.verdict_pass == 0);

    /* Answer set: one exact (synthetic), one exact (real), one
     * explicit abstention; the other 29 abstain by omission. */
    {
        EvalRunnerAnswer answers[] = {
            {"reasoning-heldout-1", "yes"},
            {"logic-heldout-1", "My poultry are not officers"},
            {"math-heldout-1", "abstain"},
        };
        CHECK(eval_runner_run_combined_answers(answers, 3, 1000, 1000,
                                               &result) == 0);
        CHECK(result.report.answered == 2);
        CHECK(result.report.abstained == 30);
        CHECK(result.report.missing == 0);
        CHECK(result.report.threshold_pass == 2);
        /* 2 exact of 32 held-out, abstentions in denominator. */
        CHECK(result.report.continuous_permille == 62);
        CHECK(result.report.answered_permille == 1000);
    }

    /* No answers at all: all abstain, counted. */
    CHECK(eval_runner_run_combined_answers(NULL, 0, 1000, 0, &result) ==
          0);
    CHECK(result.report.abstained == 32);

    /* Fail-closed: unknown / non-held-out / duplicate ids and bad
     * arguments reject before scoring, result untouched. */
    {
        EvalRunnerAnswer unknown[] = {{"no-such-case", "x"}};
        EvalRunnerAnswer train[] = {{"logic-train-1", "x"}};
        EvalRunnerAnswer duplicate[] = {{"math-heldout-1", "30"},
                                        {"math-heldout-1", "30"}};
        memset(&result, 0x5a, sizeof(result));
        CHECK(eval_runner_run_combined_answers(unknown, 1, 1000, 0,
                                               &result) == -1);
        CHECK(eval_runner_run_combined_answers(train, 1, 1000, 0,
                                               &result) == -1);
        CHECK(eval_runner_run_combined_answers(duplicate, 2, 1000, 0,
                                               &result) == -1);
        CHECK(eval_runner_run_combined_answers(NULL, 1, 1000, 0,
                                               &result) == -1);
        CHECK(eval_runner_run_combined(NULL, NULL, 1000, 0, &result) ==
              -1);
        CHECK(eval_runner_run_combined(eval_runner_abstain, NULL, 1001,
                                       0, &result) == -1);
        CHECK(eval_runner_run_combined(eval_runner_abstain, NULL, 1000,
                                       -1, &result) == -1);
        CHECK(result.report.held_out == 0x5a5a5a5a);
    }

    /* Answer-file loader: comments, blanks, '=' in the answer,
     * trimming; entries point into the loaded set. */
    file = fopen("tests/test_eval_runner_answers.tmp", "w");
    CHECK(file != NULL);
    fputs("# candidate answers\n\n", file);
    fputs("  reasoning-heldout-1 = yes  \n", file);
    fputs("math-heldout-1 = 30\n", file);
    fclose(file);
    memset(&set, 0, sizeof(set));
    CHECK(eval_runner_load_answers(
              "tests/test_eval_runner_answers.tmp", &set) == 0);
    CHECK(set.count == 2);
    CHECK(strcmp(set.entries[0].id, "reasoning-heldout-1") == 0);
    CHECK(strcmp(set.entries[0].answer, "yes") == 0);
    CHECK(set.entries[0].id == set.ids[0]);
    CHECK(eval_runner_run_combined_answers(set.entries, set.count, 1000,
                                           1000, &result) == 0);
    CHECK(result.report.answered == 2);
    CHECK(result.report.abstained == 30);
    remove("tests/test_eval_runner_answers.tmp");

    /* Loader rejects malformed lines, duplicates, missing files,
     * leaving the output untouched. */
    file = fopen("tests/test_eval_runner_answers.tmp", "w");
    CHECK(file != NULL);
    fputs("math-heldout-1 30\n", file);
    fclose(file);
    memset(&set, 0x5a, sizeof(set));
    CHECK(eval_runner_load_answers(
              "tests/test_eval_runner_answers.tmp", &set) == -1);
    CHECK(set.count == 0x5a5a5a5a);
    file = fopen("tests/test_eval_runner_answers.tmp", "w");
    CHECK(file != NULL);
    fputs("math-heldout-1 = 30\nmath-heldout-1 = 30\n", file);
    fclose(file);
    CHECK(eval_runner_load_answers(
              "tests/test_eval_runner_answers.tmp", &set) == -1);
    remove("tests/test_eval_runner_answers.tmp");
    CHECK(eval_runner_load_answers("tests/no-such-answers.tmp", &set) ==
          -1);
    CHECK(eval_runner_load_answers(NULL, &set) == -1);

    printf("test_eval_runner: OK\n");
    return 0;
}
