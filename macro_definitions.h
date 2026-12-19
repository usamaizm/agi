#ifndef MACRO_DEFINITIONS_H
#define MACRO_DEFINITIONS_H

#include "macro_definition.h"

#define MACRO_DEFINITIONS_MAX 512

typedef struct {
    MacroDefinitionDescriptor entries[MACRO_DEFINITIONS_MAX];
    int macro_definition_count;
    int function_like_count;
} MacroDefinitionsState;

void macro_definitions_init(void* state);
void macro_definitions_run(void* state);
void macro_definitions_cleanup(void* state);

/* Appends exactly: an invalid descriptor, a duplicate
 * name, and a full table reject (-1) instead of silently
 * replacing an entry; function_like_count is exact on
 * append. */
int macro_definitions_add(MacroDefinitionsState* mds, const MacroDefinitionDescriptor* descriptor);
const MacroDefinitionDescriptor* macro_definitions_find(MacroDefinitionsState* mds, const char* name);
int macro_definitions_count(MacroDefinitionsState* mds);

/* Real handler (dummy-handler tranche 19): MSG_NOTIFY
 * MacroDefinitionReportMsg appends the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int macro_definitions_handle_message(const Message* msg);

MacroDefinitionsState* macro_definitions_module_state(void);
Module* macro_definitions_module(void);

#endif
