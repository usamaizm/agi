#ifndef EVAL_CASES_H
#define EVAL_CASES_H

#include "eval_corpus.h"

/* First evaluation corpus cases: a synthetic seed corpus.
 *
 * Four families (reasoning, planning, language, math), each with
 * train/dev/held-out cases, every case labelled synthetic at
 * registration. Building seals the corpus, so the held-out split
 * is frozen and digest-pinned before any outcome is recorded.
 *
 * Access is purpose-gated through eval_corpus_access: training
 * access to a held-out case is leakage (refused, counted, poisons
 * the verdict), and this module never hands out a held-out
 * prompt/expected pair except through that gate.
 *
 * Honest limits: these are hand-written synthetic cases. They
 * exercise the machinery and give RSI candidates a first sealed
 * bar; they establish no generalization and are not real-world
 * evidence. Exact-match scoring only. Production caller:
 * `agi eval run` (eval_runner).
 */

#define EVAL_CASES_FAMILIES 4
#define EVAL_CASES_PER_FAMILY 7
#define EVAL_CASES_TOTAL (EVAL_CASES_FAMILIES * EVAL_CASES_PER_FAMILY)
#define EVAL_CASES_HELDOUT_PER_FAMILY 4

typedef struct {
    const char* id;
    const char* family;
    int split; /* EvalCorpusSplit */
    const char* prompt;
    const char* expected;
} EvalCaseDescriptor;

/* Register all families/cases (all synthetic), without sealing,
 * for callers composing a larger corpus (see eval_real_cases). */
int eval_cases_register(EvalCorpus* corpus);

/* Register all families/cases (all synthetic) and seal.
 * Corpus must be freshly initialized and empty; on any failure
 * the corpus is left as-is and the error returned. */
int eval_cases_build(EvalCorpus* corpus);

/* Descriptor lookup gated by purpose via eval_corpus_access.
 * Out untouched on error, including leakage refusal. */
int eval_cases_lookup(EvalCorpus* corpus, const char* id, int purpose,
                      EvalCaseDescriptor* out);

/* Score one held-out answer: exact match (after trimming
 * surrounding whitespace) records 1000, mismatch 0, NULL/empty/
 * "abstain" records an abstention. Gated as evaluation access. */
int eval_cases_score_answer(EvalCorpus* corpus, const char* id,
                            const char* answer);

#endif
