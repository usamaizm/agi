#ifndef EMOTION_H
#define EMOTION_H

#include "module.h"
#include <time.h>

#define EMOTION_CURIOSITY 0
#define EMOTION_REWARD 1
#define EMOTION_ATTENTION 2
#define EMOTION_STRESS 3
#define EMOTION_PLEASURE 4

typedef struct {
    float dimensions[5]; 
    float homeostasis_target[5];
    float drive[5];
    time_t last_update;
} EmotionState;

void emotion_init(void* state);
void emotion_run(void* state);
void emotion_cleanup(void* state);

EmotionState* emotion_module_state(void);
Module* emotion_module(void);

#endif