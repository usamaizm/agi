#include "../eval_wire.h"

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

/* Test providers keyed by prompt text. This is a fixture over the
 * public synthetic and real cases, not evidence about any real
 * candidate:
 * the wiring must never hand a provider the expected answer, so
 * the fixture carries its own copy of the answers. */
static const struct {
    const char* prompt_part;
    const char* answer;
} kAnswers[] = {
    {"Can a cat be a mammal", "yes"},
    {"Is X before Z", "yes"},
    {"Is 9 prime", "no"},
    {"What color is it", "blue"},
    {"Which runs first", "C"},
    {"Elapsed minutes", "4"},
    {"retry/restart", "retry"},
    {"stop or continue", "stop"},
    {"Past tense of 'teach'", "taught"},
    {"Which is a noun", "happiness"},
    {"Opposite of 'scarce'", "abundant"},
    {"Comparative of 'good'", "better"},
    {"15% of 200", "30"},
    {"Next prime after 13", "17"},
    {"2^10", "1024"},
    {"sqrt(144)", "12"},
    {"No ducks waltz", "My poultry are not officers"},
    {"fit to serve on a jury. None of your sons",
     "None of your sons are fit to serve on a jury"},
    {"things that are not B", "They are not A"},
    {"three overlapping classes", "8"},
    {"interior angles of a triangle", "2"},
    {"circumscribing cylinder", "2/3"},
    {"shortest distance from spider to fly", "40 feet"},
    {"how many lines parallel", "More than one"},
    {"a^(p-1)", "1"},
    {"quintic equation be solved", "No"},
    {"one-to-one correspondence with the natural", "No"},
    {"proper subset of itself", "Infinite"},
    {"rule of succession", "(n+1)/(n+2)"},
    {"sample frequency of an event", "Its probability"},
    {"A needs 1 more point", "3/4"},
    {"binomial distribution is approximated", "Normal distribution"},
};

enum Mode {
    MODE_PERFECT,
    MODE_ABSTAIN,
    MODE_WRONG,
    MODE_NO_MATH,       /* perfect except math family wrong */
    MODE_ABSTAIN_EACH   /* abstain one case per family, else perfect */
};

typedef struct {
    int mode;
    int calls;
} Provider;

static const char* perfect_answer(const char* prompt) {
    size_t i;
    for (i = 0; i < sizeof(kAnswers) / sizeof(kAnswers[0]); i++) {
        if (strstr(prompt, kAnswers[i].prompt_part))
            return kAnswers[i].answer;
    }
    return NULL;
}

static const char* answer(void* p, const char* family,
                          const char* prompt) {
    Provider* provider = (Provider*)p;
    provider->calls++;
    switch (provider->mode) {
        case MODE_ABSTAIN:
            return NULL;
        case MODE_WRONG:
            return "zzz";
        case MODE_NO_MATH:
            if (strcmp(family, "math") == 0) return "zzz";
            return perfect_answer(prompt);
        case MODE_ABSTAIN_EACH:
            if (strstr(prompt, "Can a cat") ||
                strstr(prompt, "Which runs first") ||
                strstr(prompt, "Past tense") ||
                strstr(prompt, "15% of 200") ||
                strstr(prompt, "No ducks waltz") ||
                strstr(prompt, "interior angles") ||
                strstr(prompt, "a^(p-1)") ||
                strstr(prompt, "rule of succession"))
                return "abstain";
            return perfect_answer(prompt);
        default:
            return perfect_answer(prompt);
    }
}

static int check_pass(void* p) {
    (*(int*)p)++;
    return 1;
}

static int check_fail(void* p) {
    (*(int*)p)++;
    return 0;
}

typedef struct {
    EvalCorpus corpus;
    RsiLoop loop;
    Provider baseline;
    Provider candidate;
    int checks;
    EvalWireConfig config;
    int id;
} Fixture;

