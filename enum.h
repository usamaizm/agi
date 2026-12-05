#ifndef ENUM_H
#define ENUM_H

#include "module.h"

#define ENUM_MAX_ENTRIES 32
#define ENUM_NAME_MAX 32

typedef struct {
    char name[ENUM_NAME_MAX];
    int value;
} EnumEntry;

typedef struct {
    EnumEntry entries[ENUM_MAX_ENTRIES];
    int count;
    int last_lookup;
} EnumState;

void enum_init(void* state);
void enum_run(void* state);
void enum_cleanup(void* state);

void enum_register(EnumState* es, const char* name, int value);
int enum_lookup(EnumState* es, const char* name);
int enum_reverse(EnumState* es, int value, char* out, int max);
int enum_count(EnumState* es);

EnumState* enum_module_state(void);
Module* enum_module(void);

#endif
