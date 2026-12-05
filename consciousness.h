#ifndef CONSCIOUSNESS_H
#define CONSCIOUSNESS_H

#include "module.h"

#define MAX_AWARENESS 8

typedef struct {
    char focus[64];
    float attention;
    long timestamp;
} Awareness;

typedef struct {
    int level;
    float metacognition;
    float self_reflection;
    char subject_self[64];
    Awareness current_focus[MAX_AWARENESS];
    int focus_index;
    long last_conscious_thought;
    int thought_depth;
} ConsciousnessState;

void consciousness_init(void* state);
void consciousness_run(void* state);
void consciousness_cleanup(void* state);

void consciousness_notice(ConsciousnessState* c, const char* stimulus);
void consciousness_attend_to(ConsciousnessState* c, const char* subject);
void consciousness_reflect(ConsciousnessState* c, const char* thought);
const char* consciousness_current_focus(ConsciousnessState* c);

ConsciousnessState* consciousness_module_state(void);
Module* consciousness_module(void);

#endif