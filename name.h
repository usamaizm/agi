#ifndef NAME_H
#define NAME_H

#include "module.h"

typedef struct {
    char text[64];
    int length;
    int hash;
    int flags;
} NameState;

void name_init(void* state);
void name_run(void* state);
void name_cleanup(void* state);

void name_set(NameState* n, const char* text);
void name_get(NameState* n, char* out, int max);
int name_compare(NameState* a, NameState* b);
int name_hash(NameState* n);

NameState* name_module_state(void);
Module* name_module(void);

#endif
