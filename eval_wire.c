#include "eval_wire.h"

#include <ctype.h>
#include <stddef.h>
#include <string.h>

typedef struct {
    const EvalWireConfig* config;
    char heldout_ids[EVAL_CORPUS_MAX_CASES][EVAL_CORPUS_ID_MAX];
    int heldout_count;
    int error; /* a scoring callback hit an internal failure */
} WireCtx;

static int answer_is_abstention(const char* answer) {
    const char* p;
    if (!answer) return 1;
    p = answer;
    while (*p && isspace((unsigned char)*p)) p++;
    if (*p == '\0') return 1;
    return strcmp(p, "abstain") == 0;
}

/* Same trimmed exact-match rule as eval_cases_score_answer, used
 * for the baseline, whose answers are compared but not recorded. */
static int answer_matches(const char* answer, const char* expected) {
    const char* start = answer;
    const char* end;
    size_t len;
    while (*start && isspace((unsigned char)*start)) start++;
    end = start + strlen(start);
    while (end > start && isspace((unsigned char)end[-1])) end--;
    len = (size_t)(end - start);
    return len == strlen(expected) && strncmp(start, expected, len) == 0;
}

static int check_build(void* ctx) {
    WireCtx* wire = (WireCtx*)ctx;
    return wire->config->build_check &&
           wire->config->build_check(wire->config->check_ctx);
}

static int check_test(void* ctx) {
    WireCtx* wire = (WireCtx*)ctx;
    return wire->config->test_check &&
           wire->config->test_check(wire->config->check_ctx);
}

static int check_sanitizer(void* ctx) {
    WireCtx* wire = (WireCtx*)ctx;
    return wire->config->sanitizer_check &&
           wire->config->sanitizer_check(wire->config->check_ctx);
}

/* Look up the held-out descriptor through the evaluation gate.
 * Only family + prompt reach the provider; expected stays here. */
static int lookup_heldout(WireCtx* wire, int case_id,
                          EvalCaseDescriptor* out) {
    EvalRealCaseDescriptor real;
    int status;
    if (case_id < 0 || case_id >= wire->heldout_count) return 0;
    status = eval_cases_lookup(wire->config->corpus,
                               wire->heldout_ids[case_id],
                               EVAL_CORPUS_PURPOSE_EVALUATION, out);
    if (status == EVAL_CORPUS_OK) return 1;
    if (status != EVAL_CORPUS_ERR_NOT_FOUND) return 0;
    /* Not a synthetic case: try the real public-domain cases.
     * Only family + prompt reach the provider either way. */
    if (eval_real_cases_lookup(wire->config->corpus,
                               wire->heldout_ids[case_id],
                               EVAL_CORPUS_PURPOSE_EVALUATION,
                               &real) != EVAL_CORPUS_OK)
        return 0;
    out->id = real.id;
    out->family = real.family;
    out->split = real.split;
    out->prompt = real.prompt;
    out->expected = real.expected;
    return 1;
}

static int score_answer(WireCtx* wire, const char* id,
                        const char* answer) {
    int status = eval_cases_score_answer(wire->config->corpus, id,
                                         answer);
    if (status != EVAL_CORPUS_ERR_NOT_FOUND) return status;
    return eval_real_cases_score_answer(wire->config->corpus, id,
                                        answer);
}

static int score_baseline(void* ctx, int case_id, double* score_out) {
    WireCtx* wire = (WireCtx*)ctx;
    EvalCaseDescriptor descriptor;
    const char* answer;
    if (!lookup_heldout(wire, case_id, &descriptor)) {
        wire->error = 1;
        return 0;
    }
    answer = wire->config->baseline_answer(wire->config->baseline_ctx,
                                           descriptor.family,
                                           descriptor.prompt);
    if (answer_is_abstention(answer)) return 0;
    *score_out = answer_matches(answer, descriptor.expected) ? 1.0 : 0.0;
    return 1;
}

static int score_candidate(void* ctx, int case_id, double* score_out) {
    WireCtx* wire = (WireCtx*)ctx;
    EvalCaseDescriptor descriptor;
    const char* answer;
    int i;
    if (!lookup_heldout(wire, case_id, &descriptor)) {
        wire->error = 1;
        return 0;
    }
    answer = wire->config->candidate_answer(wire->config->candidate_ctx,
                                            descriptor.family,
                                            descriptor.prompt);
    /* Record into the corpus: exact match 1000, mismatch 0,
     * abstention counted. The recorded outcome is the score. */
    if (score_answer(wire, descriptor.id,
                                answer) != EVAL_CORPUS_OK) {
        wire->error = 1;
        return 0;
    }
    for (i = 0; i < wire->config->corpus->case_count; i++) {
        const EvalCorpusCase* recorded = &wire->config->corpus->cases[i];
        if (strcmp(recorded->id, descriptor.id) != 0) continue;
        if (recorded->outcome == EVAL_CORPUS_OUTCOME_ABSTAINED) return 0;
        if (recorded->outcome == EVAL_CORPUS_OUTCOME_SCORED) {
            *score_out = recorded->score_permille / 1000.0;
            return 1;
        }
        break;
    }
    wire->error = 1;
    return 0;
}

