#include "error.h"
#include "context.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

static ErrorState error_state = {0};

void error_init(void* state) {
    ErrorState* e = (ErrorState*)state;
    e->active = false;
    e->code = AGI_OK;
    e->message[0] = '\0';
    e->timestamp = 0;
}

void error_run(void* state) {
    ErrorState* e = (ErrorState*)state;
    SystemContext* ctx = agi_context();
    if (!e || !ctx) return;
    if (e->active && rand() % 100 < 30) {
        e->active = false;
        emit_action(ctx, ACTION_REWARD, 0.05f, 0);
    }
}

void error_cleanup(void* state) {
    ErrorState* e = (ErrorState*)state;
    if (e && e->active) {
        printf("[Error] Last error: %s (code %d)\n", e->message, (int)e->code);
    }
}

void error_set(ErrorState* e, agi_status code, const char* msg) {
    if (!e || !msg) return;
    e->code = code;
    strncpy(e->message, msg, MAX_ERROR_MSG - 1);
    e->message[MAX_ERROR_MSG - 1] = '\0';
    e->active = true;
    e->timestamp = time(NULL);
}

void error_clear(ErrorState* e) {
    if (!e) return;
    e->active = false;
    e->code = AGI_OK;
    e->message[0] = '\0';
}

const char* error_get_message(ErrorState* e) {
    return e ? e->message : "";
}

agi_status error_get_code(ErrorState* e) {
    return e ? e->code : AGI_ERR_INVALID;
}

bool error_has_error(ErrorState* e) {
    return e && e->active;
}

ErrorState* error_module_state(void) {
    return &error_state;
}

Module* error_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "error", &error_state,
                     error_init, error_run, error_cleanup);
    }
    return &m;
}