static void fixture_init(Fixture* f, int baseline_mode,
                         int candidate_mode) {
    RsiBar bar;
    memset(f, 0, sizeof(*f));
    CHECK(eval_corpus_init(&f->corpus) == EVAL_CORPUS_OK);
    CHECK(eval_real_cases_build(&f->corpus) == EVAL_CORPUS_OK);
    rsi_loop_init(&f->loop);
    memset(&bar, 0, sizeof(bar));
    bar.min_gain = 0.5;
    bar.max_regressions = 0;
    bar.min_heldout_samples = 32;
    bar.require_sandbox_pass = 1;
    f->id = rsi_loop_propose(&f->loop, 0, "eval-wire", "digest-wire",
                             &bar);
    CHECK(f->id > 0);
    f->baseline.mode = baseline_mode;
    f->candidate.mode = candidate_mode;
    memset(&f->config, 0, sizeof(f->config));
    f->config.corpus = &f->corpus;
    f->config.baseline_answer = answer;
    f->config.baseline_ctx = &f->baseline;
    f->config.candidate_answer = answer;
    f->config.candidate_ctx = &f->candidate;
    f->config.build_check = check_pass;
    f->config.test_check = check_pass;
    f->config.sanitizer_check = check_pass;
    f->config.check_ctx = &f->checks;
    f->config.threshold_permille = 500;
    f->config.max_abstain_permille = 500;
    f->config.auto_promote = 1;
    f->config.auto_reject = 1;
}

