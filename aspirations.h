#ifndef ASPIRATIONS_H
#define ASPIRATIONS_H

#include "module.h"
#include "port.h"
#include <stdint.h>

typedef struct {
    int aspiration_count;
    float hope_index;
    float ambition_level;
    int timeline_horizon;
} AspirationsState;

void aspirations_init(void* state);
void aspirations_run(void* state);
void aspirations_cleanup(void* state);

/* Records one more reported aspiration exactly; the goal
 * text is not stored and hope is not raised by fiat. An
 * empty goal or a count that would overflow records
 * nothing. */
void aspirations_add(AspirationsState* a, const char* goal);
/* No completion data is recorded, so progress and
 * fulfillment are unreported (-1) instead of being
 * derived from hope, ambition, and horizon by formula. */
float aspirations_progress(AspirationsState* a);
float aspirations_get_fulfillment(AspirationsState* a);

/* Binary MSG_NOTIFY payload: producer-reported totals,
 * recorded exactly; nothing is aspired to by message.
 * hope/ambition are finite 0..1, count and horizon >= 0. */
typedef struct {
    int32_t aspiration_count; /* >= 0 */
    float hope_index;         /* finite 0..1 */
    float ambition_level;     /* finite 0..1 */
    int32_t timeline_horizon; /* >= 0 */
} AspirationsReportMsg;

/* Real handler (dummy-handler tranche 36): MSG_NOTIFY
 * AspirationsReportMsg records the producer-reported
 * totals exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
#define ASPIRATIONS_CMD_MAGIC 0x41535031u
typedef enum { ASPIRATIONS_CMD_ADD=1 } AspirationsCmdOp;
typedef struct { uint32_t magic; int32_t op; char goal[64]; } AspirationsCmdMsg;
/* Tranche 5: MSG_REQUEST add records one aspiration exactly; hope is
 * not raised by fiat. Remote/bad magic reject. */
int aspirations_handle_message(const Message* msg);

AspirationsState* aspirations_module_state(void);
Module* aspirations_module(void);

#endif
