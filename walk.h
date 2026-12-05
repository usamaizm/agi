#ifndef WALK_H
#define WALK_H

#include "module.h"

typedef struct {
    float speed;
    float direction;
    float distance_walked;
    float stamina;
    int is_walking;
} WalkState;

void walk_init(void* state);
void walk_run(void* state);
void walk_cleanup(void* state);

void walk_set_direction(WalkState* w, float dir);
float walk_get_speed(WalkState* w);
void walk_stop(WalkState* w);

WalkState* walk_module_state(void);
Module* walk_module(void);

#endif
