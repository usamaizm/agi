 #ifndef AWARENESS_H
 #define AWARENESS_H

#include "module.h"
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

#endif
