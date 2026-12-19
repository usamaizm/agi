#ifndef FUNCTIONS_H
#define FUNCTIONS_H

#include "function.h"

#define FUNCTIONS_MAX 256

typedef struct {
    FunctionDescriptor entries[FUNCTIONS_MAX];
    int function_count;
    int callable_count;
} FunctionsState;

void functions_init(void* state);
void functions_run(void* state);
void functions_cleanup(void* state);

/* Appends exactly: an invalid descriptor, a duplicate
 * name, and a full table reject (-1) instead of silently
 * replacing an entry; callable_count is exact on append. */
int functions_add(FunctionsState* fs, const FunctionDescriptor* descriptor);
const FunctionDescriptor* functions_find(FunctionsState* fs, const char* name);
/* Exactly 0/1 on a recorded function; callable_count
 * stays exact. Anything else rejects (-1). */
int functions_set_callable(FunctionsState* fs, const char* name, int callable);
int functions_count(FunctionsState* fs);

/* Real handler (dummy-handler tranche 20): MSG_NOTIFY
 * FunctionReportMsg appends the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int functions_handle_message(const Message* msg);

FunctionsState* functions_module_state(void);
Module* functions_module(void);

#endif
