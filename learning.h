#ifndef LEARNING_H
#define LEARNING_H

#include <stdbool.h>
#include <stddef.h>
#include "module.h"
#include <time.h>

#define MAX_EXPERIENCES 64
#define MAX_PATTERNS 32
#define MAX_SKILLS 16

typedef struct {
    float input[8];
    float output[4];
    float reward;
    time_t timestamp;
    int usage_count;
} Experience;

typedef struct {
    float weights[8];
    float bias;
    float accuracy; /* In-sample running correctness; not held-out accuracy. */
    int sample_count;
    bool active;
} LearningPattern;

/* Caller-owned complete pattern snapshot; restore is explicit and local. */
typedef struct {
    float weights[8];
    float bias;
    float accuracy;
    int sample_count;
    int pattern_index;
    bool valid;
} LearningCheckpoint;

typedef struct {
    char name[24];
    float proficiency;
    int usage_count;
    time_t last_practiced;
    bool learned;
} Skill;

typedef struct {
    Experience experiences[MAX_EXPERIENCES];
    int exp_count;
    int exp_index;

    LearningPattern patterns[MAX_PATTERNS];
    int pattern_count;

    Skill skills[MAX_SKILLS];
    int skill_count;

    float learning_rate;
    float decay_rate;
    float reinforcement_strength;
    int total_learnings;
    int successful_learnings;
    float overall_accuracy; /* Legacy fraction of rewards > 0.5; not task accuracy. */
} LearningState;

void learning_init(void* state);
void learning_run(void* state);
void learning_cleanup(void* state);

int learning_add_experience(LearningState* l, float* input, float* output, float reward);
int learning_recall(LearningState* l, float* input, float* output);
int learning_recall_best(LearningState* l, float* input, float* output);

int learning_add_pattern(LearningState* l, float* weights, float bias);
int learning_recognize_pattern(LearningState* l, float* input);
/* Explicit supervised update of one bounded binary linear pattern. */
int learning_train_pattern(LearningState* l, int pattern_index,
                           const float input[8], float target,
                           float learning_rate);
int learning_pattern_predict(const LearningState* l, int pattern_index,
                             const float input[8], float* probability);
int learning_checkpoint_pattern(const LearningState* l, int pattern_index,
                                LearningCheckpoint* checkpoint);
int learning_restore_pattern(LearningState* l,
                             const LearningCheckpoint* checkpoint);


int learning_acquire_skill(LearningState* l, const char* name);
/* Records practice only; mastery requires separately validated feedback. */
int learning_practice_skill(LearningState* l, const char* name);
float learning_get_skill_proficiency(LearningState* l, const char* name);

LearningState* learning_module_state(void);
Module* learning_module(void);

#endif