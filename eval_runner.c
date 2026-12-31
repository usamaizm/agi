#include "eval_runner.h"

#include "eval_cases.h"
#include "eval_real_cases.h"

#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

const char* eval_runner_abstain(void* ctx, const char* family,
                                const char* prompt) {
    (void)ctx;
    (void)family;
    (void)prompt;
    return NULL;
}

/* Look up a held-out descriptor through the evaluation gate.
 * Only family + prompt reach a callback provider; the expected
 * answer stays inside the scoring functions. */
static int lookup_heldout(EvalCorpus* corpus, const char* id,
                          EvalCaseDescriptor* out) {
    EvalRealCaseDescriptor real;
    int status = eval_cases_lookup(corpus, id,
                                   EVAL_CORPUS_PURPOSE_EVALUATION, out);
    if (status == EVAL_CORPUS_OK) return 0;
    if (status != EVAL_CORPUS_ERR_NOT_FOUND) return -1;
    if (eval_real_cases_lookup(corpus, id,
                               EVAL_CORPUS_PURPOSE_EVALUATION,
                               &real) != EVAL_CORPUS_OK)
        return -1;
    out->id = real.id;
    out->family = real.family;
    out->split = real.split;
    out->prompt = real.prompt;
    out->expected = real.expected;
    return 0;
}

static int score_answer(EvalCorpus* corpus, const char* id,
                        const char* answer) {
    int status = eval_cases_score_answer(corpus, id, answer);
    if (status != EVAL_CORPUS_ERR_NOT_FOUND) return status;
    return eval_real_cases_score_answer(corpus, id, answer);
}

static int valid_run_args(int threshold_permille, int max_abstain_permille,
                          const EvalRunnerResult* result) {
    return result && threshold_permille >= 0 &&
           threshold_permille <= 1000 && max_abstain_permille >= 0 &&
           max_abstain_permille <= 1000;
}

/* Build the combined corpus, validate the answer set (when
 * given) against its held-out split before scoring anything,
 * then score every held-out case exactly once. */
static int run_combined(EvalRunnerAnswerFn answer_fn, void* ctx,
                        const EvalRunnerAnswer* answers, int count,
                        int threshold_permille, int max_abstain_permille,
                        EvalRunnerResult* result) {
    EvalCorpus corpus;
    EvalRunnerResult local;
    const char* digest;
    int i;
    int j;

    if (!valid_run_args(threshold_permille, max_abstain_permille, result))
        return -1;
    if (answers) {
        if (count < 0 || count > EVAL_RUNNER_MAX_ANSWERS) return -1;
    } else if (!answer_fn || count != 0) {
        return -1;
    }

    if (eval_corpus_init(&corpus) != EVAL_CORPUS_OK) return -1;
    if (eval_real_cases_build(&corpus) != EVAL_CORPUS_OK) return -1;
    digest = eval_corpus_heldout_digest(&corpus);
    if (!digest) return -1;

    if (answers) {
        for (i = 0; i < count; i++) {
            int held_out = 0;
            if (!answers[i].id || !answers[i].id[0] ||
                strlen(answers[i].id) >= EVAL_CORPUS_ID_MAX)
                return -1;
            for (j = 0; j < i; j++) {
                if (strcmp(answers[j].id, answers[i].id) == 0) return -1;
            }
            for (j = 0; j < corpus.case_count; j++) {
                if (corpus.cases[j].split ==
                        EVAL_CORPUS_SPLIT_HELD_OUT &&
                    strcmp(corpus.cases[j].id, answers[i].id) == 0)
                    held_out = 1;
            }
            if (!held_out) return -1;
        }
    }

    for (i = 0; i < corpus.case_count; i++) {
        EvalCaseDescriptor descriptor;
        const char* answer = NULL;
        if (corpus.cases[i].split != EVAL_CORPUS_SPLIT_HELD_OUT) continue;
        if (lookup_heldout(&corpus, corpus.cases[i].id, &descriptor) != 0)
            return -1;
        if (answers) {
            for (j = 0; j < count; j++) {
                if (strcmp(answers[j].id, descriptor.id) == 0)
                    answer = answers[j].answer;
            }
        } else {
            answer = answer_fn(ctx, descriptor.family, descriptor.prompt);
        }
        /* Exact match 1000, mismatch 0, NULL/empty/"abstain" a
         * counted abstention scoring 0 in the denominator. */
        if (score_answer(&corpus, descriptor.id, answer) !=
            EVAL_CORPUS_OK)
            return -1;
    }

    memset(&local, 0, sizeof(local));
    if (eval_corpus_stats(&corpus, &local.stats) != EVAL_CORPUS_OK)
        return -1;
    if (eval_corpus_score(&corpus, threshold_permille,
                          max_abstain_permille, &local.report) !=
        EVAL_CORPUS_OK)
        return -1;
    strncpy(local.heldout_digest, digest,
            sizeof(local.heldout_digest) - 1);
    local.family_count = corpus.family_count;
    for (i = 0; i < corpus.family_count; i++) {
        strncpy(local.family_names[i], corpus.families[i].name,
                EVAL_CORPUS_NAME_MAX - 1);
        if (eval_corpus_family_report(&corpus, corpus.families[i].name,
                                      threshold_permille,
                                      &local.families[i]) !=
            EVAL_CORPUS_OK)
            return -1;
    }
    *result = local;
    return 0;
}

