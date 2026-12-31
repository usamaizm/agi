#ifndef EVAL_EVOLUTION_H
#define EVAL_EVOLUTION_H

/* Evaluation evolution (Milestone F / RSI-2).
 *
 * Infrastructure beside rsi_loop, not a registered stock module and
 * with no production caller yet. It is the bookkeeping layer that
 * lets an evaluation suite grow without quietly destroying the
 * evidence it produces:
 *
 *   - Split enforcement: every case is labelled train, development,
 *     or held_out at registration. Unlabelled cases are refused,
 *     duplicate ids are refused, and a case can never change split.
 *     Training access to a held-out case is refused (leakage), and
 *     evaluation outcomes are accepted only for held-out cases.
 *   - Sealing: once sealed, the held-out set is frozen -- no
 *     held-out case can be added, retired, or relabelled -- and its
 *     digest is pinned. Train/development cases may still evolve.
 *   - Abstention calibration: confidence-tagged observations yield
 *     coverage, answered accuracy, abstention rate, and expected
 *     calibration error. Abstentions stay in every denominator;
 *     they are never silently dropped or counted as passes.
 *   - Regression detection: baseline vs candidate outcomes are
 *     compared per held-out case and per family, so a gain in one
 *     family cannot hide a pass->fail regression in another.
 *
 * Honest limits: this module records and judges outcomes supplied
 * by callers; it does not run cases, own a corpus, or establish
 * generalization. A sealed synthetic held-out set is still
 * synthetic. Promotion decisions remain with rsi_loop / review.
 */

#define EVAL_EVOLUTION_MAX_CASES 256
#define EVAL_EVOLUTION_MAX_OBSERVATIONS 1024
#define EVAL_EVOLUTION_ID_MAX 48
#define EVAL_EVOLUTION_FAMILY_MAX 32
#define EVAL_EVOLUTION_CALIBRATION_BINS 10

typedef enum {
    EVAL_SPLIT_TRAIN = 0,
    EVAL_SPLIT_DEVELOPMENT,
    EVAL_SPLIT_HELD_OUT
} EvalSplit;

typedef enum {
    EVAL_OUTCOME_NONE = 0,
    EVAL_OUTCOME_PASS,
    EVAL_OUTCOME_FAIL,
    EVAL_OUTCOME_ABSTAIN,
    EVAL_OUTCOME_INCONCLUSIVE
} EvalOutcome;

typedef enum {
    EVAL_ROLE_BASELINE = 0,
    EVAL_ROLE_CANDIDATE
} EvalRole;

typedef struct {
    char id[EVAL_EVOLUTION_ID_MAX];
    char family[EVAL_EVOLUTION_FAMILY_MAX];
    EvalSplit split;
    unsigned int generation; /* suite generation that introduced it */
    int retired;
    EvalOutcome baseline;
    EvalOutcome candidate;
} EvalCase;

typedef struct {
    int confidence_milli; /* 0..1000, stated before the outcome */
    int correct;          /* 1 correct, 0 wrong, -1 abstained */
} EvalObservation;

typedef struct {
    EvalCase cases[EVAL_EVOLUTION_MAX_CASES];
    int case_count;
    EvalObservation observations[EVAL_EVOLUTION_MAX_OBSERVATIONS];
    int observation_count;
    unsigned int generation; /* bumps on every accepted mutation */
    int sealed;
    unsigned long long sealed_heldout_digest;
    int leakage_refusals; /* training touches of held-out cases */
} EvalEvolution;

typedef struct {
    int total;
    int passed;
    int failed;
    int abstained;
    int inconclusive;
    int missing; /* held-out cases with no outcome for the role */
    /* Passes per mille of ALL active held-out cases: abstentions,
     * inconclusive, and missing outcomes stay in the denominator. */
    int score_milli;
    /* Passes per mille of decided (pass+fail) cases, -1 if none. */
    int answered_accuracy_milli;
} EvalSummary;

typedef struct {
    int compared; /* held-out cases with both outcomes present */
    int regressions;        /* baseline pass -> candidate fail */
    int improvements;       /* baseline fail -> candidate pass */
    int new_abstentions;    /* decided -> candidate abstain */
    int resolved_abstentions; /* baseline abstain -> candidate decided */
    int score_delta_milli;  /* candidate score - baseline score */
} EvalRegressionReport;

typedef struct {
    int observations;
    int answered;
    int abstained;
    int coverage_milli;          /* answered / observations */
    int abstention_rate_milli;   /* abstained / observations */
    int answered_accuracy_milli; /* correct / answered, -1 if none */
    /* Expected calibration error over answered observations, in
     * milli: sum over bins of (bin weight * |accuracy-confidence|).
     * -1 when nothing was answered. */
    int ece_milli;
} EvalCalibration;

void eval_evolution_init(EvalEvolution* eval);

/* Register a case. Ids are unique forever (even after retirement),
 * split is fixed at registration. Adding a held-out case after
 * sealing is refused. Returns 0, or -1 fail-closed untouched. */
int eval_evolution_add_case(EvalEvolution* eval, const char* id,
                            const char* family, EvalSplit split);

/* Retire a train/development case (evidence retained, excluded
 * from summaries). Held-out cases can never be retired: removing
 * a hard held-out case is exactly the gaming this prevents. */
int eval_evolution_retire_case(EvalEvolution* eval, const char* id);

/* Freeze the held-out set and pin its digest. Requires at least
 * one active held-out case and one active train case, so a suite
 * that is all test or all train cannot pretend to be split. */
int eval_evolution_seal(EvalEvolution* eval);

/* Deterministic digest of the active held-out set (ids+families,
 * registration order). Before sealing this tracks the live set;
 * after sealing it must equal the pinned digest forever. */
unsigned long long eval_evolution_heldout_digest(const EvalEvolution* eval);

/* Training-side access check: returns 1 if the case may be used
 * for training/development, 0 if it is held out (refusal counted
 * as a leakage attempt), -1 unknown/retired/invalid. */
int eval_evolution_training_access(EvalEvolution* eval, const char* id);

/* Record a baseline/candidate outcome. Evaluation outcomes are
 * accepted only for active held-out cases, and only after sealing,
 * so results can never be recorded against a moving target.
 * Re-recording overwrites that role's outcome for the case. */
int eval_evolution_record_outcome(EvalEvolution* eval, const char* id,
                                  EvalRole role, EvalOutcome outcome);

/* Summarize one role over active held-out cases. -1 if unsealed
 * or invalid; an empty held-out set is an error, never a zero. */
int eval_evolution_summary(const EvalEvolution* eval, EvalRole role,
                           EvalSummary* out);

/* Compare baseline vs candidate over held-out cases. family NULL
 * compares all families; otherwise only that family. */
int eval_evolution_regressions(const EvalEvolution* eval,
                               const char* family,
                               EvalRegressionReport* out);

/* Record one confidence-tagged observation for calibration.
 * correct is 1, 0, or -1 (abstained). Confidence is required even
 * for abstentions: how sure the system was when it declined is
 * exactly what calibration must see. */
int eval_evolution_observe(EvalEvolution* eval, int confidence_milli,
                           int correct);

/* Calibration over all observations. Refuses below min_samples
 * so thin evidence cannot dress up as a calibration claim. */
int eval_evolution_calibration(const EvalEvolution* eval, int min_samples,
                               EvalCalibration* out);

int eval_evolution_case_count(const EvalEvolution* eval, EvalSplit split);
const EvalCase* eval_evolution_get(const EvalEvolution* eval, const char* id);
const char* eval_split_name(EvalSplit split);
const char* eval_outcome_name(EvalOutcome outcome);

#endif
