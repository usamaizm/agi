#ifndef IMPROVE_H
#define IMPROVE_H

#include "module.h"
#include "port.h"
#include <stdint.h>

typedef struct {
    float improvement_rate;
    float skill_level;
    int practice_count;
    float last_improvement;
} ImproveState;

void improve_init(void* state);
void improve_run(void* state);
void improve_cleanup(void* state);

/* Records one practice exactly and stamps it; no skill
 * gain or rate decay is invented from the rate. */
void improve_practice(ImproveState* is);
/* -1 on NULL instead of inventing an empty skill/rate. */
float improve_get_skill(ImproveState* is);
float improve_get_rate(ImproveState* is);

/* Binary MSG_NOTIFY payload: producer-reported totals,
 * recorded exactly; nothing is practiced or improved by
 * message. Rate finite >= 0, skill finite 0..1, count
 * >= 0, last_improvement finite >= 0 (0 = unreported). */
typedef struct {
    float improvement_rate; /* finite >= 0 */
    float skill_level;      /* finite 0..1 */
    int32_t practice_count; /* >= 0 */
    float last_improvement; /* finite >= 0 */
} ImproveReportMsg;

/* Real handler (dummy-handler tranche 36): MSG_NOTIFY
 * ImproveReportMsg records the producer-reported totals
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int improve_handle_message(const Message* msg);

ImproveState* improve_module_state(void);
Module* improve_module(void);

#endif
