#ifndef SELF_H
#define SELF_H

#include "module.h"
#include <time.h>

#define MAX_SELF_BELIEFS 24
#define MAX_SELF_NARRATIVE 8
#define MAX_SELF_BELIEF_LEN 64
#define MAX_NARRATIVE_LEN 128

typedef struct {
    char belief[MAX_SELF_BELIEF_LEN];
    float confidence;
    time_t formed;
    int times_reinforced;
} SelfBelief;

typedef struct {
    char narrative[MAX_NARRATIVE_LEN];
    time_t timestamp;
    float impact;
} SelfNarrative;

typedef struct {
    SelfBelief beliefs[MAX_SELF_BELIEFS];
    int belief_count;
    SelfNarrative narratives[MAX_SELF_NARRATIVE];
    int narrative_count;
    char self_name[32];
    float self_esteem;
    float identity_coherence;
    time_t last_reflection;
} SelfState;

void self_init(void* state);
void self_run(void* state);
void self_cleanup(void* state);

int self_add_belief(SelfState* s, const char* belief, float confidence);
int self_add_narrative(SelfState* s, const char* narrative, float impact);
void self_set_name(SelfState* s, const char* name);
const char* self_get_name(SelfState* s);
float self_get_coherence(SelfState* s);

SelfState* self_module_state(void);
Module* self_module(void);

#endif
