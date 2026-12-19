#ifndef RETURN_VALUES_H
#define RETURN_VALUES_H

#include "return_value.h"

#define RETURN_VALUES_MAX 256

typedef struct {
    ReturnValueDescriptor entries[RETURN_VALUES_MAX];
    int return_value_count;
    int nullable_count;
} ReturnValuesState;

void return_values_init(void* state);
void return_values_run(void* state);
void return_values_cleanup(void* state);

/* Appends exactly: an invalid descriptor, an exact
 * duplicate, and a full table reject (-1);
 * nullable_count is exact on append. */
int return_values_add(ReturnValuesState* rs, const ReturnValueDescriptor* descriptor);
const ReturnValueDescriptor* return_values_get(ReturnValuesState* rs, int index);
int return_values_count(ReturnValuesState* rs);

/* Real handler (dummy-handler tranche 20): MSG_NOTIFY
 * ReturnValueReportMsg appends the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int return_values_handle_message(const Message* msg);

ReturnValuesState* return_values_module_state(void);
Module* return_values_module(void);

#endif
