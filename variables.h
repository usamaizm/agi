#ifndef VARIABLES_H
#define VARIABLES_H

#include "variable.h"

#define VARIABLES_MAX 256

typedef struct {
    VariableDescriptor entries[VARIABLES_MAX];
    int variable_count;
    int mutable_count;
} VariablesState;

void variables_init(void* state);
void variables_run(void* state);
void variables_cleanup(void* state);

/* Appends exactly: an invalid descriptor, a duplicate
 * name, and a full table reject (-1) instead of silently
 * replacing an entry; mutable_count is exact on append. */
int variables_add(VariablesState* vs, const VariableDescriptor* descriptor);
const VariableDescriptor* variables_find(VariablesState* vs, const char* name);
/* Exact value (possibly empty) on a recorded variable,
 * marking it initialized; an over-long value or an
 * unknown name rejects (-1) instead of truncating. */
int variables_set_value(VariablesState* vs, const char* name, const char* value);
int variables_count(VariablesState* vs);

/* Real handler (dummy-handler tranche 21): MSG_NOTIFY
 * VariableReportMsg appends the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int variables_handle_message(const Message* msg);

VariablesState* variables_module_state(void);
Module* variables_module(void);

#endif
