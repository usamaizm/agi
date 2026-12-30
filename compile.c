#include "compile.h"
#include "memory_safety.h"
#include <string.h>

static CompileState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty allowed (unreported). */
static int compile_padded_field(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

void compile_init(void* state_ptr) {
    if (state_ptr) memset(state_ptr, 0, sizeof(CompileState));
}

void compile_run(void* state_ptr) {
    /* Ticking compiles nothing. */
    (void)state_ptr;
}

void compile_cleanup(void* state_ptr) {
    if (state_ptr) memset(state_ptr, 0, sizeof(CompileState));
}

void compile_feed(CompileState* cs, const char* source) {
    if (!cs || !source ||
        strlen(source) >= sizeof(cs->source_text)) {
        return;
    }
    memset(cs, 0, sizeof(*cs));
    safe_strcpy(cs->source_text, source, sizeof(cs->source_text));
}

void compile_execute(CompileState* cs) {
    /* Refused: no compiler exists, so no compiled flag,
     * output size, error, or timing is fabricated. */
    (void)cs;
}

void compile_get_output(CompileState* cs, char* out, int max) {
    if (!cs || !out || max <= 0) return;
    out[0] = '\0';
}

void compile_reset(CompileState* cs) {
    if (cs) memset(cs, 0, sizeof(*cs));
}

int compile_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(CompileReportMsg)) {
        return -1;
    }
    CompileReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!compile_padded_field(payload.source_text,
                              sizeof(payload.source_text)) ||
        !compile_padded_field(payload.error_msg,
                              sizeof(payload.error_msg)) ||
        (payload.compiled != 0 && payload.compiled != 1) ||
        payload.error_count < 0 || payload.output_size < 0 ||
        payload.compile_time_ms < 0 ||
        (payload.compiled && payload.source_text[0] == '\0') ||
        (payload.output_size > 0 && !payload.compiled)) {
        return -1;
    }
    memset(&state, 0, sizeof(state));
    safe_strcpy(state.source_text, payload.source_text,
                sizeof(state.source_text));
    safe_strcpy(state.error_msg, payload.error_msg, sizeof(state.error_msg));
    state.compiled = payload.compiled;
    state.error_count = payload.error_count;
    state.output_size = payload.output_size;
    state.compile_time_ms = (long)payload.compile_time_ms;
    return 0;
}

CompileState* compile_module_state(void) {
    return &state;
}

Module* compile_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "compile", &state, compile_init, compile_run, compile_cleanup);
    }
    return &m;
}
