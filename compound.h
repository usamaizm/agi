#ifndef COMPOUND_H
#define COMPOUND_H

#include "module.h"
#include <stddef.h>
#include <string.h>

#define COMPOUND_STR_MAX 64

typedef enum {
    COMPOUND_NONE = 0,
    COMPOUND_INT,
    COMPOUND_FLOAT,
    COMPOUND_STR
} CompoundType;

typedef struct {
    CompoundType type;
    union {
        int i;
        float f;
        char s[COMPOUND_STR_MAX];
    } data;
} Compound;

typedef struct {
    Compound current;
    int compound_count;
    CompoundType last_type;
} CompoundState;

#ifndef container_of
#define container_of(ptr, type, member) \
    ((type*)((char*)(ptr) - offsetof(type, member)))
#endif

void compound_init(void* state);
void compound_run(void* state);
void compound_cleanup(void* state);

Compound compound_make_int(CompoundState* cs, int val);
Compound compound_make_float(CompoundState* cs, float val);
Compound compound_make_str(CompoundState* cs, const char* str);
int compound_get_int(CompoundState* cs);
float compound_get_float(CompoundState* cs);
const char* compound_get_str(CompoundState* cs);
CompoundType compound_get_type(CompoundState* cs);

CompoundState* compound_module_state(void);
Module* compound_module(void);

#endif
