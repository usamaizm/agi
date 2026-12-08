#ifndef CONFUSION_H
#define CONFUSION_H

#include "module.h"
#include <time.h>

#define MAX_AMBIGUITIES 8

typedef struct {
    float confusion_level;
    float clarity_threshold;
    int ambiguous_count;
    time_t last_clarification;
    int need_input;
} ConfusionState;

void confusion_init(void* state);
void confusion_run(void* state);
void confusion_cleanup(void* state);

float confusion_get_level(ConfusionState* c);
void confusion_resolve(ConfusionState* c);

ConfusionState* confusion_module_state(void);
Module* confusion_module(void);

#endif