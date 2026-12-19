#ifndef SCOPE_H
#define SCOPE_H

#include "module.h"
#include "port.h"
#include <stdint.h>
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

/* Opens a scope and returns its id, or -1 on overflow. */
int scope_enter(ScopeState* ss);
/* Closes one open scope. Exiting with none open records
 * an error instead of inventing a cleanup. */
void scope_exit(ScopeState* ss);
/* Recorded cleanups, or -1 when no state. */
int scope_get_count(ScopeState* ss);

/* Binary MSG_NOTIFY payload for scope_handle_message:
 * producer-reported scope totals, recorded exactly;
 * no scope is entered or exited by message. */
typedef struct {
    int32_t cleanup_count; /* >= 0, <= last_scope_id */
    int32_t last_scope_id; /* >= 0, as reported */
    int32_t error_count;   /* >= 0, as reported */
} ScopeReportMsg;

/* Real handler (dummy-handler tranche 27): MSG_NOTIFY
 * ScopeReportMsg records the producer-reported totals
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int scope_handle_message(const Message* msg);

ScopeState* scope_module_state(void);
Module* scope_module(void);

#endif
