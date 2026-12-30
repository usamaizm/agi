#ifndef COUNTER_FACTUAL_H
#define COUNTER_FACTUAL_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define COUNTER_FACTUAL_MAX_SCENARIOS 16
#define COUNTER_FACTUAL_TEXT_MAX 64

typedef struct {
    char antecedent[COUNTER_FACTUAL_TEXT_MAX];
    char actual[COUNTER_FACTUAL_TEXT_MAX];
    char imagined[COUNTER_FACTUAL_TEXT_MAX];
    float confidence;   /* -1 = unreported */
    float utility;      /* -1 = unreported */
    time_t generated;
    int times_used;
} CounterFactual;

typedef struct {
    CounterFactual scenarios[COUNTER_FACTUAL_MAX_SCENARIOS];
    int scenario_count;
    int total_generated;
    int useful_count;
    float imagination_depth;
    float learning_rate;
    time_t last_generated;
} CounterFactualState;

void counter_factual_init(void* state);
void counter_factual_run(void* state);
void counter_factual_cleanup(void* state);

/* Records exactly; empty, over-long, or persistence-
 * breaking ('|'/'\n') text rejects instead of truncating.
 * A repeated antecedent returns the existing scenario
 * unchanged. Confidence/utility stay unreported. */
int counter_factual_generate(CounterFactualState* cs, const char* antecedent, const char* actual, const char* imagined);
/* Deterministic template from the reported relation;
 * refuses when the composed text does not fit whole. */
int counter_factual_generate_from_relation(CounterFactualState* cs, const char* cause, const char* effect);
const CounterFactual* counter_factual_get_best(CounterFactualState* cs);
/* Counts the marking exactly; utility stays unreported
 * instead of gaining an invented increment. */
void counter_factual_mark_useful(CounterFactualState* cs, int index);
/* Exact count; 0 on NULL, -1 on incoherent counts. */
int counter_factual_count(CounterFactualState* cs);
/* Exact useful/generated ratio; -1 while nothing was
 * generated instead of inventing 0. */
float counter_factual_get_utility(CounterFactualState* cs);
/* Deterministic template alternative; no rand() choice. */
void counter_factual_imagine_alternatives(CounterFactualState* cs, const char* situation);

/* Binary MSG_NOTIFY payload: appends the producer-reported
 * scenario exactly with totals. An empty antecedent
 * records totals only (scenario fields must be empty/
 * zero, confidence/utility -1). Confidence/utility are
 * -1 (unreported) or finite 0..1; a repeated antecedent
 * rejects. Nothing is imagined by message. */
typedef struct {
    char antecedent[COUNTER_FACTUAL_TEXT_MAX];
    char actual[COUNTER_FACTUAL_TEXT_MAX];
    char imagined[COUNTER_FACTUAL_TEXT_MAX];
    float confidence;
    float utility;
    int64_t generated;
    int32_t times_used;
    int32_t total_generated;
    int32_t useful_count;
    float imagination_depth;
    float learning_rate;
    int64_t last_generated;
} CounterFactualReportMsg;

/* Real handler (dummy-handler tranche 39): MSG_NOTIFY
 * CounterFactualReportMsg appends the producer-reported
 * scenario exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */

#define COUNTER_FACTUAL_CMD_MAGIC 0x43463131u
typedef enum { COUNTER_FACTUAL_CMD_GENERATE=1, COUNTER_FACTUAL_CMD_MARK_USEFUL=2, COUNTER_FACTUAL_CMD_QUERY_BEST=3 } CounterFactualCmdOp;
typedef struct { uint32_t magic; int32_t op; int32_t index; char antecedent[64]; char actual[64]; char imagined[64]; } CounterFactualCmdMsg;
/* Tranche 7: MSG_REQUEST generate/mark-useful/query-best. Duplicate antecedent rejects. */
int counter_factual_handle_message(const Message* msg);

CounterFactualState* counter_factual_module_state(void);
Module* counter_factual_module(void);

#endif