int eval_wire_run(RsiLoop* loop, int id, const char* candidate_digest,
                  const EvalWireConfig* config, EvalWireResult* result) {
    EvalWireResult local;
    WireCtx wire;
    RsiCandidate candidate;
    RsiExecOptions options;
    EvalCorpusStats stats;
    int case_ids[EVAL_CORPUS_MAX_CASES];
    const char* digest;
    int i;
    int run_status;

    memset(&local, 0, sizeof(local));
    if (result) memset(result, 0, sizeof(*result));
    if (!loop || !candidate_digest || !config || !config->corpus ||
        !config->baseline_answer || !config->candidate_answer ||
        config->threshold_permille < 0 ||
        config->threshold_permille > 1000 ||
        config->max_abstain_permille < 0 ||
        config->max_abstain_permille > 1000)
        return -1;
    if (eval_corpus_stats(config->corpus, &stats) != EVAL_CORPUS_OK ||
        !stats.sealed || stats.held_out <= 0 ||
        stats.held_out > EVAL_CORPUS_MAX_CASES ||
        config->corpus->leakage_count > 0)
        return -1;
    digest = eval_corpus_heldout_digest(config->corpus);
    if (!digest) return -1;

    /* Enumerate the held-out split and refuse dirty outcomes
     * before any callback runs, so a run never half-records. */
    memset(&wire, 0, sizeof(wire));
    wire.config = config;
    for (i = 0; i < config->corpus->case_count; i++) {
        const EvalCorpusCase* entry = &config->corpus->cases[i];
        if (entry->split != EVAL_CORPUS_SPLIT_HELD_OUT) continue;
        if (entry->outcome != EVAL_CORPUS_OUTCOME_MISSING) return -1;
        if (wire.heldout_count >= EVAL_CORPUS_MAX_CASES) return -1;
        strncpy(wire.heldout_ids[wire.heldout_count], entry->id,
                EVAL_CORPUS_ID_MAX - 1);
        case_ids[wire.heldout_count] = wire.heldout_count;
        wire.heldout_count++;
    }
    if (wire.heldout_count != stats.held_out) return -1;
    strncpy(local.heldout_digest, digest,
            sizeof(local.heldout_digest) - 1);

    memset(&candidate, 0, sizeof(candidate));
    candidate.candidate_digest = candidate_digest;
    candidate.build_check = check_build;
    candidate.test_check = check_test;
    candidate.sanitizer_check = check_sanitizer;
    candidate.baseline_score = score_baseline;
    candidate.candidate_score = score_candidate;
    candidate.ctx = &wire;

    /* Promotion is decided here, after the corpus verdict, so the
     * executor must not auto-promote on the bar alone. */
    memset(&options, 0, sizeof(options));
    options.auto_promote = 0;
    options.auto_reject = config->auto_reject;

    run_status = rsi_exec_run(loop, id, &candidate, case_ids,
                              wire.heldout_count, &options, &local.exec);
    local.final_stage = local.exec.final_stage;
    if (run_status != 1) {
        if (result) *result = local;
        return run_status;
    }
    if (wire.error) {
        /* A scoring callback failed internally; the executor has
         * recorded an evaluation over abstention-shaped holes.
         * Reject rather than let it stand as a pass. */
        rsi_loop_reject(loop, id);
        local.final_stage = rsi_loop_get(loop, id)->stage;
        if (result) *result = local;
        return -1;
    }

    if (eval_corpus_score(config->corpus, config->threshold_permille,
                          config->max_abstain_permille,
                          &local.corpus) != EVAL_CORPUS_OK) {
        rsi_loop_reject(loop, id);
        local.final_stage = rsi_loop_get(loop, id)->stage;
        if (result) *result = local;
        return -1;
    }
    local.corpus_scored = 1;
    local.corpus_verdict_pass = local.corpus.verdict_pass;
    local.synthetic_only = local.corpus.synthetic_heldout ==
                               local.corpus.held_out &&
                           local.corpus.real_heldout == 0;

    if (rsi_loop_get(loop, id)->stage == RSI_STAGE_EVALUATED_PASS) {
        if (!local.corpus_verdict_pass) {
            /* Bar passed but corpus verdict failed (family floor,
             * abstention cap, missing, leakage): reject, never
             * promote, regardless of auto_reject. */
            rsi_loop_reject(loop, id);
        } else if (config->auto_promote) {
            rsi_loop_promote(loop, id);
        }
    }
    local.final_stage = rsi_loop_get(loop, id)->stage;
    if (result) *result = local;
    return 1;
}
