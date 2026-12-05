#ifndef UNUSED_H
#define UNUSED_H

#include "module.h"

#ifdef __GNUC__
#define UNUSED __attribute__((unused))
#define USED   __attribute__((used))
#else
#define UNUSED
#define USED
#endif

typedef struct {
    int unreferenced_count;
    int referenced_count;
    int total_decls;
    char last_label[64];
} UnusedState;

void unused_init(void* state);
void unused_run(void* state);
void unused_cleanup(void* state);

int unused_referenced_fn(int x);
UNUSED static int unused_static_fn(int x);

UnusedState* unused_module_state(void);
Module* unused_module(void);

#endif
