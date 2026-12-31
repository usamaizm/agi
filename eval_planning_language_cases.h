#ifndef EVAL_PLANNING_LANGUAGE_CASES_H
#define EVAL_PLANNING_LANGUAGE_CASES_H

#include "eval_corpus.h"

/* Planning and language evaluation case families.
 *
 * Two families -- planning, language -- each with 2 train, 1 dev,
 * and 4 held-out cases (14 total), complementing the synthetic
 * seed families and the public-domain logic/geometry/number/
 * probability families. Origin is labelled per case and auditable:
 *
 *  - Real cases originate in a named public-domain work, reworded
 *    here rather than quoted. Each carries provenance: author,
 *    title, year, public-domain basis, and how it was adapted.
 *    Validation enforces the source-year bound for real cases.
 *  - Synthetic cases are invented for this corpus and labelled
 *    synthetic in the descriptor, the provenance record, and the
 *    corpus registration. Validation enforces the synthetic label
 *    in the provenance text, so a synthetic case cannot quietly
 *    present as a sourced one. Synthetic cases are never real
 *    evidence.
 *
 * eval_planning_language_cases_register() registers only these
 * families and cases, unsealed, so a caller can compose them with
 * other families before sealing (the corpus caps allow it).
 * eval_planning_language_cases_build() registers them alone into
 * a freshly initialized empty corpus and seals it: 2 families,
 * 14 cases, 8 held-out (2 synthetic, 6 real), held-out digest
 * pinned by eval_corpus_seal.
 *
 * Access is purpose-gated through eval_corpus_access: training
 * access to a held-out case is refused and counted as leakage,
 * and any leakage poisons the corpus verdict. Provenance metadata
 * (without prompt or expected answer) is enumerable for audit via
 * eval_planning_language_cases_provenance_at().
 *
 * Honest limits: the real cases are famous public problems.
 * "Held-out" is split discipline inside this corpus, not secrecy
 * -- a candidate (or its training data) may have memorized them,
 * so scores here establish no generalization and are not
 * capability evidence, however the answers are produced. The set
 * is small and exact-match only; planning answers are counts,
 * verdicts, or one canonical sequence, not open-ended plans, and
 * language answers are rule applications or named results, not
 * evidence of language understanding. No production caller yet:
 * wiring into `agi eval run` belongs with the eval runner, which
 * is not on this base. Knowledge promotion (PROPOSED -> ACCEPTED)
 * is not decided here.
 */

#define EVAL_PLANNING_LANGUAGE_FAMILIES 2
#define EVAL_PLANNING_LANGUAGE_PER_FAMILY 7
#define EVAL_PLANNING_LANGUAGE_TOTAL \
    (EVAL_PLANNING_LANGUAGE_FAMILIES * \
     EVAL_PLANNING_LANGUAGE_PER_FAMILY)
#define EVAL_PLANNING_LANGUAGE_HELDOUT_PER_FAMILY 4
/* Every real source work predates this year; enforced. */
#define EVAL_PLANNING_LANGUAGE_MAX_SOURCE_YEAR 1929

typedef struct {
    const char* id;
    const char* family;
    int split;  /* EvalCorpusSplit */
    int origin; /* EvalCorpusOrigin */
    const char* prompt;
    const char* expected;
    const char* source_author;
    const char* source_title;
    int source_year; /* negative for BC, circa where basis says so;
                        synthetic cases carry the authoring year */
    const char* provenance_basis;
    const char* adaptation;
} EvalPlanningLanguageDescriptor;

/* Provenance without prompt/expected, safe to enumerate. */
typedef struct {
    const char* id;
    const char* family;
    int split;
    int origin;
    const char* source_author;
    const char* source_title;
    int source_year;
    const char* provenance_basis;
    const char* adaptation;
} EvalPlanningLanguageProvenance;

/* Validate the static case table: counts per family/split/origin,
 * unique ids and prompts, complete provenance, real source years
 * within the public-domain bound, synthetic cases labelled
 * synthetic in their provenance. EVAL_CORPUS_OK or ERR_INVALID. */
int eval_planning_language_cases_validate(void);

/* Register the 2 families (floor 500 permille, minimum 4
 * held-out) and 14 cases with their labelled origins. No seal. */
int eval_planning_language_cases_register(EvalCorpus* corpus);

/* Register into a freshly initialized empty corpus and seal it.
 * On failure the corpus is left as-is and the error returned. */
int eval_planning_language_cases_build(EvalCorpus* corpus);

/* Descriptor lookup gated by purpose via eval_corpus_access.
 * Out untouched on error, including leakage refusal. */
int eval_planning_language_cases_lookup(
    EvalCorpus* corpus, const char* id, int purpose,
    EvalPlanningLanguageDescriptor* out);

/* Score one held-out answer: exact match (after trimming
 * surrounding whitespace) records 1000, mismatch 0, NULL/empty/
 * "abstain" records a counted abstention. Gated as evaluation. */
int eval_planning_language_cases_score_answer(EvalCorpus* corpus,
                                              const char* id,
                                              const char* answer);

/* Provenance of case index (0..EVAL_PLANNING_LANGUAGE_TOTAL-1),
 * for audit. Carries no prompt or expected answer. */
int eval_planning_language_cases_provenance_at(
    int index, EvalPlanningLanguageProvenance* out);

#endif
