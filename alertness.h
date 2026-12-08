#ifndef ALERTNESS_H
#define ALERTNESS_H

#include "module.h"
#include <time.h>

#define MAX_ALERTNESS_HISTORY 32
#define ALERTNESS_MIN 0.0f
#define ALERTNESS_MAX 1.0f

typedef struct {
    float level;
    float sustained_focus;
    float distractibility;
    float vigilance;
    time_t timestamp;
} AlertnessSnapshot;

typedef struct {
    AlertnessSnapshot history[MAX_ALERTNESS_HISTORY];
    int history_count;
    float current_level;
    float baseline;
    float fatigue;
    time_t last_update;
    int sustained_cycles;
} AlertnessState;

void alertness_init(void* state);
void alertness_run(void* state);
void alertness_cleanup(void* state);

void alertness_stimulate(AlertnessState* a, float amount);
void alertness_rest(AlertnessState* a);
float alertness_get_level(AlertnessState* a);
float alertness_get_focus(AlertnessState* a);
int alertness_is_alert(AlertnessState* a);

AlertnessState* alertness_module_state(void);
Module* alertness_module(void);

#endif
