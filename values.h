#ifndef VALUES_H
#define VALUES_H

/*
 * ValuesState stores two named views over the same pair of integers.
 * The union members are named so the public header is warning-clean under
 * strict MSVC /W4 /WX as well as standard C11 compilers.
 */

#include "module.h"

typedef struct {
    int a;
    int b;
} ValuesAB;

typedef struct {
    int x;
    int y;
} ValuesXY;

typedef struct {
    union {
        ValuesAB ab;
        ValuesXY xy;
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
