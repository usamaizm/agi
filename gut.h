#ifndef GUT_H
#define GUT_H

#include "module.h"
#include "port.h"
#include <time.h>

#define MAX_GUT_FEELINGS 16

typedef struct {
    char feeling[48];
    float intensity;
    float urgency;
    time_t timestamp;
} GutFeeling;

typedef struct {
    GutFeeling feelings[MAX_GUT_FEELINGS];
    int feeling_count;
    float overall_state;
    time_t last_gut_check;
} GutState;

void gut_init(void* state);
void gut_run(void* state);
void gut_cleanup(void* state);

int gut_feel(GutState* g, const char* feeling, float intensity);
int gut_respond(GutState* g);
float gut_get_state(GutState* g);

/* Binary MSG_NOTIFY payload for gut_handle_message. */
typedef struct {
    char feeling[48]; /* NUL-terminated, zero-padded */
    float intensity;  /* finite, 0..1 */
} GutFeelingMsg;

/* Real handler (dummy-handler tranche 3): MSG_NOTIFY with an exact
 * GutFeelingMsg records the producer-reported feeling via gut_feel
 * (urgency is the clamped intensity, per gut_feel; nothing is
 * randomized). Any other type/size, malformed text field,
 * non-finite/out-of-range intensity, or a full table is rejected
 * (-1) with state untouched. */
int gut_handle_message(const Message* msg);

GutState* gut_module_state(void);
Module* gut_module(void);

#endif
