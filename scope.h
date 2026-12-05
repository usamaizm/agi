#ifndef SCOPE_H
#define SCOPE_H

#include "module.h"
#include <stdlib.h>

#ifdef __GNUC__
#define SCOPE_EXIT(func) __attribute__((cleanup(func)))

static inline void scope_free(void* p) {
    free(*(void**)p);
}
#endif

typedef struct {
    int cleanup_count;
    int last_scope_id;
    int error_count;
} ScopeState;

void scope_init(void* state);
void scope_run(void* state);
void scope_cleanup(void* state);

int scope_enter(ScopeState* ss);
void scope_exit(ScopeState* ss);
int scope_get_count(ScopeState* ss);

ScopeState* scope_module_state(void);
Module* scope_module(void);

#endif
