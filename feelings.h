#ifndef FEELINGS_H
#define FEELINGS_H

#include "module.h"

#define MAX_FEELINGS 24

typedef struct {
    char name[32];
    float intensity;
    char cause[64];
    long timestamp;
} Feeling;

typedef struct {
    Feeling feelings[MAX_FEELINGS];
    int feeling_count;
    float warmth;
    float comfort;
    float tension;
    long last_feeling_time;
} FeelingsState;

void feelings_init(void* state);
void feelings_run(void* state);
void feelings_cleanup(void* state);

void feelings_sense(FeelingsState* f, const char* feeling, float intensity, const char* cause);
const char* feelings_current(FeelingsState* f);
void feelings_decay(FeelingsState* f);

FeelingsState* feelings_module_state(void);
Module* feelings_module(void);

#endif