#include "errors.h"
#include "context.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

static ErrorsState errors_state = {0};

void errors_init(void* state) {
    ErrorsState* es = (ErrorsState*)state;
    es->count = 0;
    es->head = 0;
}

void errors_run(void* state) {
    ErrorsState* es = (ErrorsState*)state;
    SystemContext* ctx = agi_context();
    if (!es || !ctx) return;
    if (es->count > 0 && rand() % 100 < 10) {
        emit_action(ctx, ACTION_PENALTY, 0.02f, 0);
    }
}

void errors_cleanup(void* state) {
    ErrorsState* es = (ErrorsState*)state;
    if (es) {
        printf("[Errors] Total errors logged: %d\n", es->count);
    }
}

void errors_log(ErrorsState* es, int code, const char* msg) {
    if (!es || !msg) return;
    ErrorEntry* entry = &es->errors[es->head];
    entry->code = code;
    strncpy(entry->message, msg, ERR_MSG_SIZE - 1);
    entry->message[ERR_MSG_SIZE - 1] = '\0';
    entry->timestamp = time(NULL);
    es->head = (es->head + 1) % MAX_ERROR_LOG;
    if (es->count < MAX_ERROR_LOG) es->count++;
}

const ErrorEntry* errors_get(ErrorsState* es, int index) {
    if (!es || index < 0 || index >= es->count) return NULL;
    int physical = (es->head - es->count + index + MAX_ERROR_LOG) % MAX_ERROR_LOG;
    return &es->errors[physical];
}

int errors_count(ErrorsState* es) {
    return es ? es->count : 0;
}

void errors_clear(ErrorsState* es) {
    if (es) {
        es->count = 0;
        es->head = 0;
    }
}

ErrorsState* errors_module_state(void) {
    return &errors_state;
}

Module* errors_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "errors", &errors_state,
                     errors_init, errors_run, errors_cleanup);
    }
    return &m;
}
