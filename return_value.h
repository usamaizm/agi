#ifndef RETURN_VALUE_H
#define RETURN_VALUE_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define RETURN_VALUE_TYPE_MAX 64
#define RETURN_VALUE_MEANING_MAX 128

typedef struct {
    char type_name[RETURN_VALUE_TYPE_MAX];
    char meaning[RETURN_VALUE_MEANING_MAX];
    int nullable;
    int error_code;
} ReturnValueDescriptor;

typedef struct {
    ReturnValueDescriptor current;
    int initialized;
} ReturnValueState;

void return_value_init(void* state);
void return_value_run(void* state);
void return_value_cleanup(void* state);

/* Records exactly: an empty/over-long type name or an
 * over-long meaning is a no-op (never truncated into a
 * collision); an empty meaning is unreported, not
 * invented. Nullability and the error code reset instead
 * of carrying over stale. */
void return_value_define(ReturnValueState* rs, const char* type_name, const char* meaning);
/* Exactly 0/1 on a defined return value; never coerced. */
void return_value_set_nullable(ReturnValueState* rs, int nullable);
/* Exact producer-reported code on a defined return
 * value; an undefined return value is a no-op. */
void return_value_set_error_code(ReturnValueState* rs, int error_code);
const ReturnValueDescriptor* return_value_descriptor(ReturnValueState* rs);

/* Binary MSG_NOTIFY payload for
 * return_value_handle_message and
 * return_values_handle_message: one producer-reported
 * return-value descriptor, recorded exactly. */
typedef struct {
    char type_name[RETURN_VALUE_TYPE_MAX];  /* nonempty, zero-padded */
    char meaning[RETURN_VALUE_MEANING_MAX]; /* may be empty, zero-padded */
    int32_t nullable;                      /* exactly 0/1 */
    int32_t error_code;                    /* producer-reported, exact */
} ReturnValueReportMsg;

/* Real handler (dummy-handler tranche 20): MSG_NOTIFY
 * ReturnValueReportMsg records the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int return_value_handle_message(const Message* msg);

ReturnValueState* return_value_module_state(void);
Module* return_value_module(void);

#endif
