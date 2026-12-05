#include "function.h"
#include <string.h>
#include "context.h"

static FunctionState state = {0};

void function_init(void* state_ptr) {
    FunctionState* fs = (FunctionState*)state_ptr;
    if (!fs) return;
    memset(fs, 0, sizeof(FunctionState));
}

void function_run(void* state_ptr) {
    FunctionState* fs = (FunctionState*)state_ptr;
    if (!fs) return;
    if (fs->initialized && fs->current.callable) {
        context_add_reward(0.1f, 0);
    }
}

void function_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void function_define(FunctionState* fs, const char* name, const char* signature, const char* module_name, int parameter_count) {
    if (!fs || !name || !signature || !module_name) return;
    strncpy(fs->current.name, name, sizeof(fs->current.name) - 1);
    fs->current.name[sizeof(fs->current.name) - 1] = '\0';
    strncpy(fs->current.signature, signature, sizeof(fs->current.signature) - 1);
    fs->current.signature[sizeof(fs->current.signature) - 1] = '\0';
    strncpy(fs->current.module_name, module_name, sizeof(fs->current.module_name) - 1);
    fs->current.module_name[sizeof(fs->current.module_name) - 1] = '\0';
    fs->current.parameter_count = parameter_count;
    fs->current.callable = 1;
    fs->initialized = 1;
}

void function_set_risk(FunctionState* fs, int risk_level) {
    if (!fs) return;
    fs->current.risk_level = risk_level;
}

void function_set_callable(FunctionState* fs, int callable) {
    if (!fs) return;
    fs->current.callable = callable ? 1 : 0;
}

const FunctionDescriptor* function_descriptor(FunctionState* fs) {
    if (!fs || !fs->initialized) return NULL;
    return &fs->current;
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
