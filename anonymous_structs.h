#ifndef ANONYMOUS_STRUCTS_H
#define ANONYMOUS_STRUCTS_H

#include "module.h"

typedef struct {
    union {
        struct { int a; int b; };
        struct { int x; int y; };
        int raw[2];
    };
    int last_access;
} AnonymousStructsState;

void anonymous_structs_init(void* state);
void anonymous_structs_run(void* state);
void anonymous_structs_cleanup(void* state);

int anonymous_structs_set_ab(AnonymousStructsState* as, int a, int b);
int anonymous_structs_set_xy(AnonymousStructsState* as, int x, int y);
int anonymous_structs_get_raw(AnonymousStructsState* as, int index);

AnonymousStructsState* anonymous_structs_module_state(void);
Module* anonymous_structs_module(void);

#endif
