#ifndef INTUITION_H
#define INTUITION_H

#include "module.h"
#include "port.h"
#include <time.h>

#define MAX_INTUITION_ITEMS 24

typedef struct {
    char description[96];
    float confidence;
    float alignment;
    time_t timestamp;
    int source;
} Intuition;

typedef struct {
    Intuition intuitions[MAX_INTUITION_ITEMS];
    int intuition_count;
    float trust_level;
    time_t last_insight_time;
} IntuitionState;

void intuition_init(void* state);
void intuition_run(void* state);
void intuition_cleanup(void* state);

int intuition_receive(IntuitionState* i, const char* description, float confidence);
int intuition_evaluate(IntuitionState* i);
float intuition_get_trust(IntuitionState* i);

/* Binary MSG_NOTIFY payload for intuition_handle_message. */
typedef struct {
    char description[96]; /* NUL-terminated, zero-padded */
    float confidence;     /* finite, 0..1 */
} IntuitionMsg;

/* Real handler (dummy-handler tranche 3): MSG_NOTIFY with an exact
 * IntuitionMsg records the producer-reported intuition via
 * intuition_receive (source stays unknown, trust_level untouched;
 * nothing is evaluated or accepted). Any other type/size,
 * malformed text field, non-finite/out-of-range confidence, or a
 * full table is rejected (-1) with state untouched. */
int intuition_handle_message(const Message* msg);

IntuitionState* intuition_module_state(void);
Module* intuition_module(void);

#endif
