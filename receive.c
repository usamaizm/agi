#include "receive.h"

#include <limits.h>
#include <string.h>

static ReceiveState state = {0};

static int receive_padded(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int receive_queue_valid(const ReceiveState* rs) {
    return rs && rs->queue_head >= 0 &&
           rs->queue_head < RECEIVE_QUEUE_MAX &&
           rs->queue_tail >= 0 &&
           rs->queue_tail < RECEIVE_QUEUE_MAX &&
           rs->queue_size >= 0 &&
           rs->queue_size <= RECEIVE_QUEUE_MAX &&
           rs->queue_tail ==
               (rs->queue_head + rs->queue_size) % RECEIVE_QUEUE_MAX;
}

void receive_init(void* state_ptr) {
    ReceiveState* rs = (ReceiveState*)state_ptr;
    if (!rs) return;
    memset(rs, 0, sizeof(ReceiveState));
}

void receive_run(void* state_ptr) {
    /* Ticking receives nothing. */
    (void)state_ptr;
}

void receive_cleanup(void* state_ptr) {
    receive_init(state_ptr);
}

int receive_push(ReceiveState* rs, const char* port, int type, const void* data, int size) {
    if (!receive_queue_valid(rs) || !port || !port[0] ||
        strlen(port) >= RECEIVE_PORT_MAX || type == 0 ||
        size < 0 || size > 255 || (size > 0 && !data) ||
        rs->queue_size >= RECEIVE_QUEUE_MAX) {
        return -1; /* never truncates into a collision */
    }
    ReceiveEntry* e = &rs->queue[rs->queue_tail];
    memset(e, 0, sizeof(*e));
    e->type = type;
    memcpy(e->port, port, strlen(port) + 1);
    if (size > 0) memcpy(e->data, data, (size_t)size);
    e->size = size;
    rs->queue_tail = (rs->queue_tail + 1) % RECEIVE_QUEUE_MAX;
    rs->queue_size++;
    return 0;
}

int receive_poll(ReceiveState* rs, const char* port, int* out_type, void* out_data, int max_size) {
    if (!receive_queue_valid(rs) || !port || !port[0] ||
        strlen(port) >= RECEIVE_PORT_MAX ||
        rs->recv_count < 0 || rs->recv_count >= INT_MAX ||
        rs->bytes_received < 0) {
        return -1;
    }
    for (int i = 0; i < rs->queue_size; i++) {
        int idx = (rs->queue_head + i) % RECEIVE_QUEUE_MAX;
        ReceiveEntry* e = &rs->queue[idx];
        if (strcmp(e->port, port) != 0) continue;
        if (e->size < 0 || e->size > 255 ||
            rs->bytes_received > INT_MAX - e->size ||
            (out_data && (max_size < e->size ||
                          (e->type == 3 && max_size <= e->size)))) {
            return -1; /* entry stays queued, nothing truncated */
        }
        if (out_type) *out_type = e->type;
        if (out_data && e->size > 0) {
            memcpy(out_data, e->data, (size_t)e->size);
        }
        if (out_data && e->type == 3) {
            ((char*)out_data)[e->size] = '\0';
        }
        rs->recv_count++;
        rs->last_recv_type = e->type;
        rs->bytes_received += e->size;
        for (int j = i; j < rs->queue_size - 1; j++) {
            int from = (rs->queue_head + j + 1) % RECEIVE_QUEUE_MAX;
            int to = (rs->queue_head + j) % RECEIVE_QUEUE_MAX;
            rs->queue[to] = rs->queue[from];
        }
        rs->queue_tail =
            (rs->queue_tail - 1 + RECEIVE_QUEUE_MAX) % RECEIVE_QUEUE_MAX;
        rs->queue_size--;
        memset(&rs->queue[rs->queue_tail], 0, sizeof(ReceiveEntry));
        return 0;
    }
    return -1;
}

int receive_peek(ReceiveState* rs, const char* port) {
    if (!receive_queue_valid(rs) || !port || !port[0] ||
        strlen(port) >= RECEIVE_PORT_MAX) {
        return -1;
    }
    for (int i = 0; i < rs->queue_size; i++) {
        int idx = (rs->queue_head + i) % RECEIVE_QUEUE_MAX;
        if (strcmp(rs->queue[idx].port, port) == 0) {
            return rs->queue[idx].type;
        }
    }
    return -1;
}

int receive_int(ReceiveState* rs, const char* port, int* out_val) {
    if (!out_val) return -1;
    return receive_poll(rs, port, NULL, out_val, sizeof(int));
}

int receive_float(ReceiveState* rs, const char* port, float* out_val) {
    if (!out_val) return -1;
    return receive_poll(rs, port, NULL, out_val, sizeof(float));
}

int receive_str(ReceiveState* rs, const char* port, char* out_str, int max_size) {
    if (!out_str) return -1;
    return receive_poll(rs, port, NULL, out_str, max_size);
}

int receive_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ReceiveReportMsg)) {
        return -1;
    }
    ReceiveReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.type == 0 || payload.size < 0 ||
        payload.size > RECEIVE_REPORT_DATA_MAX ||
        !receive_padded(payload.port, sizeof(payload.port))) {
        return -1;
    }
    for (int i = payload.size; i < RECEIVE_REPORT_DATA_MAX; i++) {
        if (payload.data[i] != '\0') return -1;
    }
    return receive_push(&state, payload.port, payload.type,
                        payload.data, payload.size);
}

ReceiveState* receive_module_state(void) {
    return &state;
}

Module* receive_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "receive", &state, receive_init, receive_run,
                      receive_cleanup);
    }
    return &m;
}
