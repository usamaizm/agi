#include "field.h"
#include <string.h>
#include "context.h"

static FieldState state = {0};

void field_init(void* state_ptr) {
    FieldState* fs = (FieldState*)state_ptr;
    if (!fs) return;
    memset(fs, 0, sizeof(FieldState));
}

void field_run(void* state_ptr) {
    FieldState* fs = (FieldState*)state_ptr;
    if (!fs) return;
    if (fs->initialized && fs->current.name[0] != '\0') {
        context_add_reward(0.1f, 0);
    }
}

void field_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void field_define(FieldState* fs, const char* name, const char* type_name, size_t offset_bytes, size_t size_bytes) {
    if (!fs || !name || !type_name) return;
    strncpy(fs->current.name, name, sizeof(fs->current.name) - 1);
    fs->current.name[sizeof(fs->current.name) - 1] = '\0';
    strncpy(fs->current.type_name, type_name, sizeof(fs->current.type_name) - 1);
    fs->current.type_name[sizeof(fs->current.type_name) - 1] = '\0';
    fs->current.offset_bytes = offset_bytes;
    fs->current.size_bytes = size_bytes;
    fs->initialized = 1;
}

void field_set_mutable(FieldState* fs, int mutable_flag) {
    if (!fs) return;
    fs->current.mutable_flag = mutable_flag ? 1 : 0;
}

const FieldDescriptor* field_descriptor(FieldState* fs) {
    if (!fs || !fs->initialized) return NULL;
    return &fs->current;
}

FieldState* field_module_state(void) {
    return &state;
}

Module* field_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "field", &state, field_init, field_run, field_cleanup);
    }
    return &m;
}
