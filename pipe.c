#include "pipe.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

void pipe_init(Pipe* p, int source, int dest) {
    if (!p) return;
    p->head = 0;
    p->tail = 0;
    p->count = 0;
    p->source_port = source;
    p->dest_port = dest;
    p->active = 1;
}

int pipe_write(Pipe* p, const char* data, int len) {
    if (!p || !data || len <= 0 || pipe_full(p)) return -1;
    
    int written = 0;
    for (int i = 0; i < len && p->count < PIPE_BUFFER_SIZE; i++) {
        p->buffer[p->tail] = data[i];
        p->tail = (p->tail + 1) % PIPE_BUFFER_SIZE;
        p->count++;
        written++;
    }
    return written;
}

int pipe_read(Pipe* p, char* data, int max_len) {
    if (!p || !data || max_len <= 0 || pipe_available(p) == 0) return -1;
    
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
static Module pipe_mod;

void pipes_init(void* state) {
    PipeManagerState* p = (PipeManagerState*)state;
    p->pipe_count = 0;
    p->last_activity = time(NULL);

    pipe_init(&p->pipes[0], 0, 1);
    pipe_init(&p->pipes[1], 2, 3);
    pipe_init(&p->pipes[2], 4, 5);
    pipe_init(&p->pipes[3], 6, 10);

    p->pipe_count = 4;
}

void pipes_run(void* state) {
    PipeManagerState* p = (PipeManagerState*)state;
    SystemContext* ctx = agi_context();
    if (!p || !ctx) return;

    int active = 0;
    for (int i = 0; i < p->pipe_count; i++) {
        if (!p->pipes[i].active) continue;
        if (pipe_available(&p->pipes[i]) > 0) {
            active++;
        }
    }

    if (p->pipe_count > 0) {
        emit_action(ctx, 1, (float)active / p->pipe_count * 0.3f, 22);
    }

    p->last_activity = time(NULL);
}

void pipes_cleanup(void* state) {
    PipeManagerState* p = (PipeManagerState*)state;
    if (p) {
        printf("[Pipe] Active pipes: %d\n", p->pipe_count);
    }
}

PipeManagerState* pipes_module_state(void) {
    return &pipe_manager_state;
}

Module* pipes_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "pipe", &pipe_manager_state, pipes_init, pipes_run, pipes_cleanup);
    }
    return &m;
}