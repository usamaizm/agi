#ifndef DEPRECATED_H
#define DEPRECATED_H

#include "module.h"

#ifdef __GNUC__
#define DEPRECATED(msg) __attribute__((deprecated(msg)))
#define DEPRECATED_ENUM __attribute__((deprecated("enum value is deprecated")))
#else
#define DEPRECATED(msg)
#define DEPRECATED_ENUM
#endif

typedef enum {
    OLD_WAY = 0,
    NEW_WAY = 1,
    LEGACY_WAY DEPRECATED_ENUM = 2,
} DeprecatedEnum;

typedef struct {
    int old_call_count;
    int new_call_count;
    int warning_count;
    char last_function[64];
} DeprecatedState;

void deprecated_init(void* state);
void deprecated_run(void* state);
void deprecated_cleanup(void* state);

DEPRECATED("use deprecated_new_approach instead")
int deprecated_old_approach(int x);

int deprecated_new_approach(int x);
int deprecated_count(DeprecatedState* ds);

DeprecatedState* deprecated_module_state(void);
Module* deprecated_module(void);

#endif
