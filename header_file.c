#include "header_file.h"
#include <string.h>
#include "context.h"

static HeaderFileState state = {0};

void header_file_init(void* state_ptr) {
    HeaderFileState* hf = (HeaderFileState*)state_ptr;
    if (!hf) return;
    memset(hf, 0, sizeof(HeaderFileState));
}

void header_file_run(void* state_ptr) {
    HeaderFileState* hf = (HeaderFileState*)state_ptr;
    if (!hf) return;
    if (hf->initialized && hf->current.has_guard) {
        context_add_reward(0.1f, 0);
    }
}

void header_file_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void header_file_define(HeaderFileState* hf, const char* path, const char* guard) {
    if (!hf || !path) return;
    strncpy(hf->current.path, path, sizeof(hf->current.path) - 1);
    hf->current.path[sizeof(hf->current.path) - 1] = '\0';
    if (guard) {
        strncpy(hf->current.guard, guard, sizeof(hf->current.guard) - 1);
        hf->current.guard[sizeof(hf->current.guard) - 1] = '\0';
        hf->current.has_guard = 1;
    }
    hf->initialized = 1;
}

void header_file_set_counts(HeaderFileState* hf, int declarations, int includes) {
    if (!hf) return;
    hf->current.declaration_count = declarations;
    hf->current.include_count = includes;
}

const HeaderFileDescriptor* header_file_descriptor(HeaderFileState* hf) {
    if (!hf || !hf->initialized) return NULL;
    return &hf->current;
}

HeaderFileState* header_file_module_state(void) {
    return &state;
}

Module* header_file_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "header_file", &state, header_file_init, header_file_run, header_file_cleanup);
    }
    return &m;
}
