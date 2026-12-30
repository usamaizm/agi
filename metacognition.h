#ifndef METACOGNITION_H
#define METACOGNITION_H

/*
 * metacognition.h — monitor and control over predictions.
 *
 * Evolution research §16.5. Distinct from meta_reasoning (strategy-
 * effectiveness records) and meta (maintenance scheduling):
 * metacognition tracks open predictions, forwards outcomes to the
 * calibration ledger, decides ABSTAIN with a mandatory reason, and
 * counts impasses (inputs cognition could not handle — research
 * §2.2; recording an impasse is cognition's job once it calls
 * metacognition_record_impasse).
 *
 * Policy is deliberately thin until calibration data exists: abstain
 * when the source's measured Brier score is poor (with enough
 * samples), or when confidence is below a settable threshold. Silent
 * abstention is indistinguishable from failure, so the reason string
 * is mandatory and always written.
 *
 * Expired predictions (no outcome within the timeout) leave the open
 * table WITHOUT being recorded as wrong — expired is not incorrect.
 * Orphan outcomes (no matching open prediction) are counted and not
 * recorded — their confidence is unknown.
 */

#include "module.h"
#include "error.h"
#include "port.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define METACOGNITION_MAX_OPEN 256
#define METACOGNITION_SOURCE_MAX 32
#define METACOGNITION_INPUT_MAX 128

typedef struct {
    long prediction_id;
    float confidence;
    char source[METACOGNITION_SOURCE_MAX];
    int64_t opened_ms;
    int active;
} OpenPrediction;

typedef struct {
    OpenPrediction open[METACOGNITION_MAX_OPEN];
    int open_count;
    float abstain_threshold;     /* default 0.5 */
    float abstain_brier_limit;   /* default 0.25 */
    long abstain_min_samples;    /* default 10 */
    int64_t prediction_timeout_ms;  /* default 60000 */
    long predictions_observed;
    long outcomes_observed;
    long orphan_outcomes;        /* outcomes with no open prediction */
    long expired_predictions;
    long dropped_predictions;    /* open table full */
    long abstentions;
    long impasse_count;
    char last_impasse_input[METACOGNITION_INPUT_MAX];
    long conflict_count;
    char last_conflict_subject[METACOGNITION_SOURCE_MAX];
    char last_conflict_predicate[METACOGNITION_SOURCE_MAX];
} MetacognitionState;

void metacognition_init(void* state);
void metacognition_run(void* state);
void metacognition_cleanup(void* state);

void metacognition_observe_prediction(long prediction_id, float confidence, const char* source_module);
void metacognition_observe_outcome(long prediction_id, int correct);
/* Milestone D: true when the prediction id is currently open (not
 * expired, scored, or never observed). The outcome router uses it
 * to detect a prediction that expired from the open table: an
 * expired pending prediction must never be scored, and its pending
 * slot must be freed or prediction creation wedges. */
bool metacognition_prediction_open(long prediction_id);
bool metacognition_should_abstain(const char* query_kind, float confidence, char* reason_out, size_t reason_max);
void metacognition_set_abstain_threshold(float threshold);
void metacognition_record_impasse(const char* raw_input);
int metacognition_impasse_count(void);
void metacognition_record_conflict(const char* subject, const char* predicate);

/* Binary MSG_NOTIFY payload: a totals-only assertion
 * against live metacognition state. Every counter and
 * policy field must match exactly; a report claiming a
 * different abstention/impasse/conflict total rejects
 * untouched. No prediction, outcome, or abstention is
 * ever accepted by message: those stay explicit caller
 * actions (observe/abstain/record). */
typedef struct {
    int64_t open_count;
    int64_t predictions_observed;
    int64_t outcomes_observed;
    int64_t orphan_outcomes;
    int64_t expired_predictions;
    int64_t dropped_predictions;
    int64_t abstentions;
    int64_t impasse_count;
    int64_t conflict_count;
    float abstain_threshold;
    float abstain_brier_limit;
    int64_t abstain_min_samples;
    int64_t prediction_timeout_ms;
} MetacognitionReportMsg;

/* Real handler (dummy-handler tranche 42): MSG_NOTIFY
 * MetacognitionReportMsg validates the producer-reported
 * totals. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int metacognition_handle_message(const Message* msg);

/* Handler deepening tranche 2: MSG_REQUEST command envelope.
 * OBSERVE_PREDICTION/OBSERVE_OUTCOME record through the explicit
 * metacognition paths (an outcome for an unknown id is counted
 * orphan, never fabricated into calibration); SHOULD_ABSTAIN
 * replies result=1/0 with the reason text. Remote-origin
 * commands reject; MSG_NOTIFY report-sync retained. */
typedef enum { METACOGNITION_COMMAND_OBSERVE_PREDICTION = 1,
               METACOGNITION_COMMAND_OBSERVE_OUTCOME,
               METACOGNITION_COMMAND_SHOULD_ABSTAIN } MetacognitionCommand;
typedef struct {
    int command;
    int correct;       /* OBSERVE_OUTCOME: 0/1 */
    int64_t prediction_id;
    float confidence;  /* prediction / abstain query, [0,1] */
    char source[METACOGNITION_SOURCE_MAX];
} MetacognitionCommandMsg;
typedef struct {
    int command;
    int result;        /* SHOULD_ABSTAIN: 1 = abstain, 0 = proceed */
    int64_t value;     /* open_count after the command */
    float value_f;
    char text[64];     /* abstention reason, empty otherwise */
} MetacognitionCommandReplyMsg;

MetacognitionState* metacognition_module_state(void);
Module* metacognition_module(void);

#endif
