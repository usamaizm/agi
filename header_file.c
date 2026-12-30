#include "header_file.h"
#include "memory_safety.h"
#include <string.h>

static HeaderFileState state = {0};

/* Text filling the field, zero-padded past the NUL; empty
 * text is valid only when allow_empty is set. */
static int header_file_padded_field(const char* field, size_t size,
                                    int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

void header_file_init(void* state_ptr) {
    HeaderFileState* hf = (HeaderFileState*)state_ptr;
    if (hf) memset(hf, 0, sizeof(*hf));
}

void header_file_run(void* state_ptr) {
    /* Ticking reports no header and moves no count. */
    (void)state_ptr;
}

void header_file_cleanup(void* state_ptr) {
    HeaderFileState* hf = (HeaderFileState*)state_ptr;
    if (hf) memset(hf, 0, sizeof(*hf));
}

void header_file_define(HeaderFileState* hf, const char* path, const char* guard) {
    if (!hf || !path || path[0] == '\0' ||
        strlen(path) >= sizeof(hf->current.path) ||
        (guard && strlen(guard) >= sizeof(hf->current.guard))) {
        return;
    }
    memset(&hf->current, 0, sizeof(hf->current));
    safe_strcpy(hf->current.path, path, sizeof(hf->current.path));
    if (guard && guard[0] != '\0') {
        safe_strcpy(hf->current.guard, guard, sizeof(hf->current.guard));
        hf->current.has_guard = 1;
    }
    hf->initialized = 1;
}

void header_file_set_counts(HeaderFileState* hf, int declarations, int includes) {
    if (!hf || !hf->initialized || declarations < 0 || includes < 0) return;
    hf->current.declaration_count = declarations;
    hf->current.include_count = includes;
}

const HeaderFileDescriptor* header_file_descriptor(HeaderFileState* hf) {
    if (!hf || !hf->initialized) return NULL;
    return &hf->current;
}

int header_file_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(HeaderFileReportMsg)) {
        return -1;
    }
    HeaderFileReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!header_file_padded_field(payload.path, sizeof(payload.path), 0) ||
        !header_file_padded_field(payload.guard, sizeof(payload.guard), 1) ||
        payload.declaration_count < 0 || payload.include_count < 0 ||
        (payload.has_guard != 0 && payload.has_guard != 1) ||
        (payload.has_guard == 1) != (payload.guard[0] != '\0')) {
        return -1;
    }
    memset(&state.current, 0, sizeof(state.current));
    safe_strcpy(state.current.path, payload.path, sizeof(state.current.path));
    safe_strcpy(state.current.guard, payload.guard, sizeof(state.current.guard));
    state.current.declaration_count = payload.declaration_count;
    state.current.include_count = payload.include_count;
    state.current.has_guard = payload.has_guard;
    state.initialized = 1;
    return 0;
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
