#ifndef VARIABLE_H
#define VARIABLE_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define VARIABLE_NAME_MAX 64
#define VARIABLE_TYPE_MAX 48
#define VARIABLE_VALUE_MAX 128
#define VARIABLE_SCOPE_MAX 32

typedef struct {
    char name[VARIABLE_NAME_MAX];
    char type[VARIABLE_TYPE_MAX];
    char value[VARIABLE_VALUE_MAX];
    char scope[VARIABLE_SCOPE_MAX];
    int mutable_flag;
    int initialized;
} VariableDescriptor;

typedef struct {
    VariableDescriptor current;
} VariableState;

void variable_init(void* state);
void variable_run(void* state);
void variable_cleanup(void* state);

/* Records exactly: an empty/over-long name, type, or scope,
 * or a mutable flag other than exactly 0/1, is a no-op
 * (never truncated into a collision, never coerced). The
 * value and initialized flag reset instead of carrying
 * over stale: defining a variable does not initialize it. */
void variable_define(VariableState* vs, const char* name, const char* type, const char* scope, int mutable_flag);
/* Exact value (possibly empty) on a defined variable;
 * an over-long value or an undefined variable is a no-op.
 * Setting a value is what marks the variable initialized. */
void variable_set_value(VariableState* vs, const char* value);
const VariableDescriptor* variable_descriptor(VariableState* vs);

/* Binary MSG_NOTIFY payload for variable_handle_message
 * and variables_handle_message: one producer-reported
 * variable descriptor, recorded exactly. The value field
 * is bounded at 96 by MAX_MESSAGE_SIZE; longer values
 * remain recordable via the explicit API. An uninitialized
 * variable carries no value. */
#define VARIABLE_REPORT_VALUE_MAX 96
typedef struct {
    char name[VARIABLE_NAME_MAX];   /* nonempty, zero-padded */
    char type[VARIABLE_TYPE_MAX];   /* nonempty, zero-padded */
    char value[VARIABLE_REPORT_VALUE_MAX]; /* zero-padded, may be empty */
    char scope[VARIABLE_SCOPE_MAX]; /* nonempty, zero-padded */
    int32_t mutable_flag;           /* exactly 0/1 */
    int32_t initialized;            /* exactly 0/1; 0 => value empty */
} VariableReportMsg;

/* Real handler (dummy-handler tranche 21): MSG_NOTIFY
 * VariableReportMsg records the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int variable_handle_message(const Message* msg);

VariableState* variable_module_state(void);
Module* variable_module(void);

#endif
