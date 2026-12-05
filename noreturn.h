#ifndef NORETURN_H
#define NORETURN_H

#include "module.h"
#include <stdlib.h>
#include <stdio.h>

#ifdef _MSC_VER
#define NORETURN_ATTR __declspec(noreturn)
#else
#define NORETURN_ATTR _Noreturn
#endif

typedef struct {
    int called_count;
    char last_reason[64];
} NoreturnState;

void noreturn_init(void* state);
void noreturn_run(void* state);
void noreturn_cleanup(void* state);

NORETURN_ATTR void noreturn_abort(const char* reason);
NORETURN_ATTR void noreturn_shutdown(const char* reason);
NORETURN_ATTR void noreturn_panic(const char* file, int line, const char* msg);
void noreturn_fatal(NoreturnState* ns, const char* msg);

NoreturnState* noreturn_module_state(void);
Module* noreturn_module(void);

#endif
