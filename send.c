#include "send.h"
#include "context.h"
#include "memory_safety.h"
#include <string.h>
#include <time.h>
#include <stdlib.h>

void send_init(void* state) {
    SendState* ss = (SendState*)state;
    ss->sent_count = 0;
    ss->last_sent_type = 0;
    ss->bytes_sent = 0;
    ss->error_count = 0;
}

void send_run(void* state) {
    SendState* ss = (SendState*)state;
    SystemContext* ctx = agi_context();
    if (!ss || !ctx) return;

    if (ss->sent_count > 0 && (rand() % 100) < 10) {
        emit_action(ctx, 1, 0.08f, 52);
    }

    if (ss->error_count > 3) {
        emit_action(ctx, 2, 0.15f, 52);
    }
}

void send_cleanup(void* state) {
    (void)state;
}

int send_message(SendState* ss, const char* port, int type, void* data, int size) {
    if (!ss || !port || !data) {
        if (ss) ss->error_count++;
        return -1;
    }
    ss->sent_count++;
    ss->last_sent_type = type;
    ss->bytes_sent += size;
    return size;
}

int send_int_impl(SendState* ss, const char* port, int val) {
    return send_message(ss, port, 1, &val, sizeof(val));
}

int send_float_impl(SendState* ss, const char* port, float val) {
    return send_message(ss, port, 2, &val, sizeof(val));
}

int send_str_impl(SendState* ss, const char* port, char* str) {
    int len = str ? (int)strlen(str) : 0;
    return send_message(ss, port, 3, str, len);
}

static SendState send_state = {0};

SendState* send_module_state(void) {
    return &send_state;
}

Module* send_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "send", &send_state, send_init, send_run, send_cleanup);
    }
    return &m;
}
