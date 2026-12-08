#ifndef LEARN_H
#define LEARN_H

#include "module.h"
#include <time.h>

#define MAX_LEARNED 64
#define MAX_TEACHERS 8

typedef struct {
    char concept[48];
    float strength;
    time_t learned_at;
    int times_recalled;
} LearnedItem;

typedef struct {
    char teacher[32];
    float trust;
    time_t last_lesson;
} Teacher;

typedef struct {
    LearnedItem learned[MAX_LEARNED];
    int learned_count;
    Teacher teachers[MAX_TEACHERS];
    int teacher_count;
    float learning_rate;
    float retention_rate;
    time_t last_learn;
} LearnState;

void learn_init(void* state);
void learn_run(void* state);
void learn_cleanup(void* state);

int learn_add(LearnState* l, const char* concept, float strength);
int learn_recall(LearnState* l, const char* concept);
int learn_add_teacher(LearnState* l, const char* name, float trust);
int learn_from_teacher(LearnState* l, const char* teacher, const char* concept);

LearnState* learn_module_state(void);
Module* learn_module(void);

#endif