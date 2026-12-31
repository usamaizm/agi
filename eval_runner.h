#ifndef EVAL_RUNNER_H
#define EVAL_RUNNER_H

#include "eval_corpus.h"

/* Production caller for the combined evaluation corpus.
 *
 * Builds the sealed combined corpus (synthetic seed cases beside
 * real public-domain cases, eval_real_cases_build), runs one
 * candidate over exactly its held-out split, and reports the
 * corpus score: continuous + threshold pair, per-family reports
 * with floors, synthetic/real held-out counts kept separate, and
 * abstention counted -- never dropped from the denominator.
 *
 * Two answer sources:
 *  - a callback receiving family + prompt only (never the case id
 *    or expected answer), returning NULL/empty/"abstain" to
 *    abstain; eval_runner_abstain is the always-abstain provider,
 *    while the shipped binary's `agi eval run` uses the reasoning
 *    provider in eval_answer.h (ACCEPTED-only consult, abstains
 *    unless a structured claim or its explicit negation verifies);
 *  - an operator-supplied answer set keyed by case id (loaded
 *    from a bounded text file by eval_runner_load_answers);
 *    held-out cases with no supplied answer abstain, counted.
 *    Unknown, duplicate, or non-held-out ids reject the whole
 *    run before anything is scored.
 *
 * Honest limits: exact-match scoring only; the synthetic cases
 * are hand-written and the real cases are famous public-domain
 * problems that may be memorized, so a score here establishes
 * no generalization and is not capability evidence. Nothing is
 * persisted, promoted, or written to the knowledge graph;
 * knowledge promotion (PROPOSED -> ACCEPTED) is not decided
 * here and stays gated on the free-being ruling.
 */

#define EVAL_RUNNER_MAX_ANSWERS 256
#define EVAL_RUNNER_ANSWER_MAX 256

/* Answer one held-out prompt. Return the answer text, or NULL /
 * empty / "abstain" to abstain (counted, scores 0). */
typedef const char* (*EvalRunnerAnswerFn)(void* ctx, const char* family,
                                          const char* prompt);

typedef struct {
    const char* id;
    const char* answer; /* NULL/empty/"abstain" abstains */
} EvalRunnerAnswer;

typedef struct {
    char ids[EVAL_RUNNER_MAX_ANSWERS][EVAL_CORPUS_ID_MAX];
    char answers[EVAL_RUNNER_MAX_ANSWERS][EVAL_RUNNER_ANSWER_MAX];
    EvalRunnerAnswer entries[EVAL_RUNNER_MAX_ANSWERS];
    int count;
} EvalRunnerAnswerSet;

typedef struct {
    EvalCorpusStats stats;
    EvalCorpusReport report;
    char heldout_digest[EVAL_CORPUS_DIGEST_HEX];
    int family_count;
    char family_names[EVAL_CORPUS_MAX_FAMILIES][EVAL_CORPUS_NAME_MAX];
    EvalCorpusFamilyReport families[EVAL_CORPUS_MAX_FAMILIES];
} EvalRunnerResult;

/* Always-abstain provider (the reasoning provider used by
 * `agi eval run` is eval_answer_reasoning in eval_answer.h). */
const char* eval_runner_abstain(void* ctx, const char* family,
                                const char* prompt);

/* Run one candidate over the combined held-out split.
 * threshold_permille / max_abstain_permille are 0..1000 and go
 * to eval_corpus_score unchanged. Returns 0 with *result filled
 * (whatever the verdict), -1 fail-closed with *result untouched. */
int eval_runner_run_combined(EvalRunnerAnswerFn answer, void* ctx,
                             int threshold_permille,
                             int max_abstain_permille,
                             EvalRunnerResult* result);

/* Same run with answers keyed by case id. answers may be NULL
 * only when count is 0 (every case abstains, counted). */
int eval_runner_run_combined_answers(const EvalRunnerAnswer* answers,
                                     int count, int threshold_permille,
                                     int max_abstain_permille,
                                     EvalRunnerResult* result);

/* Load an answer file: one `case-id = answer` per line, blank
 * lines and `#` comments skipped, surrounding whitespace trimmed
 * (the answer may itself contain '='). Bounded: at most
 * EVAL_RUNNER_MAX_ANSWERS entries, ids shorter than
 * EVAL_CORPUS_ID_MAX, answers shorter than
 * EVAL_RUNNER_ANSWER_MAX, lines shorter than 512 bytes.
 * Duplicate ids reject. Returns 0, or -1 fail-closed with *out
 * untouched. Whether ids name held-out cases is checked by
 * eval_runner_run_combined_answers before scoring. */
int eval_runner_load_answers(const char* path, EvalRunnerAnswerSet* out);

#endif
