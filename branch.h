#ifndef BRANCH_H
#define BRANCH_H

#include "module.h"

#ifdef __GNUC__
#define likely(x) __builtin_expect(!!(x), 1)
#define unlikely(x) __builtin_expect(!!(x), 0)
#else
#define likely(x) (x)
#define unlikely(x) (x)
#endif

typedef struct {
    int taken_count;
    int not_taken_count;
    float prediction_accuracy;
    int last_hint;
} BranchState;

void branch_init(void* state);
void branch_run(void* state);
void branch_cleanup(void* state);

void branch_taken(BranchState* bs);
void branch_not_taken(BranchState* bs);
float branch_accuracy(BranchState* bs);

BranchState* branch_module_state(void);
Module* branch_module(void);

#endif
