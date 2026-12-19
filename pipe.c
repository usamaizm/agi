/*
 * pipe.c — bounded byte pipes, exact. Writes are all-or-nothing
 * and reads return only bytes actually written; ticking moves
 * nothing and no activity is stamped before a real write.
 */
#include "pipe.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

void pipe_init(Pipe* p, int source, int dest) {
    if (!p) return;
    memset(p, 0, sizeof(*p));
    p->source_port = source;
    p->dest_port = dest;
    p->active = source >= 0 && dest >= 0;
}

int pipe_write(Pipe* p, const char* data, int len) {
    if (!p || !p->active || !data || len <= 0 ||
        len > PIPE_BUFFER_SIZE - p->count) {
        return -1;
    }
    for (int i = 0; i < len; i++) {
        p->buffer[p->tail] = data[i];
        p->tail = (p->tail + 1) % PIPE_BUFFER_SIZE;
        p->count++;
    }
    return len;
}

int pipe_read(Pipe* p, char* data, int max_len) {
    if (!p || !p->active || !data || max_len <= 0 || p->count == 0) {
        return -1;
    }
    int read = 0;
    while (p->count > 0 && read < max_len) {
        data[read++] = p->buffer[p->head];
        p->head = (p->head + 1) % PIPE_BUFFER_SIZE;
        p->count--;
    }
    return read;
}

int pipe_available(Pipe* p) {
    return p ? p->count : 0;
}

int pipe_full(Pipe* p) {
    return p ? p->count >= PIPE_BUFFER_SIZE : 0;
}

static PipeManagerState pipe_manager_state = {0};

void pipes_init(void* state) {
    PipeManagerState* p = (PipeManagerState*)state;
    if (!p) return;
    memset(p, 0, sizeof(*p));
    /* Seeded declared topology; no bytes have moved. */
    pipe_init(&p->pipes[0], 0, 1);
    pipe_init(&p->pipes[1], 2, 3);
    pipe_init(&p->pipes[2], 4, 5);
    pipe_init(&p->pipes[3], 6, 10);
    p->pipe_count = 4;
}

void pipes_run(void* state) {
    /* Pipes move only by explicit write/read calls. */
    (void)state;
}

void pipes_cleanup(void* state) {
    PipeManagerState* p = (PipeManagerState*)state;
    if (p) {
        printf("[Pipe] Active pipes: %d\n", p->pipe_count);
    }
}

int pipe_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(PipeCreateMsg)) {
        return -1;
    }
    PipeCreateMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.source_port < 0 || payload.dest_port < 0 ||
        pipe_manager_state.pipe_count >= MAX_PIPE_INSTANCES) {
        return -1;
    }
    pipe_init(&pipe_manager_state.pipes[pipe_manager_state.pipe_count],
              payload.source_port, payload.dest_port);
    pipe_manager_state.pipe_count++;
    return 0;
}

PipeManagerState* pipes_module_state(void) {
    return &pipe_manager_state;
}

Module* pipes_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "pipe", &pipe_manager_state,
                      pipes_init, pipes_run, pipes_cleanup);
    }
    return &m;
}
