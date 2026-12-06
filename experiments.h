#ifndef EXPERIMENT_H
#define EXPERIMENT_H

#include "module.h"

#define EXPERIMENTS_MAX 64

typedef enum {
    EXPERIMENT_DRAFT = 0,
    EXPERIMENT_RUNNING,
    EXPERIMENT_COMPLETE
} ExperimentStatus;

typedef struct {
    int id;
    char name[48];
    char target_module[32];
    float baseline_score;
    float candidate_score;
    ExperimentStatus status;
} Experiment;

typedef struct {
    Experiment experiments[EXPERIMENTS_MAX];
    int experiment_count;
    int next_id;
} ExperimentsState;

void experiments_init(void* state);
void experiments_run(void* state);
void experiments_cleanup(void* state);

int experiments_create(ExperimentsState* ce, const char* name, const char* target_module, float baseline_score);
int experiments_complete(ExperimentsState* ce, int id, float candidate_score);
const Experiment* experiments_latest(ExperimentsState* ce);

ExperimentsState* experiments_module_state(void);
Module* experiments_module(void);

#endif
