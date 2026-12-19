 #ifndef AWARENESS_H
 #define AWARENESS_H

#include "module.h"
#include "port.h"
#include <stdbool.h>
#include <time.h>


typedef struct {
    float focus[4];      
    float alertness;       
    struct {
        int modality;   
        float value;
        time_t ts;
    } senses[32];
    int sense_count;
} AwarenessState;

void awareness_init(void* state);
void awareness_run(void* state);
void awareness_cleanup(void* state);


void awareness_feed_sense(int modality, float value);


AwarenessState* awareness_module_state(void);
Module* awareness_module(void);


float awareness_get_alertness(AwarenessState* a);

/* Binary MSG_NOTIFY payload for awareness_handle_message. */
typedef struct {
    int modality; /* 0..3 */
    float value;  /* finite, 0..1 */
} AwarenessSenseMsg;

/* Real handler (dummy-handler tranche 5): MSG_NOTIFY with an exact
 * AwarenessSenseMsg records a producer-reported sense reading. The
 * handler derives no alertness from it: alertness is never moved by
 * message or by awareness_run, and focus is only the plain average
 * of recorded readings. Any other type/size, out-of-range modality
 * or value, or a full sense table is rejected (-1) with state
 * untouched (no silent eviction, no clamping). */
int awareness_handle_message(const Message* msg);

#endif
