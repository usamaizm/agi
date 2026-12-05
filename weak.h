#ifndef WEAK_H
#define WEAK_H

#include "module.h"

#ifdef __GNUC__
#define WEAK __attribute__((weak))
#else
#define WEAK
#endif

typedef struct {
    int override_count;
    int default_count;
    char last_symbol[64];
} WeakState;

#ifdef __GNUC__
int WEAK weak_default_handler(const char* msg);
void weak_install(WeakState* ws, const char* symbol);
int weak_call_default(WeakState* ws, const char* msg);
int weak_get_count(WeakState* ws);
#endif

void weak_init(void* state);
void weak_run(void* state);
void weak_cleanup(void* state);

WeakState* weak_module_state(void);
Module* weak_module(void);

#endif
