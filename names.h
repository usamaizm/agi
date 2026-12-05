#ifndef NAMES_H
#define NAMES_H

#include "module.h"

#define NAMES_MAX 32

typedef struct {
    char name[64];
    int value;
} NameEntry;

typedef struct {
    NameEntry entries[NAMES_MAX];
    int count;
    int last_found;
} NamesState;

void names_init(void* state);
void names_run(void* state);
void names_cleanup(void* state);

int names_add(NamesState* ns, const char* name, int value);
int names_find(NamesState* ns, const char* name);
int names_remove(NamesState* ns, const char* name);
void names_list(NamesState* ns, char* out, int max);

NamesState* names_module_state(void);
Module* names_module(void);

#endif
