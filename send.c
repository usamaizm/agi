#include "send.h"

#include <string.h>

static SendState send_state = {0};

void send_init(void* state) {
    SendState* ss = (SendState*)state;
    if (!ss) return;
    memset(ss, 0, sizeof(SendState));
}

void send_run(void* state) {
    /* Ticking sends nothing. */
    (void)state;
}

void send_cleanup(void* state) {
    send_init(state);
}

int send_message(SendState* ss, const char* port, int type, void* data, int size) {
    (void)type;
    (void)data;
    if (!ss || !port || !port[0] || size < 0) return -1;
    /* No send transport exists: refuse rather than counting
     * a send to a port that was never looked up. */
    return -1;
}

int send_int_impl(SendState* ss, const char* port, int val) {
    return send_message(ss, port, 1, &val, sizeof(val));
}

int send_float_impl(SendState* ss, const char* port, float val) {
    return send_message(ss, port, 2, &val, sizeof(val));
}

int send_str_impl(SendState* ss, const char* port, char* str) {
    if (!str) return -1;
    return send_message(ss, port, 3, str, (int)strlen(str));
}

int send_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(SendReportMsg)) {
        return -1;
    }
    SendReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.sent_count < 0 || payload.bytes_sent < 0 ||
        payload.error_count < 0 ||
        (payload.sent_count == 0 &&
         (payload.bytes_sent != 0 || payload.last_sent_type != 0)) ||
        (payload.sent_count > 0 && payload.last_sent_type == 0)) {
        return -1;
    }
    send_state.sent_count = payload.sent_count;
    send_state.last_sent_type = payload.last_sent_type;
    send_state.bytes_sent = payload.bytes_sent;
    send_state.error_count = payload.error_count;
    return 0;
}

SendState* send_module_state(void) {
    return &send_state;
}

Module* send_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "send", &send_state, send_init, send_run,
                      send_cleanup);
    }
    return &m;
}
