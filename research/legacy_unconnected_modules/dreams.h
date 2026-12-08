#ifndef DREAMS_H
#define DREAMS_H

#include "module.h"

#define MAX_DREAMS 64

typedef struct {
    int max_dreams;
    int dream_log_count;
    int last_dream_recalled;
    int dream_recurring_patterns;
} DreamsState;

void dreams_init(void* state);
void dreams_run(void* state);
void dreams_cleanup(void* state);

void dreams_record(DreamsState* d, int dream_id);
int dreams_recall(DreamsState* d);
int dreams_analyze(DreamsState* d);

DreamsState* dreams_module_state(void);
Module* dreams_module(void);

#endif
