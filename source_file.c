#include "source_file.h"
#include <string.h>
#include "context.h"

static SourceFileState state = {0};

void source_file_init(void* state_ptr) {
    SourceFileState* sf = (SourceFileState*)state_ptr;
    if (!sf) return;
    memset(sf, 0, sizeof(SourceFileState));
}

void source_file_run(void* state_ptr) {
    SourceFileState* sf = (SourceFileState*)state_ptr;
    if (!sf) return;
    if (sf->initialized && sf->current.path[0] != '\0') {
        context_add_reward(0.1f, 0);
    }
}

void source_file_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void source_file_define(SourceFileState* sf, const char* path, const char* module_name) {
    if (!sf || !path || !module_name) return;
    strncpy(sf->current.path, path, sizeof(sf->current.path) - 1);
    sf->current.path[sizeof(sf->current.path) - 1] = '\0';
    strncpy(sf->current.module_name, module_name, sizeof(sf->current.module_name) - 1);
    sf->current.module_name[sizeof(sf->current.module_name) - 1] = '\0';
    sf->initialized = 1;
}

void source_file_set_counts(SourceFileState* sf, int line_count, int function_count) {
    if (!sf) return;
    sf->current.line_count = line_count;
    sf->current.function_count = function_count;
}

void source_file_set_modified(SourceFileState* sf, int modified) {
    if (!sf) return;
    sf->current.modified = modified ? 1 : 0;
}

const SourceFileDescriptor* source_file_descriptor(SourceFileState* sf) {
    if (!sf || !sf->initialized) return NULL;
    return &sf->current;
}

SourceFileState* source_file_module_state(void) {
    return &state;
}

Module* source_file_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "source_file", &state, source_file_init, source_file_run, source_file_cleanup);
    }
    return &m;
}