int main(void) {
    Fixture f;
    EvalWireResult r;
    EvalCaseDescriptor descriptor;

    /* Perfect candidate vs abstaining baseline: both gates pass,
     * promoted, not synthetic-only, digest pinned. */
    fixture_init(&f, MODE_ABSTAIN, MODE_PERFECT);
    CHECK(eval_wire_run(&f.loop, f.id, "digest-wire", &f.config, &r) == 1);
    CHECK(r.final_stage == RSI_STAGE_PROMOTED);
    CHECK(r.exec.heldout_samples == 32);
    CHECK(r.exec.abstentions == 0);
    CHECK(r.exec.regressions == 0);
    CHECK(r.exec.candidate_score == 1.0);
    CHECK(r.exec.baseline_score == 0.0);
    CHECK(r.corpus_scored && r.corpus_verdict_pass);
    CHECK(r.corpus.continuous_permille == 1000);
    CHECK(r.corpus.threshold_rate_permille == 1000);
    CHECK(r.synthetic_only == 0);
    CHECK(r.corpus.synthetic_heldout == 16);
    CHECK(r.corpus.real_heldout == 16);
    CHECK(r.heldout_digest[0] != '\0');
    CHECK(f.baseline.calls == 32 && f.candidate.calls == 32);
    CHECK(f.checks == 3);

    /* Abstaining candidate: abstentions counted in denominator,
     * evaluated-fail, rejected; corpus verdict fails. */
    fixture_init(&f, MODE_PERFECT, MODE_ABSTAIN);
    CHECK(eval_wire_run(&f.loop, f.id, "digest-wire", &f.config, &r) == 1);
    CHECK(r.final_stage == RSI_STAGE_REJECTED);
    CHECK(r.exec.abstentions == 32);
    CHECK(r.exec.candidate_score == 0.0);
    CHECK(r.exec.baseline_score == 1.0);
    CHECK(r.corpus.abstained == 32);
    CHECK(r.corpus.continuous_permille == 0);
    CHECK(!r.corpus_verdict_pass);

    /* Family floor gate: flat gain passes the bar, math family at
     * zero fails the corpus verdict, wiring rejects. */
    fixture_init(&f, MODE_ABSTAIN, MODE_NO_MATH);
    CHECK(eval_wire_run(&f.loop, f.id, "digest-wire", &f.config, &r) == 1);
    CHECK(r.exec.candidate_score == 0.875);
    CHECK(r.corpus.families_below_floor == 1);
    CHECK(!r.corpus_verdict_pass);
    CHECK(r.final_stage == RSI_STAGE_REJECTED);

    /* Counted abstention within cap: one per family, continuous
     * 750 everywhere, still promotable over a wrong baseline. */
    fixture_init(&f, MODE_WRONG, MODE_ABSTAIN_EACH);
    CHECK(eval_wire_run(&f.loop, f.id, "digest-wire", &f.config, &r) == 1);
    CHECK(r.exec.abstentions == 8);
    CHECK(r.exec.candidate_score == 0.75);
    CHECK(r.corpus.continuous_permille == 750);
    CHECK(r.corpus.answered_permille == 1000);
    CHECK(r.corpus_verdict_pass);
    CHECK(r.final_stage == RSI_STAGE_PROMOTED);

    /* Dirty outcomes refuse before any callback. */
    fixture_init(&f, MODE_ABSTAIN, MODE_PERFECT);
    CHECK(eval_cases_score_answer(&f.corpus, "math-heldout-1", "30") ==
          EVAL_CORPUS_OK);
    CHECK(eval_wire_run(&f.loop, f.id, "digest-wire", &f.config, &r) == -1);
    CHECK(f.candidate.calls == 0 && f.checks == 0);
    CHECK(rsi_loop_get(&f.loop, f.id)->stage == RSI_STAGE_PROPOSED);
    /* Clearing outcomes makes the same corpus runnable again. */
    CHECK(eval_corpus_clear_outcomes(&f.corpus) == EVAL_CORPUS_OK);
    CHECK(eval_wire_run(&f.loop, f.id, "digest-wire", &f.config, &r) == 1);
    CHECK(r.final_stage == RSI_STAGE_PROMOTED);

    /* Prior leakage refuses before any callback. */
    fixture_init(&f, MODE_ABSTAIN, MODE_PERFECT);
    CHECK(eval_cases_lookup(&f.corpus, "math-heldout-1",
                            EVAL_CORPUS_PURPOSE_TRAINING,
                            &descriptor) == EVAL_CORPUS_ERR_LEAKAGE);
    CHECK(eval_wire_run(&f.loop, f.id, "digest-wire", &f.config, &r) == -1);
    CHECK(f.candidate.calls == 0 && f.checks == 0);

    /* Sandbox gate: failing check rejects before evaluation and
     * leaves corpus outcomes untouched. */
    fixture_init(&f, MODE_ABSTAIN, MODE_PERFECT);
    f.config.test_check = check_fail;
    CHECK(eval_wire_run(&f.loop, f.id, "digest-wire", &f.config, &r) == 0);
    CHECK(r.final_stage == RSI_STAGE_REJECTED);
    CHECK(!r.exec.evaluation_ran && !r.corpus_scored);
    CHECK(f.candidate.calls == 0);
    CHECK(eval_corpus_score(&f.corpus, 500, 500, &r.corpus) ==
          EVAL_CORPUS_OK);
    CHECK(r.corpus.missing == 32);

    /* Digest mismatch: fail-closed, no provider calls. */
    fixture_init(&f, MODE_ABSTAIN, MODE_PERFECT);
    CHECK(eval_wire_run(&f.loop, f.id, "digest-other", &f.config, &r) ==
          -1);
    CHECK(f.candidate.calls == 0 && f.baseline.calls == 0);
    CHECK(rsi_loop_get(&f.loop, f.id)->stage == RSI_STAGE_PROPOSED);

    /* Unsealed corpus refuses. */
    fixture_init(&f, MODE_ABSTAIN, MODE_PERFECT);
    CHECK(eval_corpus_init(&f.corpus) == EVAL_CORPUS_OK);
    CHECK(eval_wire_run(&f.loop, f.id, "digest-wire", &f.config, &r) == -1);
    CHECK(f.candidate.calls == 0);

    if (failures) {
        printf("test_eval_wire: %d failures\n", failures);
        return 1;
    }
    printf("test_eval_wire: OK\n");
    return 0;
}
