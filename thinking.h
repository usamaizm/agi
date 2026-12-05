#ifndef THINKING_H
#define THINKING_H

#include "module.h"

#define MAX_THOUGHTS 64

typedef struct {
    char thought[128];
    float depth;
    int category; 
    long timestamp;
    int iterations;
} Thought;

typedef struct {
    Thought thoughts[MAX_THOUGHTS];
    int thought_count;
    float current_depth;
    int thinking_mode;
    long last_think_time;
} ThinkingState;

void thinking_init(void* state);
void thinking_run(void* state);
void thinking_cleanup(void* state);

int thinking_add(ThinkingState* t, const char* thought, int category);
int thinking_analyze(ThinkingState* t);
void thinking_set_mode(ThinkingState* t, int mode);

ThinkingState* thinking_module_state(void);
Module* thinking_module(void);

#endif