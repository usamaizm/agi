#ifndef VALUES_H
#define VALUES_H

#include "module.h"

/* Standard C11 named views over the same two integer slots. */
typedef struct {
    union {
        struct { int a; int b; } ab;
        struct { int x; int y; } xy;
        int raw[2];
    } value;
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
