#ifndef EVALUATOR_H
#define EVALUATOR_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define EVALUATOR_MAX_METRICS 64

typedef struct {
    char name[48];
    float value;
    float weight;
} EvaluatorMetric;

typedef struct {
    EvaluatorMetric metrics[EVALUATOR_MAX_METRICS];
    int metric_count;
    float last_score; /* -1 = unreported */
    int evaluation_count;
} EvaluatorState;

void evaluator_init(void* state);
void evaluator_run(void* state);
void evaluator_cleanup(void* state);

/* Appends exactly; a name that does not fit whole, a
 * duplicate, a non-finite value, or a negative or
 * non-finite weight rejects instead of truncating or
 * silently replacing the recorded metric. */
int evaluator_set_metric(EvaluatorState* ev, const char* name, float value, float weight);
/* Exact weighted mean of the recorded metrics, counted
 * once per scoring; with no recorded metric or no
 * positive total weight the score is unreported (-1) and
 * nothing is counted. */
float evaluator_score(EvaluatorState* ev);
/* Recorded value exactly; NaN when unknown or NULL,
 * never an invented 0. */
float evaluator_get_metric(EvaluatorState* ev, const char* name);

/* Binary MSG_NOTIFY payload: one producer-reported metric
 * appended exactly; nothing is evaluated by message and
 * last_score/evaluation_count are untouched. value is
 * finite, weight finite and >= 0. */
typedef struct {
    char name[48]; /* zero-padded */
    float value;   /* finite */
    float weight;  /* finite, >= 0 */
} EvaluatorReportMsg;

/* Real handler (dummy-handler tranche 37): MSG_NOTIFY
 * EvaluatorReportMsg appends the producer-reported
 * metric exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
#define EVALUATOR_CMD_MAGIC 0x45564131u
typedef enum { EVALUATOR_CMD_SET=1, EVALUATOR_CMD_SCORE=2 } EvaluatorCmdOp;
typedef struct { uint32_t magic; int32_t op; char name[48]; float value; float weight; } EvaluatorCmdMsg;
/* Tranche 5: MSG_REQUEST set/score invoking real APIs; SCORE counts once
 * only when a score is reportable. Remote/bad magic reject. */
int evaluator_handle_message(const Message* msg);

EvaluatorState* evaluator_module_state(void);
Module* evaluator_module(void);

#endif
