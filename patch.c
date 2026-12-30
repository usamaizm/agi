#include "patch.h"
#include "memory_safety.h"
#include <string.h>

static PatchState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int patch_padded_field(const char* field, size_t size,
                              int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int patch_fits(const char* text, size_t size,
                      int allow_empty) {
    return text && (allow_empty || text[0] != '\0') &&
           strlen(text) < size;
}

static int patch_lines_valid(int line_start, int line_end) {
    return (line_start == 0 && line_end == 0) ||
           (line_start >= 1 && line_end >= line_start);
}

void patch_init(void* state_ptr) {
    PatchState* ps = (PatchState*)state_ptr;
    if (ps) memset(ps, 0, sizeof(*ps));
}

void patch_run(void* state_ptr) {
    /* Ticking applies nothing. */
    (void)state_ptr;
}

void patch_cleanup(void* state_ptr) {
    PatchState* ps = (PatchState*)state_ptr;
    if (ps) memset(ps, 0, sizeof(*ps));
}

void patch_define(PatchState* ps, int id, const char* target_file,
                  const char* summary) {
    if (!ps || id <= 0 ||
        !patch_fits(target_file, sizeof(ps->current.target_file), 0) ||
        !patch_fits(summary, sizeof(ps->current.summary), 1)) {
        return;
    }
    memset(&ps->current, 0, sizeof(ps->current));
    ps->current.id = id;
    safe_strcpy(ps->current.target_file, target_file, sizeof(ps->current.target_file));
    safe_strcpy(ps->current.summary, summary, sizeof(ps->current.summary));
    ps->initialized = 1;
}

void patch_set_lines(PatchState* ps, int line_start, int line_end) {
    if (!ps || !ps->initialized ||
        !patch_lines_valid(line_start, line_end)) {
        return;
    }
    ps->current.line_start = line_start;
    ps->current.line_end = line_end;
}

void patch_set_applied(PatchState* ps, int applied) {
    if (!ps || !ps->initialized ||
        (applied != 0 && applied != 1)) {
        return;
    }
    ps->current.applied = applied;
}

const PatchDescriptor* patch_descriptor(PatchState* ps) {
    if (!ps || !ps->initialized) return NULL;
    return &ps->current;
}

int patch_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(PatchReportMsg)) {
        return -1;
    }
    PatchReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.id <= 0 ||
        !patch_padded_field(payload.target_file,
                            sizeof(payload.target_file), 0) ||
        !patch_padded_field(payload.summary,
                            sizeof(payload.summary), 1) ||
        !patch_lines_valid(payload.line_start, payload.line_end) ||
        (payload.applied != 0 && payload.applied != 1)) {
        return -1;
    }
    memset(&state.current, 0, sizeof(state.current));
    state.current.id = payload.id;
    safe_strcpy(state.current.target_file, payload.target_file, sizeof(state.current.target_file));
    safe_strcpy(state.current.summary, payload.summary, sizeof(state.current.summary));
    state.current.line_start = payload.line_start;
    state.current.line_end = payload.line_end;
    state.current.applied = payload.applied;
    state.initialized = 1;
    return 0;
}

PatchState* patch_module_state(void) {
    return &state;
}

Module* patch_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "patch", &state, patch_init, patch_run, patch_cleanup);
    }
    return &m;
}
