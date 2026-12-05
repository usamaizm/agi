#include "return_values.h"
#include <string.h>

static ReturnValuesState state = {0};

void return_values_init(void* state_ptr) {
    ReturnValuesState* rs = (ReturnValuesState*)state_ptr;
    if (!rs) return;
    memset(rs, 0, sizeof(ReturnValuesState));
}

void return_values_run(void* state_ptr) {
    ReturnValuesState* rs = (ReturnValuesState*)state_ptr;
    if (!rs) return;
    rs->nullable_count = 0;
    for (int i = 0; i < rs->return_value_count; i++) {
        if (rs->entries[i].nullable) rs->nullable_count++;
    }
}

void return_values_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int return_values_add(ReturnValuesState* rs, const ReturnValueDescriptor* descriptor) {
    if (!rs || !descriptor || rs->return_value_count >= RETURN_VALUES_MAX) return -1;
    rs->entries[rs->return_value_count] = *descriptor;
    return rs->return_value_count++;
}

const ReturnValueDescriptor* return_values_get(ReturnValuesState* rs, int index) {
    if (!rs || index < 0 || index >= rs->return_value_count) return NULL;
    return &rs->entries[index];
}

int return_values_count(ReturnValuesState* rs) {
    return rs ? rs->return_value_count : 0;
}

ReturnValuesState* return_values_module_state(void) {
    return &state;
}

Module* return_values_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "return_values", &state, return_values_init, return_values_run, return_values_cleanup);
    }
    return &m;
}
