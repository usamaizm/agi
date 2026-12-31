#ifndef EXPERIMENT_RUNNER_H
#define EXPERIMENT_RUNNER_H

#include <stdint.h>
#include "active_learning.h"
#include "experiments.h"
#include "module.h"
#include "port.h"

/*
 * experiment_runner — bounded, pre-registered experiment lifecycle.
 *
 * The existing experiments module is a ledger: draft records with
 * baseline/candidate scores and snapshot rollback. It does not run
 * anything. This module is the runner that ledger was missing: a
 * hypothesis (subject/predicate/object) is proposed with its
 * success criterion fixed BEFORE any trial — minimum trials,
 * maximum trials, and the success-rate threshold — then started,
 * fed bounded trial outcomes, and concluded exactly once.
 *
 * The verdict uses the Wilson score interval (95%) of the success
 * rate against the pre-registered threshold:
 *   SUPPORTED    interval lower bound >= threshold
 *   REFUTED      interval upper bound <  threshold
 *   INCONCLUSIVE otherwise, including too few trials
 * Inconclusive is a counted abstention: no assertion is written.
 * Supported/refuted results enter the knowledge graph as
 * PROPOSED only (refuted as the polarity twin "NOT <predicate>"),
 * with the Beta(1,1) posterior as confidence and full provenance.
 * Nothing here accepts or promotes knowledge; that remains gated
 * on the free-being ruling. Knowledge is gained through truth:
 * a result is evidence for a proposal, never an assertion of fact.
 */

#define EXPERIMENT_RUNNER_MAX_RUNS 32
#define EXPERIMENT_RUNNER_NAME_MAX 48
#define EXPERIMENT_RUNNER_METHOD_MAX 32
#define EXPERIMENT_RUNNER_MAX_TRIALS 10000

typedef enum {
    EXPERIMENT_RUNNER_PROPOSED = 0,
    EXPERIMENT_RUNNER_RUNNING,
    EXPERIMENT_RUNNER_CONCLUDED,
    EXPERIMENT_RUNNER_ABORTED
} ExperimentRunnerStatus;

typedef enum {
    EXPERIMENT_RUNNER_VERDICT_NONE = 0,
    EXPERIMENT_RUNNER_SUPPORTED,
    EXPERIMENT_RUNNER_REFUTED,
    EXPERIMENT_RUNNER_INCONCLUSIVE
} ExperimentRunnerVerdict;

typedef struct {
    int id;                       /* stable, monotonic, never reused */
    char name[EXPERIMENT_RUNNER_NAME_MAX];
    char subject[ACTIVE_LEARNING_SUBJECT_MAX];
    char predicate[ACTIVE_LEARNING_PREDICATE_MAX];
    char object[ACTIVE_LEARNING_OBJECT_MAX];
    char method[EXPERIMENT_RUNNER_METHOD_MAX];
    ExperimentRunnerStatus status;
    ExperimentRunnerVerdict verdict;
    int min_trials;               /* pre-registered, >= 1 */
    int max_trials;               /* pre-registered bound */
    float success_threshold;      /* pre-registered rate, in (0,1) */
    int trials;
    int successes;
    int candidate_id;             /* active_learning candidate, 0 = none */
    int ledger_experiment_id;     /* experiments ledger id, 0 = none */
    uint64_t assertion_id;        /* KG result assertion, 0 = none */
    float posterior;              /* Beta(1,1) mean at conclusion */
    float wilson_low;             /* 95% interval at conclusion */
    float wilson_high;
} ExperimentRun;

typedef struct {
    ExperimentRun runs[EXPERIMENT_RUNNER_MAX_RUNS];
    int run_count;
    int next_id;
    int concluded;
    int abstentions;              /* inconclusive conclusions */
    int assertions_proposed;      /* PROPOSED results written to KG */
} ExperimentRunnerState;

void experiment_runner_init(void* state);
void experiment_runner_run(void* state);
void experiment_runner_cleanup(void* state);

