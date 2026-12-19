#ifndef REPRODUCTION_H
#define REPRODUCTION_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_OFFSPRING 4

typedef struct {
    int is_parent;
    int offspring_count;
    float fitness;
    time_t last_reproduction;
    int reproduction_enabled;
} ReproductionState;

void reproduction_init(void* state);
void reproduction_run(void* state);
void reproduction_cleanup(void* state);

/* Refused (0) until a real reproduction adapter exists;
 * an attempt no longer counts and announces an offspring
 * nothing created. */
int reproduction_attempt(ReproductionState* r);
/* -1 on NULL instead of inventing an empty count. */
int reproduction_get_offspring_count(ReproductionState* r);

/* Binary MSG_NOTIFY payload: producer-reported totals,
 * recorded exactly; nothing is reproduced or enabled by
 * message. is_parent is exactly 1 while offspring are
 * reported, offspring 0..MAX_OFFSPRING, fitness finite
 * 0..1, last_reproduction >= 0 and positive while
 * offspring are reported, enabled exactly 0/1. */
typedef struct {
    int32_t is_parent;            /* exactly 0/1 */
    int32_t offspring_count;      /* 0..MAX_OFFSPRING */
    float fitness;                /* finite 0..1 */
    int64_t last_reproduction;    /* >= 0 */
    int32_t reproduction_enabled; /* exactly 0/1 */
} ReproductionReportMsg;

/* Real handler (dummy-handler tranche 36): MSG_NOTIFY
 * ReproductionReportMsg records the producer-reported
 * totals exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int reproduction_handle_message(const Message* msg);

ReproductionState* reproduction_module_state(void);
Module* reproduction_module(void);

#endif
