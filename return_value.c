#include "return_value.h"
#include <string.h>
#include "context.h"

static ReturnValueState state = {0};

void return_value_init(void* state_ptr) {
    ReturnValueState* rs = (ReturnValueState*)state_ptr;
    if (!rs) return;
    memset(rs, 0, sizeof(ReturnValueState));
}

void return_value_run(void* state_ptr) {
    ReturnValueState* rs = (ReturnValueState*)state_ptr;
    if (!rs) return;
    if (rs->initialized && rs->current.type_name[0] != '\0') {
        context_add_reward(0.1f, 0);
    }
}

void return_value_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void return_value_define(ReturnValueState* rs, const char* type_name, const char* meaning) {
    if (!rs || !type_name || !meaning) return;
    strncpy(rs->current.type_name, type_name, sizeof(rs->current.type_name) - 1);
    rs->current.type_name[sizeof(rs->current.type_name) - 1] = '\0';
    strncpy(rs->current.meaning, meaning, sizeof(rs->current.meaning) - 1);
    rs->current.meaning[sizeof(rs->current.meaning) - 1] = '\0';
    rs->initialized = 1;
}

void return_value_set_nullable(ReturnValueState* rs, int nullable) {
    if (!rs) return;
    rs->current.nullable = nullable ? 1 : 0;
}

void return_value_set_error_code(ReturnValueState* rs, int error_code) {
    if (!rs) return;
    rs->current.error_code = error_code;
}

const ReturnValueDescriptor* return_value_descriptor(ReturnValueState* rs) {
    if (!rs || !rs->initialized) return NULL;
    return &rs->current;
}

ReturnValueState* return_value_module_state(void) {
    return &state;
}

Module* return_value_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "return_value", &state, return_value_init, return_value_run, return_value_cleanup);
    }
    return &m;
}
