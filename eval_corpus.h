#ifndef EVAL_CORPUS_H
#define EVAL_CORPUS_H

/* Evaluation corpus machinery.
 *
 * A bounded, in-memory registry of evaluation cases grouped into
 * families, built so an RSI candidate can be judged against a
 * corpus whose held-out split cannot quietly move:
 *
 *   register families + cases (train / dev / held-out)
 *     -> seal (held-out set frozen, digest pinned)
 *     -> record per-case outcomes (score or abstention)
 *     -> score (continuous + threshold, per-family floors)
 *
 * Invariants, fail-closed throughout:
 *  - Case ids are unique forever; family names are unique.
 *    Registration closes at sealing: a sealed corpus is one exact
 *    version, identified by its held-out digest. Changing the
 *    corpus means building a new one.
 *  - Sealing requires every family to meet its minimum held-out
 *    count, so no family can be silently absent from judgment.
 *  - Training-purpose access to a held-out case is refused and
 *    counted as leakage; any leakage poisons the verdict.
 *    Evaluation access to held-out cases before sealing is refused
 *    and counted as premature.
 *  - Abstention is counted, never dropped: the continuous score
 *    denominator is all held-out cases, abstained and missing
 *    score 0, and a verdict requires no missing outcomes.
 *  - Continuous and threshold metrics are always reported as a
 *    pair (Schaeffer control): a threshold pass rate never stands
 *    alone without the continuous mean beside it.
 *  - Per-family floors: a flat overall score cannot hide a family
 *    below its floor; the verdict fails if any family does.
 *  - Origin is labelled at registration (synthetic vs real) and
 *    reported separately; a synthetic-only family is flagged, and
 *    synthetic cases are never presented as real evidence.
 *
 * Honest limits: this is machinery, not a corpus. It ships no
 * cases, runs no cases, and establishes no generalization. Split
 * and origin labels are only as honest as registration. Promotion
 * decisions remain with rsi_loop and review; knowledge promotion
 * (PROPOSED -> ACCEPTED) is not decided here.
 */

#define EVAL_CORPUS_MAX_FAMILIES 16
#define EVAL_CORPUS_MAX_CASES 256
#define EVAL_CORPUS_NAME_MAX 32
#define EVAL_CORPUS_ID_MAX 48
#define EVAL_CORPUS_DIGEST_HEX 17 /* 16 hex digits + NUL */

typedef enum {
    EVAL_CORPUS_OK = 0,
    EVAL_CORPUS_ERR_INVALID = -1,
    EVAL_CORPUS_ERR_DUPLICATE = -2,
    EVAL_CORPUS_ERR_NOT_FOUND = -3,
    EVAL_CORPUS_ERR_FULL = -4,
    EVAL_CORPUS_ERR_SEALED = -5,
    EVAL_CORPUS_ERR_NOT_SEALED = -6,
    EVAL_CORPUS_ERR_LEAKAGE = -7
} EvalCorpusStatus;

typedef enum {
    EVAL_CORPUS_SPLIT_TRAIN = 0,
    EVAL_CORPUS_SPLIT_DEV = 1,
    EVAL_CORPUS_SPLIT_HELD_OUT = 2
} EvalCorpusSplit;

typedef enum {
    EVAL_CORPUS_ORIGIN_SYNTHETIC = 0,
    EVAL_CORPUS_ORIGIN_REAL = 1
} EvalCorpusOrigin;

typedef enum {
    EVAL_CORPUS_PURPOSE_TRAINING = 0,
    EVAL_CORPUS_PURPOSE_EVALUATION = 1
} EvalCorpusPurpose;

typedef enum {
    EVAL_CORPUS_OUTCOME_MISSING = 0,
    EVAL_CORPUS_OUTCOME_SCORED = 1,
    EVAL_CORPUS_OUTCOME_ABSTAINED = 2
} EvalCorpusOutcome;

typedef struct {
    char name[EVAL_CORPUS_NAME_MAX];
    int floor_permille; /* continuous-score floor, 0..1000 */
    int min_heldout;    /* minimum held-out cases, >= 1 */
} EvalCorpusFamily;

