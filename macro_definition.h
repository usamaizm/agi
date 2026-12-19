#ifndef MACRO_DEFINITION_H
#define MACRO_DEFINITION_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define MACRO_DEFINITION_NAME_MAX 96
#define MACRO_DEFINITION_VALUE_MAX 160

typedef struct {
    char name[MACRO_DEFINITION_NAME_MAX];
    char value[MACRO_DEFINITION_VALUE_MAX];
    int function_like;
    int parameter_count;
} MacroDefinitionDescriptor;

typedef struct {
    MacroDefinitionDescriptor current;
    int initialized;
} MacroDefinitionState;

void macro_definition_init(void* state);
void macro_definition_run(void* state);
void macro_definition_cleanup(void* state);

/* Records exactly: an empty/over-long name or an over-long
 * value is a no-op (never truncated into a collision), and
 * function_like/parameter_count reset instead of carrying
 * over stale. An empty value is a real macro value. */
void macro_definition_define(MacroDefinitionState* md, const char* name, const char* value);
/* Exactly 0/1 with a non-negative parameter count on a
 * defined macro; an object-like macro has no parameters.
 * Anything else is a no-op, never coerced. */
void macro_definition_set_function_like(MacroDefinitionState* md, int function_like, int parameter_count);
const MacroDefinitionDescriptor* macro_definition_descriptor(MacroDefinitionState* md);

/* Binary MSG_NOTIFY payload for
 * macro_definition_handle_message and
 * macro_definitions_handle_message: one producer-reported
 * macro definition, recorded exactly. The value field is
 * narrower than the descriptor's so the payload fits
 * MAX_MESSAGE_SIZE; longer values remain recordable via
 * the explicit API. */
typedef struct {
    char name[MACRO_DEFINITION_NAME_MAX]; /* nonempty, zero-padded */
    char value[152];                      /* may be empty, zero-padded */
    int32_t function_like;                /* exactly 0/1 */
    int32_t parameter_count;              /* >= 0; 0 if object-like */
} MacroDefinitionReportMsg;

/* Real handler (dummy-handler tranche 19): MSG_NOTIFY
 * MacroDefinitionReportMsg records the producer-reported
 * descriptor exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int macro_definition_handle_message(const Message* msg);

MacroDefinitionState* macro_definition_module_state(void);
Module* macro_definition_module(void);

#endif
