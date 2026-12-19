#include "macro_definitions.h"
#include <string.h>

static MacroDefinitionsState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int macro_definitions_field(const char* field, size_t size,
                                   int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int macro_definitions_valid(const MacroDefinitionDescriptor* d) {
    return d &&
           macro_definitions_field(d->name, sizeof(d->name), 0) &&
           macro_definitions_field(d->value, sizeof(d->value), 1) &&
           (d->function_like == 0 || d->function_like == 1) &&
           d->parameter_count >= 0 &&
           (d->function_like == 1 || d->parameter_count == 0);
}

static int macro_definitions_count_valid(const MacroDefinitionsState* mds) {
    return mds->macro_definition_count >= 0 &&
           mds->macro_definition_count <= MACRO_DEFINITIONS_MAX;
}

static void macro_definitions_recount(MacroDefinitionsState* mds) {
    mds->function_like_count = 0;
    for (int i = 0; i < mds->macro_definition_count; i++) {
        if (mds->entries[i].function_like) mds->function_like_count++;
    }
}

void macro_definitions_init(void* state_ptr) {
    MacroDefinitionsState* mds = (MacroDefinitionsState*)state_ptr;
    if (mds) memset(mds, 0, sizeof(*mds));
}

void macro_definitions_run(void* state_ptr) {
    /* The derived count is exact on append; ticking only
     * recomputes the same exact value. */
    MacroDefinitionsState* mds = (MacroDefinitionsState*)state_ptr;
    if (mds && macro_definitions_count_valid(mds)) {
        macro_definitions_recount(mds);
    }
}

void macro_definitions_cleanup(void* state_ptr) {
    MacroDefinitionsState* mds = (MacroDefinitionsState*)state_ptr;
    if (mds) memset(mds, 0, sizeof(*mds));
}

int macro_definitions_add(MacroDefinitionsState* mds, const MacroDefinitionDescriptor* descriptor) {
    if (!mds || !macro_definitions_valid(descriptor) ||
        !macro_definitions_count_valid(mds) ||
        mds->macro_definition_count >= MACRO_DEFINITIONS_MAX) {
        return -1;
    }
    for (int i = 0; i < mds->macro_definition_count; i++) {
        if (strcmp(mds->entries[i].name, descriptor->name) == 0) {
            return -1;
        }
    }
    mds->entries[mds->macro_definition_count] = *descriptor;
    if (descriptor->function_like) mds->function_like_count++;
    return mds->macro_definition_count++;
}

const MacroDefinitionDescriptor* macro_definitions_find(MacroDefinitionsState* mds, const char* name) {
    if (!mds || !name || !macro_definitions_count_valid(mds)) return NULL;
    for (int i = 0; i < mds->macro_definition_count; i++) {
        if (strcmp(mds->entries[i].name, name) == 0) {
            return &mds->entries[i];
        }
    }
    return NULL;
}

int macro_definitions_count(MacroDefinitionsState* mds) {
    return mds && macro_definitions_count_valid(mds)
               ? mds->macro_definition_count
               : 0;
}

int macro_definitions_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(MacroDefinitionReportMsg)) {
        return -1;
    }
    MacroDefinitionReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    MacroDefinitionDescriptor descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    memcpy(descriptor.name, payload.name, sizeof(descriptor.name));
    memcpy(descriptor.value, payload.value, sizeof(payload.value));
    descriptor.function_like = payload.function_like;
    descriptor.parameter_count = payload.parameter_count;
    return macro_definitions_add(&state, &descriptor) < 0 ? -1 : 0;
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
