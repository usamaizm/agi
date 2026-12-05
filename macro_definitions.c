#include "macro_definitions.h"
#include <string.h>

static MacroDefinitionsState state = {0};

void macro_definitions_init(void* state_ptr) {
    MacroDefinitionsState* mds = (MacroDefinitionsState*)state_ptr;
    if (!mds) return;
    memset(mds, 0, sizeof(MacroDefinitionsState));
}

void macro_definitions_run(void* state_ptr) {
    MacroDefinitionsState* mds = (MacroDefinitionsState*)state_ptr;
    if (!mds) return;
    mds->function_like_count = 0;
    for (int i = 0; i < mds->macro_definition_count; i++) {
        if (mds->entries[i].function_like) mds->function_like_count++;
    }
}

void macro_definitions_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int macro_definitions_add(MacroDefinitionsState* mds, const MacroDefinitionDescriptor* descriptor) {
    if (!mds || !descriptor || mds->macro_definition_count >= MACRO_DEFINITIONS_MAX) return -1;
    for (int i = 0; i < mds->macro_definition_count; i++) {
        if (strcmp(mds->entries[i].name, descriptor->name) == 0) {
            mds->entries[i] = *descriptor;
            return i;
        }
    }
    mds->entries[mds->macro_definition_count] = *descriptor;
    return mds->macro_definition_count++;
}

const MacroDefinitionDescriptor* macro_definitions_find(MacroDefinitionsState* mds, const char* name) {
    if (!mds || !name) return NULL;
    for (int i = 0; i < mds->macro_definition_count; i++) {
        if (strcmp(mds->entries[i].name, name) == 0) return &mds->entries[i];
    }
    return NULL;
}

int macro_definitions_count(MacroDefinitionsState* mds) {
    return mds ? mds->macro_definition_count : 0;
}

MacroDefinitionsState* macro_definitions_module_state(void) {
    return &state;
}

Module* macro_definitions_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "macro_definitions", &state, macro_definitions_init, macro_definitions_run, macro_definitions_cleanup);
    }
    return &m;
}