/* Propose an experiment with its criterion fixed up front.
 * The predicate must leave room for the "NOT " polarity twin a
 * refutation writes, so it is at most 27 characters.
 * Returns the run id (>0) or -1 on invalid input, a duplicate
 * live name, or a full table. Nothing runs yet. */
int experiment_runner_propose(ExperimentRunnerState* s,
                              const char* name,
                              const char* subject,
                              const char* predicate,
                              const char* object,
                              const char* method,
                              int min_trials, int max_trials,
                              float success_threshold);

/* Propose directly from an active-learning candidate: copies its
 * triple, records the candidate id, and marks the candidate
 * SELECTED so it is not picked twice. The outcome at conclusion
 * is folded back into the candidate by experiment_runner_conclude
 * when the same ActiveLearningState is passed there. */
int experiment_runner_propose_from_candidate(ExperimentRunnerState* s,
                                             ActiveLearningState* al,
                                             int candidate_id,
                                             const char* name,
                                             const char* method,
                                             int min_trials,
                                             int max_trials,
                                             float success_threshold);

/* Attach an experiments-ledger draft (baseline_score recorded
 * there; the observed rate becomes its candidate score at
 * conclusion). Optional integration with the existing ledger —
 * the runner works without it. PROPOSED runs only, once. */
int experiment_runner_attach_ledger(ExperimentRunnerState* s, int id,
                                    ExperimentsState* ledger,
                                    float baseline_score);

/* PROPOSED -> RUNNING. Any other transition rejects. */
int experiment_runner_start(ExperimentRunnerState* s, int id);

/* Record one trial outcome (0/1) on a RUNNING run. Trials beyond
 * the pre-registered max_trials reject with state untouched —
 * the bound is part of the registration, not a suggestion. */
int experiment_runner_record_trial(ExperimentRunnerState* s, int id,
                                   int success);

/* Conclude a RUNNING run exactly once (see verdict rules above).
 * ledger/al may be NULL; when given, the ledger draft is
 * completed with the observed rate and a supported/refuted
 * outcome is folded into the linked active-learning candidate
 * (reliability derived from the Wilson interval width). A
 * supported/refuted verdict writes one PROPOSED assertion to the
 * knowledge graph; inconclusive writes nothing and counts as an
 * abstention. Returns 0, or -1 with state untouched. */
int experiment_runner_conclude(ExperimentRunnerState* s, int id,
                               ExperimentsState* ledger,
                               ActiveLearningState* al);

/* Abort a PROPOSED or RUNNING run. No assertion, no ledger
 * completion: an aborted experiment is not evidence. */
int experiment_runner_abort(ExperimentRunnerState* s, int id);

const ExperimentRun* experiment_runner_get(
    const ExperimentRunnerState* s, int id);

/* Wilson score interval for successes/trials at z=1.96.
 * 0 on success (bounds in [0,1]), -1 on invalid input. */
int experiment_runner_wilson_interval(int successes, int trials,
                                      float* low_out, float* high_out);

/* Typed MSG_REQUEST commands for the lifecycle steps that fit a
 * message: START, TRIAL, CONCLUDE, ABORT by run id. Proposing
 * carries a full hypothesis and stays an API call. Remote-origin
 * messages reject; conclude via message passes no ledger or
 * active-learning state (the PROPOSED result is still written). */
#define EXPERIMENT_RUNNER_COMMAND_MAGIC 0x4552434du /* "ERCM" */

typedef enum {
    EXPERIMENT_RUNNER_OP_START = 1,
    EXPERIMENT_RUNNER_OP_TRIAL,
    EXPERIMENT_RUNNER_OP_CONCLUDE,
    EXPERIMENT_RUNNER_OP_ABORT
} ExperimentRunnerOp;

typedef struct {
    uint32_t magic;
    int32_t op;
    int32_t run_id;
    int32_t success;              /* TRIAL */
} ExperimentRunnerCommandMsg;

int experiment_runner_handle_message(const Message* msg);

ExperimentRunnerState* experiment_runner_module_state(void);
Module* experiment_runner_module(void);

#endif
