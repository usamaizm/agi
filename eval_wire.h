#ifndef EVAL_WIRE_H
#define EVAL_WIRE_H

/* Eval corpus -> RSI executor wiring.
 *
 * Connects a sealed corpus (synthetic seed cases, real
 * public-domain cases, or both; see eval_cases/eval_real_cases)
 * to the
 * RSI executor's held-out scoring (rsi_exec), so a candidate is
 * judged over exactly the corpus's held-out split instead of a
 * caller-invented case list:
 *
 *   sealed corpus (held-out digest pinned, outcomes clean)
 *     -> executor sandbox checks (digest-bound, missing = failed)
 *     -> per held-out case: baseline and candidate answer providers
 *        receive family + prompt only, never the expected answer
 *     -> candidate answers recorded into the corpus (exact match;
 *        NULL/empty/"abstain" is a counted abstention scoring 0,
 *        never dropped from the denominator)
 *     -> executor records the evaluation against the proposal's
 *        immutable bar (gain, regressions, sample floor)
 *     -> corpus verdict checked (sealed, no leakage, no missing,
 *        abstention cap, per-family floors) before any promotion
 *
 * Promotion requires BOTH gates: evaluated-pass against the bar
 * AND a passing corpus verdict. An evaluated-pass candidate whose
 * corpus verdict fails (e.g. one family below its floor hiding
 * behind a flat overall gain) is rejected by this wiring, never
 * promoted. Baseline answers are scored for comparison only and
 * are not recorded into the corpus.
 *
 * Fail-closed before any callback runs: unsealed corpus, no
 * held-out cases, dirty outcomes from a previous run, or prior
 * leakage all refuse with nothing recorded. The caller clears
 * outcomes (eval_corpus_clear_outcomes) between candidates;
 * leakage counts persist and keep refusing.
 *
 * Honest limits: the synthetic seed cases are hand-written and
 * the real cases are famous public-domain problems; scores over
 * either establish no generalization and are not capability
 * evidence, and the result flags synthetic-only runs. Exact-match
 * scoring only. Providers are in-process callbacks (callback
 * isolation, not OS sandboxing); a provider that has memorized
 * the public cases can game them. No production caller for
 * this RSI path yet (`agi eval run` reports scores only);
 * knowledge
 * promotion (PROPOSED -> ACCEPTED) is not decided here.
 */

#include "eval_cases.h"
#include "eval_real_cases.h"
#include "eval_corpus.h"
#include "rsi_exec.h"
#include "rsi_loop.h"

/* Answer one held-out prompt. Return the answer text, or NULL /
 * empty / "abstain" to abstain (counted, scores 0). The provider
 * never receives the case id or the expected answer. */
typedef const char* (*EvalWireAnswerFn)(void* ctx, const char* family,
                                        const char* prompt);

typedef struct {
    EvalCorpus* corpus; /* sealed, outcomes clean, no leakage */
    EvalWireAnswerFn baseline_answer;  /* required */
    void* baseline_ctx;
    EvalWireAnswerFn candidate_answer; /* required */
    void* candidate_ctx;
    RsiCheckFn build_check; /* NULL counts as failed, as in rsi_exec */
    RsiCheckFn test_check;
    RsiCheckFn sanitizer_check;
    void* check_ctx;
    int threshold_permille;   /* corpus threshold metric, 0..1000 */
    int max_abstain_permille; /* corpus abstention cap, 0..1000 */
    int auto_promote; /* promote only if bar AND corpus verdict pass */
    int auto_reject;  /* reject on sandbox/evaluated fail */
} EvalWireConfig;

typedef struct {
    RsiExecResult exec;
    EvalCorpusReport corpus; /* valid only when corpus_scored */
    int corpus_scored;
    int corpus_verdict_pass;
    int synthetic_only; /* every held-out case synthetic */
    char heldout_digest[EVAL_CORPUS_DIGEST_HEX];
    RsiStage final_stage;
} EvalWireResult;

/* Run one candidate over the corpus held-out split through the
 * RSI executor. Returns 1 if the run completed and was recorded
 * (whatever the verdict), 0 if the sandbox gate rejected it
 * before evaluation, -1 invalid / fail-closed (bad arguments,
 * unsealed/dirty/leaked corpus, digest mismatch) with no
 * evaluation recorded. result may be NULL. */
int eval_wire_run(RsiLoop* loop, int id, const char* candidate_digest,
                  const EvalWireConfig* config, EvalWireResult* result);

#endif
