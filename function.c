#include "function.h"
#include "memory_safety.h"
#include <string.h>

static FunctionState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int function_padded_field(const char* field, size_t size,
                                 int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int function_fits(const char* text, size_t size) {
    return text && text[0] != '\0' && strlen(text) < size;
}

void function_init(void* state_ptr) {
    FunctionState* fs = (FunctionState*)state_ptr;
    if (fs) memset(fs, 0, sizeof(*fs));
}

void function_run(void* state_ptr) {
    /* Ticking calls nothing and moves no flag. */
    (void)state_ptr;
}

void function_cleanup(void* state_ptr) {
    FunctionState* fs = (FunctionState*)state_ptr;
    if (fs) memset(fs, 0, sizeof(*fs));
}

void function_define(FunctionState* fs, const char* name, const char* signature, const char* module_name, int parameter_count) {
    if (!fs || !function_fits(name, sizeof(fs->current.name)) ||
        !function_fits(signature, sizeof(fs->current.signature)) ||
        !function_fits(module_name, sizeof(fs->current.module_name)) ||
        parameter_count < 0) {
        return;
    }
    memset(&fs->current, 0, sizeof(fs->current));
    safe_strcpy(fs->current.name, name, sizeof(fs->current.name));
    safe_strcpy(fs->current.signature, signature, sizeof(fs->current.signature));
    safe_strcpy(fs->current.module_name, module_name, sizeof(fs->current.module_name));
    fs->current.parameter_count = parameter_count;
    fs->initialized = 1;
}

void function_set_risk(FunctionState* fs, int risk_level) {
    if (!fs || !fs->initialized || risk_level < 0) return;
    fs->current.risk_level = risk_level;
}

void function_set_callable(FunctionState* fs, int callable) {
    if (!fs || !fs->initialized ||
        (callable != 0 && callable != 1)) {
        return;
    }
    fs->current.callable = callable;
}

const FunctionDescriptor* function_descriptor(FunctionState* fs) {
    if (!fs || !fs->initialized) return NULL;
    return &fs->current;
}

int function_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(FunctionReportMsg)) {
        return -1;
    }
    FunctionReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!function_padded_field(payload.name, sizeof(payload.name), 0) ||
        !function_padded_field(payload.signature,
                               sizeof(payload.signature), 0) ||
        !function_padded_field(payload.module_name,
                               sizeof(payload.module_name), 0) ||
        payload.parameter_count < 0 || payload.risk_level < 0 ||
        (payload.callable != 0 && payload.callable != 1)) {
        return -1;
    }
    memset(&state.current, 0, sizeof(state.current));
    safe_strcpy(state.current.name, payload.name, sizeof(state.current.name));
    safe_strcpy(state.current.signature, payload.signature, sizeof(state.current.signature));
    safe_strcpy(state.current.module_name, payload.module_name, sizeof(state.current.module_name));
    state.current.parameter_count = payload.parameter_count;
    state.current.risk_level = payload.risk_level;
    state.current.callable = payload.callable;
    state.initialized = 1;
    return 0;
}

FunctionState* function_module_state(void) {
    return &state;
}

Module* function_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "function", &state, function_init, function_run, function_cleanup);
    }
    return &m;
}
