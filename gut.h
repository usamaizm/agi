#ifndef GUT_H
#define GUT_H

#include "module.h"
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

GutState* gut_module_state(void);
Module* gut_module(void);

#endif