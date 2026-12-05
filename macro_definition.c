#include "macro_definition.h"
#include <string.h>
#include "context.h"

static MacroDefinitionState state = {0};

void macro_definition_init(void* state_ptr) {
    MacroDefinitionState* md = (MacroDefinitionState*)state_ptr;
    if (!md) return;
    memset(md, 0, sizeof(MacroDefinitionState));
}

void macro_definition_run(void* state_ptr) {
    MacroDefinitionState* md = (MacroDefinitionState*)state_ptr;
    if (!md) return;
    if (md->initialized && md->current.name[0] != '\0') {
        context_add_reward(0.1f, 0);
    }
}

void macro_definition_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void macro_definition_define(MacroDefinitionState* md, const char* name, const char* value) {
    if (!md || !name || !value) return;
    strncpy(md->current.name, name, sizeof(md->current.name) - 1);
    md->current.name[sizeof(md->current.name) - 1] = '\0';
    strncpy(md->current.value, value, sizeof(md->current.value) - 1);
    md->current.value[sizeof(md->current.value) - 1] = '\0';
    md->initialized = 1;
}

void macro_definition_set_function_like(MacroDefinitionState* md, int function_like, int parameter_count) {
    if (!md) return;
    md->current.function_like = function_like ? 1 : 0;
    md->current.parameter_count = parameter_count;
}

const MacroDefinitionDescriptor* macro_definition_descriptor(MacroDefinitionState* md) {
    if (!md || !md->initialized) return NULL;
    return &md->current;
}

MacroDefinitionState* macro_definition_module_state(void) {
    return &state;
}

Module* macro_definition_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "macro_definition", &state, macro_definition_init, macro_definition_run, macro_definition_cleanup);
    }
    return &m;
}
