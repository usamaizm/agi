#include "compiler.h"
#include "memory_safety.h"
#include <string.h>

static CompilerState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty allowed (unreported). */
static int compiler_padded_field(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static void compiler_reset(CompilerState* cs) {
    memset(cs, 0, sizeof(*cs));
    cs->optimization_level = -1;
}

void compiler_init(void* state_ptr) {
    /* Invents no optimization level, pass count, target
     * format, or version. */
    if (state_ptr) compiler_reset((CompilerState*)state_ptr);
}

void compiler_run(void* state_ptr) {
    /* Ticking runs no passes. */
    (void)state_ptr;
}

void compiler_cleanup(void* state_ptr) {
    if (state_ptr) compiler_reset((CompilerState*)state_ptr);
}

void compiler_set_optimization(CompilerState* cs, int level) {
    if (!cs || level < 0 || level > 3) return;
    cs->optimization_level = level;
}

void compiler_run_pass(CompilerState* cs, int pass_id) {
    /* Refused: no pass executor exists. */
    (void)cs;
    (void)pass_id;
}

int compiler_get_progress(CompilerState* cs) {
    if (!cs || cs->pass_count <= 0 ||
        cs->passes_completed < 0 ||
        cs->passes_completed > cs->pass_count) {
        return -1;
    }
    return (int)(((long long)cs->passes_completed * 100) /
                 cs->pass_count);
}

int compiler_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(CompilerReportMsg)) {
        return -1;
    }
    CompilerReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!compiler_padded_field(payload.target_format,
                               sizeof(payload.target_format)) ||
        !compiler_padded_field(payload.compiler_version,
                               sizeof(payload.compiler_version)) ||
        payload.optimization_level < -1 ||
        payload.optimization_level > 3 ||
        payload.pass_count < 0 || payload.passes_completed < 0 ||
        payload.passes_completed > payload.pass_count ||
        payload.warnings < 0 || payload.errors < 0) {
        return -1;
    }
    memset(&state, 0, sizeof(state));
    safe_strcpy(state.target_format, payload.target_format,
                sizeof(state.target_format));
    safe_strcpy(state.compiler_version, payload.compiler_version,
                sizeof(state.compiler_version));
    state.optimization_level = payload.optimization_level;
    state.pass_count = payload.pass_count;
    state.passes_completed = payload.passes_completed;
    state.warnings = payload.warnings;
    state.errors = payload.errors;
    return 0;
}

CompilerState* compiler_module_state(void) {
    return &state;
}

Module* compiler_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "compiler", &state, compiler_init, compiler_run, compiler_cleanup);
    }
    return &m;
}
