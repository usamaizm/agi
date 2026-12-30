#include "variables.h"
#include "memory_safety.h"
#include <string.h>

static VariablesState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int variables_field(const char* field, size_t size,
                           int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int variables_valid(const VariableDescriptor* d) {
    return d &&
           variables_field(d->name, sizeof(d->name), 0) &&
           variables_field(d->type, sizeof(d->type), 0) &&
           variables_field(d->value, sizeof(d->value), 1) &&
           variables_field(d->scope, sizeof(d->scope), 0) &&
           (d->mutable_flag == 0 || d->mutable_flag == 1) &&
           (d->initialized == 0 || d->initialized == 1) &&
           (d->initialized || d->value[0] == '\0');
}

static int variables_count_valid(const VariablesState* vs) {
    return vs->variable_count >= 0 &&
           vs->variable_count <= VARIABLES_MAX;
}

static void variables_recount(VariablesState* vs) {
    vs->mutable_count = 0;
    for (int i = 0; i < vs->variable_count; i++) {
        if (vs->entries[i].mutable_flag) vs->mutable_count++;
    }
}

void variables_init(void* state_ptr) {
    VariablesState* vs = (VariablesState*)state_ptr;
    if (vs) memset(vs, 0, sizeof(*vs));
}

void variables_run(void* state_ptr) {
    /* The derived count is exact on append; ticking only
     * recomputes the same exact value and assigns nothing. */
    VariablesState* vs = (VariablesState*)state_ptr;
    if (vs && variables_count_valid(vs)) variables_recount(vs);
}

void variables_cleanup(void* state_ptr) {
    VariablesState* vs = (VariablesState*)state_ptr;
    if (vs) memset(vs, 0, sizeof(*vs));
}

int variables_add(VariablesState* vs, const VariableDescriptor* descriptor) {
    if (!vs || !variables_valid(descriptor) ||
        !variables_count_valid(vs) ||
        vs->variable_count >= VARIABLES_MAX) {
        return -1;
    }
    for (int i = 0; i < vs->variable_count; i++) {
        if (strcmp(vs->entries[i].name, descriptor->name) == 0) {
            return -1;
        }
    }
    vs->entries[vs->variable_count] = *descriptor;
    if (descriptor->mutable_flag) vs->mutable_count++;
    return vs->variable_count++;
}

const VariableDescriptor* variables_find(VariablesState* vs, const char* name) {
    if (!vs || !name || !variables_count_valid(vs)) return NULL;
    for (int i = 0; i < vs->variable_count; i++) {
        if (strcmp(vs->entries[i].name, name) == 0) return &vs->entries[i];
    }
    return NULL;
}

int variables_set_value(VariablesState* vs, const char* name, const char* value) {
    if (!vs || !name || !value || !variables_count_valid(vs) ||
        strlen(value) >= sizeof(vs->entries[0].value)) {
        return -1;
    }
    for (int i = 0; i < vs->variable_count; i++) {
        if (strcmp(vs->entries[i].name, name) == 0) {
            memset(vs->entries[i].value, 0,
                   sizeof(vs->entries[i].value));
            safe_strcpy(vs->entries[i].value, value,
                        sizeof(vs->entries[i].value));
            vs->entries[i].initialized = 1;
            return 0;
        }
    }
    return -1;
}

int variables_count(VariablesState* vs) {
    return vs && variables_count_valid(vs) ? vs->variable_count : 0;
}

int variables_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(VariableReportMsg)) {
        return -1;
    }
    VariableReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    VariableDescriptor descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    memcpy(descriptor.name, payload.name, sizeof(descriptor.name));
    memcpy(descriptor.type, payload.type, sizeof(descriptor.type));
    memcpy(descriptor.value, payload.value, sizeof(payload.value));
    memcpy(descriptor.scope, payload.scope, sizeof(descriptor.scope));
    descriptor.mutable_flag = payload.mutable_flag;
    descriptor.initialized = payload.initialized;
    return variables_add(&state, &descriptor) < 0 ? -1 : 0;
}

VariablesState* variables_module_state(void) {
    return &state;
}

Module* variables_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "variables", &state, variables_init, variables_run, variables_cleanup);
    }
    return &m;
}