int eval_runner_run_combined(EvalRunnerAnswerFn answer, void* ctx,
                             int threshold_permille,
                             int max_abstain_permille,
                             EvalRunnerResult* result) {
    if (!answer) return -1;
    return run_combined(answer, ctx, NULL, 0, threshold_permille,
                        max_abstain_permille, result);
}

int eval_runner_run_combined_answers(const EvalRunnerAnswer* answers,
                                     int count, int threshold_permille,
                                     int max_abstain_permille,
                                     EvalRunnerResult* result) {
    if (!answers && count != 0) return -1;
    if (!answers) {
        /* No answers supplied: every case abstains, counted. */
        return run_combined(eval_runner_abstain, NULL, NULL, 0,
                            threshold_permille, max_abstain_permille,
                            result);
    }
    return run_combined(NULL, NULL, answers, count, threshold_permille,
                        max_abstain_permille, result);
}

static char* trim(char* text) {
    char* end;
    while (*text && isspace((unsigned char)*text)) text++;
    end = text + strlen(text);
    while (end > text && isspace((unsigned char)end[-1])) end--;
    *end = '\0';
    return text;
}

int eval_runner_load_answers(const char* path, EvalRunnerAnswerSet* out) {
    EvalRunnerAnswerSet local;
    char line[512];
    FILE* file;
    int i;

    if (!path || !path[0] || !out) return -1;
    file = fopen(path, "r");
    if (!file) return -1;
    memset(&local, 0, sizeof(local));
    while (fgets(line, sizeof(line), file)) {
        size_t len = strlen(line);
        char* text;
        char* equals;
        char* id;
        char* answer;
        if (len == sizeof(line) - 1 && line[len - 1] != '\n' &&
            !feof(file)) {
            fclose(file);
            return -1; /* line too long; never truncate silently */
        }
        text = trim(line);
        if (!text[0] || text[0] == '#') continue;
        equals = strchr(text, '=');
        if (!equals) {
            fclose(file);
            return -1;
        }
        *equals = '\0';
        id = trim(text);
        answer = trim(equals + 1);
        if (!id[0] || strlen(id) >= EVAL_CORPUS_ID_MAX ||
            strlen(answer) >= EVAL_RUNNER_ANSWER_MAX ||
            local.count >= EVAL_RUNNER_MAX_ANSWERS) {
            fclose(file);
            return -1;
        }
        for (i = 0; i < local.count; i++) {
            if (strcmp(local.ids[i], id) == 0) {
                fclose(file);
                return -1;
            }
        }
        memcpy(local.ids[local.count], id, strlen(id) + 1);
        memcpy(local.answers[local.count], answer, strlen(answer) + 1);
        local.count++;
    }
    if (ferror(file)) {
        fclose(file);
        return -1;
    }
    fclose(file);
    for (i = 0; i < local.count; i++) {
        local.entries[i].id = local.ids[i];
        local.entries[i].answer = local.answers[i];
    }
    /* Entries must point into *out, not the local copy. */
    *out = local;
    for (i = 0; i < out->count; i++) {
        out->entries[i].id = out->ids[i];
        out->entries[i].answer = out->answers[i];
    }
    return 0;
}
