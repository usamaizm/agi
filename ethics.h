#ifndef ETHICS_H
#define ETHICS_H

#include "module.h"
#include <time.h>

#define MAX_ETHICAL_PRINCIPLES 24
#define MAX_PRINCIPLE_LEN 64
#define MAX_DILEMMAS 16

typedef struct {
    char principle[MAX_PRINCIPLE_LEN];
    float weight;
    int times_upheld;
    time_t established;
} EthicalPrinciple;

typedef struct {
    char dilemma[128];
    int resolved;
    float resolution_confidence;
    time_t timestamp;
} EthicalDilemma;

typedef struct {
    EthicalPrinciple principles[MAX_ETHICAL_PRINCIPLES];
    int principle_count;
    EthicalDilemma dilemmas[MAX_DILEMMAS];
    int dilemma_count;
    float ethical_score;
    time_t last_reasoning;
} EthicsState;

void ethics_init(void* state);
void ethics_run(void* state);
void ethics_cleanup(void* state);

int ethics_add_principle(EthicsState* e, const char* principle, float weight);
int ethics_add_dilemma(EthicsState* e, const char* dilemma);
int ethics_resolve_dilemma(EthicsState* e, int index, float confidence);
float ethics_evaluate(EthicsState* e, const char* action);

EthicsState* ethics_module_state(void);
Module* ethics_module(void);

#endif
