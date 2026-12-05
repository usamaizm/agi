#include "receive.h"
#include "context.h"
#include "memory_safety.h"
#include <string.h>
#include <time.h>
#include <stdlib.h>

void receive_init(void* state) {
    ReceiveState* rs = (ReceiveState*)state;
    rs->queue_head = 0;
    rs->queue_tail = 0;
    rs->queue_size = 0;
    rs->recv_count = 0;
    rs->last_recv_type = 0;
    rs->bytes_received = 0;
}

void receive_run(void* state) {
    ReceiveState* rs = (ReceiveState*)state;
    SystemContext* ctx = agi_context();
    if (!rs || !ctx) return;

    if (rs->queue_size > 0 && (rand() % 100) < 25) {
        char buf[256];
        int type;
        if (receive_poll(rs, "default", &type, buf, sizeof(buf)) == 0) {
            rs->recv_count++;
            emit_action(ctx, 1, 0.08f, 53);
        }
    }

    if (rs->bytes_received > 1024) {
        emit_action(ctx, 1, 0.05f, 53);
    }
}

void receive_cleanup(void* state) {
    (void)state;
}

int receive_push(ReceiveState* rs, const char* port, int type, const void* data, int size) {
    if (!rs || !port || !data) return -1;
    if (rs->queue_size >= RECEIVE_QUEUE_MAX) return -1;
    ReceiveEntry* e = &rs->queue[rs->queue_tail];
    e->type = type;
    strncpy(e->port, port, RECEIVE_PORT_MAX - 1);
    e->port[RECEIVE_PORT_MAX - 1] = '\0';
    int cp = size < 256 ? size : 255;
    memcpy(e->data, data, cp);
    e->data[cp] = '\0';
    e->size = cp;
    rs->queue_tail = (rs->queue_tail + 1) % RECEIVE_QUEUE_MAX;
    rs->queue_size++;
    return 0;
}

int receive_poll(ReceiveState* rs, const char* port, int* out_type, void* out_data, int max_size) {
    if (!rs || !port) return -1;
    for (int i = 0; i < rs->queue_size; i++) {
        int idx = (rs->queue_head + i) % RECEIVE_QUEUE_MAX;
        ReceiveEntry* e = &rs->queue[idx];
        if (strcmp(e->port, port) == 0) {
            if (out_type) *out_type = e->type;
            if (out_data && max_size > 0) {
                int cp = e->size < max_size ? e->size : max_size - 1;
                memcpy(out_data, e->data, cp);
                if (out_type && *out_type == 3) ((char*)out_data)[cp] = '\0';
            }
            rs->recv_count++;
            rs->last_recv_type = e->type;
            rs->bytes_received += e->size;
            for (int j = i; j < rs->queue_size - 1; j++) {
                int from = (rs->queue_head + j + 1) % RECEIVE_QUEUE_MAX;
                int to = (rs->queue_head + j) % RECEIVE_QUEUE_MAX;
                rs->queue[to] = rs->queue[from];
            }
            rs->queue_tail = (rs->queue_tail - 1 + RECEIVE_QUEUE_MAX) % RECEIVE_QUEUE_MAX;
            rs->queue_size--;
            return 0;
        }
    }
    return -1;
}

int receive_peek(ReceiveState* rs, const char* port) {
    if (!rs || !port) return -1;
    for (int i = 0; i < rs->queue_size; i++) {
        int idx = (rs->queue_head + i) % RECEIVE_QUEUE_MAX;
        if (strcmp(rs->queue[idx].port, port) == 0) {
            return rs->queue[idx].type;
        }
    }
    return -1;
}

int receive_int(ReceiveState* rs, const char* port, int* out_val) {
    return receive_poll(rs, port, NULL, out_val, sizeof(int));
}

int receive_float(ReceiveState* rs, const char* port, float* out_val) {
    return receive_poll(rs, port, NULL, out_val, sizeof(float));
}

int receive_str(ReceiveState* rs, const char* port, char* out_str, int max_size) {
    return receive_poll(rs, port, NULL, out_str, max_size);
}

static ReceiveState state = {0};

ReceiveState* receive_module_state(void) {
    return &state;
}

Module* receive_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "receive", &state, receive_init, receive_run, receive_cleanup);
    }
    return &m;
}
