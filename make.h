#ifndef MAKE_H
#define MAKE_H

#include "module.h"

#define MAX_MAKE_TARGETS 16
#define MAX_BUILD_RULES 8

/* Target metadata only; recipe execution is not implemented. */

typedef struct {
    char name[32];
    char recipe[128];
    char dependencies[64];
    int is_built;
    long last_build;
} MakeTarget;

typedef struct {
    MakeTarget targets[MAX_MAKE_TARGETS];
    int target_count;
    char current_target[32];
    int verbose;
    long last_build_time;
} MakeState;

void make_init(void* state);
void make_run(void* state);
void make_cleanup(void* state);

int make_add_target(MakeState* m, const char* name, const char* recipe, const char* deps);
/* Returns -1 until recipes are actually executed and verified. */
int make_build(MakeState* m, const char* target);
void make_clean(MakeState* m);

MakeState* make_module_state(void);
Module* make_module(void);

#endif