#ifndef INTUITION_H
#define INTUITION_H

#include "module.h"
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

IntuitionState* intuition_module_state(void);
Module* intuition_module(void);

#endif