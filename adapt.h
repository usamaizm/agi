#ifndef ADAPT_H
#define ADAPT_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_ADAPTATIONS 32
#define MAX_LEARNING_RATE 1.0f
#define MIN_LEARNING_RATE 0.001f

typedef struct {
    char parameter[32];
    float old_value;
    float new_value;
    float improvement;
    time_t timestamp;
} Adaptation;

typedef struct {
    Adaptation adaptations[MAX_ADAPTATIONS];
    int adaptation_count;
    float learning_rate;        /* -1 = unreported */
    float adaptation_rate;      /* -1 = unreported */
    float success_rate;         /* -1 = unreported */
    int failed_attempts;
    time_t last_adaptation;
    float convergence_threshold; /* -1 = unreported */
} AdaptState;

void adapt_init(void* state);
void adapt_run(void* state);
void adapt_cleanup(void* state);

/* Records an adaptation exactly; a full history records
 * nothing instead of silently dropping the oldest entry,
 * and a parameter that does not fit whole is never
 * truncated into a collision. */
void adapt_record(AdaptState* a, const char* parameter, float old_val, float new_val, float improvement);
/* Refused (-1, nothing recorded) until improvement can be
 * measured; auto-tune used to invent its improvement by
 * construction. */
int adapt_auto_tune(AdaptState* a, const char* parameter, float current, float target);
/* Exact recorded rate, or -1 when unreported/NULL. */
float adapt_get_learning_rate(AdaptState* a);
/* Adjusts a reported rate exactly, saturating at the
 * documented bounds; an unreported rate stays unreported. */
void adapt_adjust_learning_rate(AdaptState* a, float success);

/* Binary MSG_NOTIFY payload: appends the producer-reported
 * adaptation exactly with rate totals; an empty parameter
 * records totals only. Rates are -1 (unreported) or finite
 * (learning within MIN..MAX, success 0..1); nothing is
 * tuned by message. */
typedef struct {
    char parameter[32];          /* zero-padded; empty = totals only */
    float old_value;             /* finite */
    float new_value;             /* finite */
    float improvement;           /* finite */
    int64_t timestamp;           /* >= 0, as reported */
    float learning_rate;         /* -1 or finite MIN..MAX */
    float adaptation_rate;       /* -1 or finite >= 0 */
    float success_rate;          /* -1 or finite 0..1 */
    int32_t failed_attempts;     /* >= 0 */
    float convergence_threshold; /* -1 or finite >= 0 */
} AdaptReportMsg;

/* Real handler (dummy-handler tranche 38): MSG_NOTIFY
 * AdaptReportMsg appends the producer-reported adaptation
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int adapt_handle_message(const Message* msg);

AdaptState* adapt_module_state(void);
Module* adapt_module(void);

#endif
