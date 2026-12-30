#ifndef RECALL_H
#define RECALL_H

#include "module.h"
#include "port.h"
#include <stdint.h>

typedef struct {
    int memory_count;
    float recall_accuracy;
    float retrieval_latency;
    float last_recall;
} RecallState;

void recall_init(void* state);
void recall_run(void* state);
void recall_cleanup(void* state);

float recall_find(RecallState* rs, const char* query);
float recall_get_accuracy(RecallState* rs);
void recall_log_attempt(RecallState* rs, int success);

RecallState* recall_module_state(void);
Module* recall_module(void);

/* Real handler (dummy-handler tranche 2): MSG_NOTIFY with the exact
 * text "success" or "failure" logs one producer-reported recall
 * attempt via recall_log_attempt. The handler scores nothing
 * itself; accuracy moves only on reported outcomes. Any other
 * type/payload is rejected (-1) with state untouched. */
#define RECALL_CMD_MAGIC 0x52454331u
typedef enum { RECALL_CMD_LOG=1, RECALL_CMD_ACCURACY=2 } RecallCmdOp;
typedef struct { uint32_t magic; int32_t op; int32_t success; } RecallCmdMsg;
/* MSG_REQUEST (handler tranche 4): LOG records outcome; ACCURACY
 * returns 0 only when attempts exist (else abstain -1). */
int recall_handle_message(const Message* msg);

#endif
