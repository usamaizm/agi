#ifndef PARAMETERS_H
#define PARAMETERS_H

#include "parameter.h"

#define PARAMETERS_MAX 512

typedef struct {
    ParameterDescriptor entries[PARAMETERS_MAX];
    int parameter_count;
    int required_count;
} ParametersState;

void parameters_init(void* state);
void parameters_run(void* state);
void parameters_cleanup(void* state);

/* Appends exactly: an invalid descriptor, a duplicate
 * name or position, and a full table reject (-1);
 * required_count is exact on append. */
int parameters_add(ParametersState* ps, const ParameterDescriptor* descriptor);
const ParameterDescriptor* parameters_find(ParametersState* ps, const char* name);
int parameters_count(ParametersState* ps);

/* Real handler (dummy-handler tranche 20): MSG_NOTIFY
 * ParameterReportMsg appends the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int parameters_handle_message(const Message* msg);

ParametersState* parameters_module_state(void);
Module* parameters_module(void);

#endif
