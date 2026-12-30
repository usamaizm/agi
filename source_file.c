#include "source_file.h"
#include "memory_safety.h"
#include <string.h>

static SourceFileState state = {0};

/* Nonempty text filling the field, zero-padded past the NUL. */
static int source_file_padded_field(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == 0 || i == size) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int source_file_fits(const char* text, size_t size) {
    return text && text[0] != '\0' && strlen(text) < size;
}

void source_file_init(void* state_ptr) {
    SourceFileState* sf = (SourceFileState*)state_ptr;
    if (sf) memset(sf, 0, sizeof(*sf));
}

void source_file_run(void* state_ptr) {
    /* Ticking reports no file and moves no count. */
    (void)state_ptr;
}

void source_file_cleanup(void* state_ptr) {
    SourceFileState* sf = (SourceFileState*)state_ptr;
    if (sf) memset(sf, 0, sizeof(*sf));
}

void source_file_define(SourceFileState* sf, const char* path, const char* module_name) {
    if (!sf || !source_file_fits(path, sizeof(sf->current.path)) ||
        !source_file_fits(module_name, sizeof(sf->current.module_name))) {
        return;
    }
    memset(&sf->current, 0, sizeof(sf->current));
    safe_strcpy(sf->current.path, path, sizeof(sf->current.path));
    safe_strcpy(sf->current.module_name, module_name, sizeof(sf->current.module_name));
    sf->initialized = 1;
}

void source_file_set_counts(SourceFileState* sf, int line_count, int function_count) {
    if (!sf || !sf->initialized || line_count < 0 || function_count < 0) return;
    sf->current.line_count = line_count;
    sf->current.function_count = function_count;
}

void source_file_set_modified(SourceFileState* sf, int modified) {
    if (!sf || !sf->initialized || (modified != 0 && modified != 1)) return;
    sf->current.modified = modified;
}

const SourceFileDescriptor* source_file_descriptor(SourceFileState* sf) {
    if (!sf || !sf->initialized) return NULL;
    return &sf->current;
}

int source_file_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(SourceFileReportMsg)) {
        return -1;
    }
    SourceFileReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!source_file_padded_field(payload.path, sizeof(payload.path)) ||
        !source_file_padded_field(payload.module_name,
                                  sizeof(payload.module_name)) ||
        payload.line_count < 0 || payload.function_count < 0 ||
        (payload.modified != 0 && payload.modified != 1)) {
        return -1;
    }
    memset(&state.current, 0, sizeof(state.current));
    safe_strcpy(state.current.path, payload.path, sizeof(state.current.path));
    safe_strcpy(state.current.module_name, payload.module_name, sizeof(state.current.module_name));
    state.current.line_count = payload.line_count;
    state.current.function_count = payload.function_count;
    state.current.modified = payload.modified;
    state.initialized = 1;
    return 0;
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
