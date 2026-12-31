#ifndef EVAL_REAL_CASES_H
#define EVAL_REAL_CASES_H

#include "eval_cases.h"
#include "eval_corpus.h"

/* Real (non-synthetic) evaluation cases from public-domain works.
 *
 * Four reasoning families -- logic, geometry, number, probability
 * -- each with 2 train, 1 dev, and 4 held-out cases (28 total).
 * Every case originates in a named public-domain work: a published
 * syllogism, theorem, problem, or result, reworded here rather
 * than quoted. Each descriptor carries its provenance (author,
 * title, year, public-domain basis, and how the case was adapted)
 * so the origin label "real" is auditable case by case, not just
 * asserted at registration.
 *
 * eval_real_cases_build() registers these cases (origin real)
 * together with the synthetic seed cases (eval_cases, origin
 * synthetic) into one corpus and seals it: 8 families, 56 cases,
 * 32 held-out (16 synthetic, 16 real), held-out digest pinned.
 * eval_real_cases_register() registers only the real families and
 * cases, unsealed, for callers composing their own corpus.
 *
 * Access is purpose-gated through eval_corpus_access, exactly as
 * for the synthetic cases: training access to a held-out case is
 * refused and counted as leakage. Provenance metadata (without
 * prompt or expected answer) is enumerable for audit via
 * eval_real_cases_provenance_at().
 *
 * Honest limits: these are famous public cases. "Held-out" is
 * split discipline inside this corpus, not secrecy -- a candidate
 * (or its training data) may have memorized them, so scores here
 * establish no generalization and are not capability evidence.
 * The set is small, exact-match only, and skewed to classical
 * mathematics and logic. Production caller: `agi eval run`
 * (eval_runner). Knowledge
 * promotion (PROPOSED -> ACCEPTED) is not decided here.
 */

#define EVAL_REAL_CASES_FAMILIES 4
#define EVAL_REAL_CASES_PER_FAMILY 7
#define EVAL_REAL_CASES_TOTAL \
    (EVAL_REAL_CASES_FAMILIES * EVAL_REAL_CASES_PER_FAMILY)
#define EVAL_REAL_CASES_HELDOUT_PER_FAMILY 4
/* Every source work predates this year; enforced by validation. */
#define EVAL_REAL_CASES_MAX_SOURCE_YEAR 1929

typedef struct {
    const char* id;
    const char* family;
    int split; /* EvalCorpusSplit */
    const char* prompt;
    const char* expected;
    const char* source_author;
    const char* source_title;
    int source_year; /* negative for BC, circa where basis says so */
    const char* public_domain_basis;
    const char* adaptation;
} EvalRealCaseDescriptor;

/* Provenance without prompt/expected, safe to enumerate for audit. */
typedef struct {
    const char* id;
    const char* family;
    int split;
    const char* source_author;
    const char* source_title;
    int source_year;
    const char* public_domain_basis;
    const char* adaptation;
} EvalRealCaseProvenance;

/* Validate the static case table: counts per family/split, unique
 * ids and prompts, complete provenance, source years within the
 * public-domain bound. Returns EVAL_CORPUS_OK or ERR_INVALID. */
int eval_real_cases_validate(void);

/* Register the 4 real families (floor 500 permille, minimum 4
 * held-out) and 28 cases (origin real). Does not seal. */
int eval_real_cases_register(EvalCorpus* corpus);

/* Register synthetic seed + real cases into a freshly initialized
 * empty corpus and seal it. On failure the corpus is left as-is
 * and the error returned. */
int eval_real_cases_build(EvalCorpus* corpus);

/* Descriptor lookup gated by purpose via eval_corpus_access.
 * Out untouched on error, including leakage refusal. */
int eval_real_cases_lookup(EvalCorpus* corpus, const char* id,
                           int purpose, EvalRealCaseDescriptor* out);

/* Score one held-out answer: exact match (after trimming
 * surrounding whitespace) records 1000, mismatch 0, NULL/empty/
 * "abstain" records a counted abstention. Gated as evaluation. */
int eval_real_cases_score_answer(EvalCorpus* corpus, const char* id,
                                 const char* answer);

/* Provenance of case index (0..EVAL_REAL_CASES_TOTAL-1), for
 * audit. Carries no prompt or expected answer. */
int eval_real_cases_provenance_at(int index,
                                  EvalRealCaseProvenance* out);

#endif
