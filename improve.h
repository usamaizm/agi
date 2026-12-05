#ifndef IMPROVE_H
#define IMPROVE_H

#include "module.h"

typedef struct {
    float improvement_rate;
    float skill_level;
    int practice_count;
    float last_improvement;
} ImproveState;

void improve_init(void* state);
void improve_run(void* state);
void improve_cleanup(void* state);

void improve_practice(ImproveState* is);
float improve_get_skill(ImproveState* is);
float improve_get_rate(ImproveState* is);

ImproveState* improve_module_state(void);
Module* improve_module(void);

#endif
