#include "error.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static ErrorState error_state = {0};

void error_init(void* state) {
    ErrorState* e = (ErrorState*)state;
    if (e) memset(e, 0, sizeof(*e));
}

void error_run(void* state) {
    (void)state;
}

void error_cleanup(void* state) {
    ErrorState* e = (ErrorState*)state;
    if (e && e->active) {
        printf("[Error] Last error: %s (code %d)\n", e->message, (int)e->code);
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
    if (!text || !text[0] || strlen(text) >= MAX_ERROR_MSG) return 0;
    for (const char* p = text; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c < ' ' || c == 0x7f) return 0;
    }
    return 1;
}

static int valid_code(int code) {
    return code >= AGI_ERR_INVALID && code <= AGI_ERR_STATE;
}

static int record_error(ErrorState* e, int code, const char* msg,
                        time_t timestamp) {
    if (e->active) return -1;
    memset(e->message, 0, sizeof(e->message));
    memcpy(e->message, msg, strlen(msg) + 1);
    e->code = (agi_status)code;
    e->timestamp = timestamp;
    e->active = true;
    return 0;
}

void error_set(ErrorState* e, agi_status code, const char* msg) {
    if (!e || !valid_code((int)code) || !valid_message_cstr(msg)) return;
    (void)record_error(e, (int)code, msg, time(NULL));
}

void error_clear(ErrorState* e) {
    if (e) memset(e, 0, sizeof(*e));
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


static int error_handle_command(const Message* msg) {
    if (!msg || msg->is_remote || msg->size != sizeof(ErrorCmdMsg)) return -1;
    ErrorCmdMsg p; memcpy(&p, msg->data, sizeof(p));
    if (p.magic != ERROR_CMD_MAGIC) return -1;
    if (p.op == ERROR_CMD_SET) {
        if (!valid_message_text(p.message, sizeof(p.message)) || !valid_code((int)p.code) ||
            error_has_error(&error_state)) return -1;
        error_set(&error_state, (agi_status)p.code, p.message);
        return error_has_error(&error_state) ? 0 : -1;
    }
    if (p.op == ERROR_CMD_CLEAR) { error_clear(&error_state); return error_has_error(&error_state) ? -1 : 0; }
    if (p.op == ERROR_CMD_QUERY) return error_has_error(&error_state) ? 0 : -1;
    return -1;
}

int error_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return error_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ErrorReportMsg)) {
        return -1;
    }
    ErrorReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!valid_message_text(payload.message, sizeof(payload.message)) ||
        !valid_code((int)payload.code) || payload.timestamp < 0) {
        return -1;
    }
    return record_error(&error_state, (int)payload.code, payload.message,
                        (time_t)payload.timestamp);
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
