#ifndef CONSOLIDATION_H
#define CONSOLIDATION_H

#include "module.h"
#include "port.h"
#include "knowledge.h"
#include <time.h>
#include <stdint.h>

#define CONSOLIDATION_INTERVAL 30
#define MAX_CONSOLIDATION_EVENTS 64

typedef struct {
    time_t last_consolidation;
    int events_since_last;
    float consolidation_rate;
} ConsolidationState;

void consolidation_init(void* state);
void consolidation_run(void* state);
void consolidation_cleanup(void* state);

ConsolidationState* consolidation_module_state(void);
Module* consolidation_module(void);

/* Real handler (dummy-handler tranche 2): MSG_NOTIFY with the exact
 * text "event" counts one event since the last consolidation.
 * It never triggers consolidation itself — consolidation_run stays
 * time-gated. Any other type/payload is rejected (-1) with state
 * untouched. */
#define CONSOLIDATION_CMD_MAGIC 0x434f4e31u
typedef enum { CONSOLIDATION_CMD_EVENT=1, CONSOLIDATION_CMD_RUN=2 } ConsolidationCmdOp;
typedef struct { uint32_t magic; int32_t op; } ConsolidationCmdMsg;
/* MSG_REQUEST (handler tranche 4): EVENT counts; RUN invokes the
 * time-gated consolidation_run. Fail-closed. */
int consolidation_handle_message(const Message* msg);

#endif
