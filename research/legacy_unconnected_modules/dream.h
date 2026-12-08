#ifndef DREAM_H
#define DREAM_H

#include "module.h"

typedef struct {
    float vividness;
    float coherence;
    float emotional_valence;
    int narrative_fragments;
    int is_dreaming;
} DreamState;

void dream_init(void* state);
void dream_run(void* state);
void dream_cleanup(void* state);

void dream_begin(DreamState* d);
void dream_end(DreamState* d);
float dream_get_vividness(DreamState* d);

DreamState* dream_module_state(void);
Module* dream_module(void);

#endif
