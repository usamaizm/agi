#ifndef VALUES_H
#define VALUES_H

#include "module.h"

typedef struct {
    union {
        struct { int a; int b; };
        struct { int x; int y; };
        int raw[2];
    };
    int last_access;
} ValuesState;

void values_init(void* state);
void values_run(void* state);
void values_cleanup(void* state);

int values_set_ab(ValuesState* as, int a, int b);
int values_set_xy(ValuesState* as, int x, int y);
int values_get_raw(ValuesState* as, int index);

ValuesState* values_module_state(void);
Module* values_module(void);

#endif
