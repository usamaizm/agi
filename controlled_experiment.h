#ifndef CONTROLLED_EXPERIMENT_H
#define CONTROLLED_EXPERIMENT_H

#include "module.h"

#define CONTROLLED_EXPERIMENT_MAX_EXPERIMENTS 64

typedef enum {
    CONTROLLED_EXPERIMENT_DRAFT = 0,
    CONTROLLED_EXPERIMENT_RUNNING,
    CONTROLLED_EXPERIMENT_COMPLETE
} ControlledExperimentStatus;

typedef struct {
    int id;
    char name[48];
    char target_module[32];
    float baseline_score;
    float candidate_score;
    ControlledExperimentStatus status;
} ControlledExperiment;

typedef struct {
    ControlledExperiment experiments[CONTROLLED_EXPERIMENT_MAX_EXPERIMENTS];
    int experiment_count;
    int next_id;
} ControlledExperimentState;

void controlled_experiment_init(void* state);
void controlled_experiment_run(void* state);
void controlled_experiment_cleanup(void* state);

int controlled_experiment_create(ControlledExperimentState* ce, const char* name, const char* target_module, float baseline_score);
int controlled_experiment_complete(ControlledExperimentState* ce, int id, float candidate_score);
const ControlledExperiment* controlled_experiment_latest(ControlledExperimentState* ce);

ControlledExperimentState* controlled_experiment_module_state(void);
Module* controlled_experiment_module(void);

#endif
