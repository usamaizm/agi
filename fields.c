#include "fields.h"
#include <string.h>

static FieldsState state = {0};

void fields_init(void* state_ptr) {
    FieldsState* fs = (FieldsState*)state_ptr;
    if (!fs) return;
    memset(fs, 0, sizeof(FieldsState));
}

void fields_run(void* state_ptr) {
    FieldsState* fs = (FieldsState*)state_ptr;
    if (!fs) return;
    fs->total_size_bytes = 0;
    for (int i = 0; i < fs->field_count; i++) {
        fs->total_size_bytes += fs->entries[i].size_bytes;
    }
}

void fields_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int fields_add(FieldsState* fs, const FieldDescriptor* descriptor) {
    if (!fs || !descriptor || fs->field_count >= FIELDS_MAX) return -1;
    for (int i = 0; i < fs->field_count; i++) {
        if (strcmp(fs->entries[i].name, descriptor->name) == 0) {
            fs->entries[i] = *descriptor;
            return i;
        }
    }
    fs->entries[fs->field_count] = *descriptor;
    return fs->field_count++;
}

const FieldDescriptor* fields_find(FieldsState* fs, const char* name) {
    if (!fs || !name) return NULL;
    for (int i = 0; i < fs->field_count; i++) {
        if (strcmp(fs->entries[i].name, name) == 0) return &fs->entries[i];
    }
    return NULL;
}

int fields_count(FieldsState* fs) {
    return fs ? fs->field_count : 0;
}

FieldsState* fields_module_state(void) {
    return &state;
}

Module* fields_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "fields", &state, fields_init, fields_run, fields_cleanup);
    }
    return &m;
}
