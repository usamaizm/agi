#ifndef PARAMETER_H
#define PARAMETER_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define PARAMETER_NAME_MAX 64
#define PARAMETER_TYPE_MAX 64

typedef struct {
    char name[PARAMETER_NAME_MAX];
    char type_name[PARAMETER_TYPE_MAX];
    int position;
    int required;
} ParameterDescriptor;

typedef struct {
    ParameterDescriptor current;
    int initialized;
} ParameterState;

void parameter_init(void* state);
void parameter_run(void* state);
void parameter_cleanup(void* state);

/* Records exactly: an empty/over-long name or type name,
 * or a negative position, is a no-op (never truncated
 * into a collision). The required flag resets instead of
 * carrying over stale, and defining invents no
 * requirement. */
void parameter_define(ParameterState* ps, const char* name, const char* type_name, int position);
/* Exactly 0/1 on a defined parameter; never coerced. */
void parameter_set_required(ParameterState* ps, int required);
const ParameterDescriptor* parameter_descriptor(ParameterState* ps);

/* Binary MSG_NOTIFY payload for parameter_handle_message
 * and parameters_handle_message: one producer-reported
 * parameter descriptor, recorded exactly. */
typedef struct {
    char name[PARAMETER_NAME_MAX];      /* nonempty, zero-padded */
    char type_name[PARAMETER_TYPE_MAX]; /* nonempty, zero-padded */
    int32_t position;                   /* >= 0 */
    int32_t required;                   /* exactly 0/1 */
} ParameterReportMsg;

/* Real handler (dummy-handler tranche 20): MSG_NOTIFY
 * ParameterReportMsg records the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int parameter_handle_message(const Message* msg);

ParameterState* parameter_module_state(void);
Module* parameter_module(void);

#endif
