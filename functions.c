#include "functions.h"
#include <string.h>

static FunctionsState state = {0};

void functions_init(void* state_ptr) {
    FunctionsState* fs = (FunctionsState*)state_ptr;
    if (!fs) return;
    memset(fs, 0, sizeof(FunctionsState));
}

void functions_run(void* state_ptr) {
    FunctionsState* fs = (FunctionsState*)state_ptr;
    if (!fs) return;
    fs->callable_count = 0;
    for (int i = 0; i < fs->function_count; i++) {
        if (fs->entries[i].callable) fs->callable_count++;
    }
}

void functions_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int functions_add(FunctionsState* fs, const FunctionDescriptor* descriptor) {
    if (!fs || !descriptor || fs->function_count >= FUNCTIONS_MAX) return -1;
    for (int i = 0; i < fs->function_count; i++) {
        if (strcmp(fs->entries[i].name, descriptor->name) == 0) {
            fs->entries[i] = *descriptor;
            return i;
        }
    }
    fs->entries[fs->function_count] = *descriptor;
    return fs->function_count++;
}

const FunctionDescriptor* functions_find(FunctionsState* fs, const char* name) {
    if (!fs || !name) return NULL;
    for (int i = 0; i < fs->function_count; i++) {
        if (strcmp(fs->entries[i].name, name) == 0) return &fs->entries[i];
    }
    return NULL;
}

int functions_set_callable(FunctionsState* fs, const char* name, int callable) {
    if (!fs || !name) return -1;
    for (int i = 0; i < fs->function_count; i++) {
        if (strcmp(fs->entries[i].name, name) == 0) {
            fs->entries[i].callable = callable ? 1 : 0;
            return 0;
        }
    }
    return -1;
}

int functions_count(FunctionsState* fs) {
    return fs ? fs->function_count : 0;
}

FunctionsState* functions_module_state(void) {
    return &state;
}

Module* functions_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "functions", &state, functions_init, functions_run, functions_cleanup);
    }
    return &m;
}
