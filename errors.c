#include "errors.h"
#include "error.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static ErrorsState errors_state = {0};

void errors_init(void* state) {
    ErrorsState* es = (ErrorsState*)state;
    if (es) memset(es, 0, sizeof(*es));
}

void errors_run(void* state) {
    (void)state;
}

void errors_cleanup(void* state) {
    ErrorsState* es = (ErrorsState*)state;
    if (es) {
        printf("[Errors] Total errors logged: %d\n", es->count);
    }
}

static int valid_message_text(const char* text, size_t cap) {
    size_t len = 0;
    while (len < cap && text[len]) {
        unsigned char c = (unsigned char)text[len];
        if (c < ' ' || c == 0x7f) return 0;
        len++;
    }
    if (len == 0 || len == cap) return 0;
    for (size_t i = len + 1; i < cap; i++)
        if (text[i]) return 0;
    return 1;
}

static int valid_message_cstr(const char* text) {
    if (!text || !text[0] || strlen(text) >= ERR_MSG_SIZE) return 0;
    for (const char* p = text; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c < ' ' || c == 0x7f) return 0;
    }
    return 1;
}

static int valid_code(int code) {
    return code >= AGI_ERR_INVALID && code <= AGI_ERR_STATE;
}

static int append_error(ErrorsState* es, int code, const char* msg,
                        time_t timestamp) {
    if (es->count < 0 || es->count >= MAX_ERROR_LOG ||
        es->head < 0 || es->head >= MAX_ERROR_LOG) {
        return -1;
    }
    ErrorEntry* entry = &es->errors[es->head];
    memset(entry, 0, sizeof(*entry));
    memcpy(entry->message, msg, strlen(msg) + 1);
    entry->code = code;
    entry->timestamp = timestamp;
    es->head = (es->head + 1) % MAX_ERROR_LOG;
    es->count++;
    return 0;
}

void errors_log(ErrorsState* es, int code, const char* msg) {
    if (!es || !valid_code(code) || !valid_message_cstr(msg)) return;
    (void)append_error(es, code, msg, time(NULL));
}

const ErrorEntry* errors_get(ErrorsState* es, int index) {
    if (!es || es->count < 0 || es->count > MAX_ERROR_LOG ||
        index < 0 || index >= es->count) {
        return NULL;
    }
    int physical = (es->head - es->count + index + MAX_ERROR_LOG) % MAX_ERROR_LOG;
    return &es->errors[physical];
}

int errors_count(ErrorsState* es) {
    return es ? es->count : 0;
}

void errors_clear(ErrorsState* es) {
    if (es) memset(es, 0, sizeof(*es));
}


static int errors_handle_command(const Message* msg) {
    if (!msg || msg->is_remote || msg->size != sizeof(ErrorsCmdMsg)) return -1;
    ErrorsCmdMsg p; memcpy(&p, msg->data, sizeof(p));
    if (p.magic != ERRORS_CMD_MAGIC) return -1;
    if (p.op == ERRORS_CMD_LOG) {
        if (!valid_message_text(p.message, sizeof(p.message)) || !valid_code((int)p.code)) return -1;
        int before = errors_count(&errors_state);
        errors_log(&errors_state, (int)p.code, p.message);
        return errors_count(&errors_state) == before + 1 ? 0 : -1;
    }
    if (p.op == ERRORS_CMD_CLEAR) { errors_clear(&errors_state); return errors_count(&errors_state)==0 ? 0 : -1; }
    if (p.op == ERRORS_CMD_QUERY) return errors_count(&errors_state) > 0 ? 0 : -1;
    return -1;
}

int errors_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return errors_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ErrorsLogMsg)) {
        return -1;
    }
    ErrorsLogMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!valid_message_text(payload.message, sizeof(payload.message)) ||
        !valid_code((int)payload.code) || payload.timestamp < 0) {
        return -1;
    }
    return append_error(&errors_state, (int)payload.code, payload.message,
                        (time_t)payload.timestamp);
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