typedef struct {
    char id[EVAL_CORPUS_ID_MAX];
    int family;  /* index into families */
    int split;   /* EvalCorpusSplit */
    int origin;  /* EvalCorpusOrigin */
    int outcome; /* EvalCorpusOutcome */
    int score_permille;
} EvalCorpusCase;

typedef struct {
    EvalCorpusFamily families[EVAL_CORPUS_MAX_FAMILIES];
    int family_count;
    EvalCorpusCase cases[EVAL_CORPUS_MAX_CASES];
    int case_count;
    int sealed;
    char heldout_digest[EVAL_CORPUS_DIGEST_HEX];
    unsigned long leakage_count;
    unsigned long premature_count;
    unsigned long run_count;
} EvalCorpus;

typedef struct {
    char id[EVAL_CORPUS_ID_MAX];
    char family[EVAL_CORPUS_NAME_MAX];
    int split;
    int origin;
} EvalCorpusCaseInfo;

typedef struct {
    int families;
    int cases;
    int train;
    int dev;
    int held_out;
    int synthetic;
    int real;
    int sealed;
    unsigned long leakage_count;
    unsigned long premature_count;
    unsigned long run_count;
} EvalCorpusStats;

typedef struct {
    int held_out;
    int answered;
    int abstained;
    int missing;
    int continuous_permille; /* over all held-out; abstain/missing = 0 */
    int answered_permille;   /* over answered only; -1 if none */
    int threshold_pass;
    int threshold_rate_permille; /* over all held-out */
    int synthetic_heldout;
    int real_heldout;
    int families_below_floor;
    unsigned long leakage_count;
    int verdict_pass;
} EvalCorpusReport;

typedef struct {
    int held_out;
    int answered;
    int abstained;
    int missing;
    int continuous_permille;
    int threshold_pass;
    int floor_permille;
    int floor_met;
    int synthetic_heldout;
    int real_heldout;
    int synthetic_only;
} EvalCorpusFamilyReport;

int eval_corpus_init(EvalCorpus* corpus);

/* Register a family. floor_permille 0..1000, min_heldout >= 1.
 * Duplicate/invalid/full/sealed rejects, state untouched. */
int eval_corpus_add_family(EvalCorpus* corpus, const char* name,
                           int floor_permille, int min_heldout);

/* Register a case in a known family. Ids unique forever. */
int eval_corpus_add_case(EvalCorpus* corpus, const char* id,
                         const char* family, int split, int origin);

/* Freeze the corpus and pin the held-out digest (FNV-1a 64 over
 * the held-out cases in registration order). Refused unless every
 * family meets its minimum held-out count. */
int eval_corpus_seal(EvalCorpus* corpus);

/* Held-out digest hex, or NULL when unsealed/invalid. */
const char* eval_corpus_heldout_digest(const EvalCorpus* corpus);

/* Access a case for a purpose. Training access to held-out is
 * leakage (refused, counted, out untouched); evaluation access to
 * held-out before sealing is premature (refused, counted). */
int eval_corpus_access(EvalCorpus* corpus, const char* id, int purpose,
                       EvalCorpusCaseInfo* out);

/* Record one outcome for a held-out case after sealing. A second
 * outcome for the same case is a duplicate; clear outcomes to run
 * the next candidate. Scores are permille 0..1000. */
int eval_corpus_record_score(EvalCorpus* corpus, const char* id,
                             int score_permille);
int eval_corpus_record_abstention(EvalCorpus* corpus, const char* id);

/* Reset all outcomes for the next candidate run. Leakage and
 * premature counts persist across runs. */
int eval_corpus_clear_outcomes(EvalCorpus* corpus);

/* Score the current run. Verdict passes only when sealed, no
 * leakage, no missing outcomes, abstention rate within
 * max_abstain_permille, and every family at or above its floor.
 * Out untouched on error. */
int eval_corpus_score(const EvalCorpus* corpus, int threshold_permille,
                      int max_abstain_permille, EvalCorpusReport* out);

int eval_corpus_family_report(const EvalCorpus* corpus, const char* family,
                              int threshold_permille,
                              EvalCorpusFamilyReport* out);

int eval_corpus_stats(const EvalCorpus* corpus, EvalCorpusStats* out);

#endif
