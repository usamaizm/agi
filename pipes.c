#include "pipes.h"
#include "knowledge.h"
#include "ai.h"
#include "reasoning.h"
#include "brain.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define PIPE_BUFFER 256

static PipesState pipes_state = {0};

void pipes_connection_init(void* state) {
    PipesState* p = (PipesState*)state;
    p->connection_count = 0;
    p->last_activity = time(NULL);

    pipes_connect(p, "knowledge_to_reasoning", 2, 3);
    pipes_connect(p, "io_to_language", 4, 5);
    pipes_connect(p, "vision_to_ai", 6, 9);
    pipes_connect(p, "hearing_to_ai", 7, 9);
    pipes_connect(p, "ai_to_brain", 9, 15);
    pipes_connect(p, "brain_to_thought", 15, 18);
    pipes_connect(p, "language_to_output", 5, 11);
    pipes_connect(p, "goal_to_action", 1, 11);
}

int pipes_connect(PipesState* p, const char* name, int source, int dest) {
    if (!p || !name || p->connection_count >= MAX_PIPE_CONNECTIONS) return -1;

    PipeConnection* c = &p->connections[p->connection_count++];
    strncpy(c->name, name, 31);
    c->name[31] = '\0';
    c->source_port = source;
    c->dest_port = dest;
    c->buffer_size = PIPE_BUFFER;
    c->current_size = 0;
    c->active = 1;

    return 0;
}

int pipes_disconnect(PipesState* p, const char* name) {
    if (!p || !name) return -1;
    for (int i = 0; i < p->connection_count; i++) {
        if (strcmp(p->connections[i].name, name) == 0) {
            p->connections[i].active = 0;
            return 0;
        }
    }
    return -1;
}

int pipes_send(PipesState* p, const char* pipe_name, const void* data, int size) {
    if (!p || !pipe_name || !data || size <= 0) return -1;

    for (int i = 0; i < p->connection_count; i++) {
        if (p->connections[i].active && strcmp(p->connections[i].name, pipe_name) == 0) {
            if (size > p->connections[i].buffer_size) size = p->connections[i].buffer_size;
            p->connections[i].current_size = size;
            return size;
        }
    }
    return -1;
}

int pipes_receive(PipesState* p, const char* pipe_name, void* data, int max_size) {
    if (!p || !pipe_name || !data || max_size <= 0) return -1;

    for (int i = 0; i < p->connection_count; i++) {
        if (p->connections[i].active && strcmp(p->connections[i].name, pipe_name) == 0) {
            int size = p->connections[i].current_size;
            if (size > max_size) size = max_size;
            p->connections[i].current_size = 0;
            return size;
        }
    }
    return -1;
}

void pipes_connection_run(void* state) {
    PipesState* p = (PipesState*)state;
    SystemContext* ctx = agi_context();
    if (!p || !ctx) return;

    int active_pipes = 0;
    for (int i = 0; i < p->connection_count; i++) {
        if (p->connections[i].active && p->connections[i].current_size > 0) {
            active_pipes++;
        }
    }

    if (p->connection_count > 0) {
        emit_action(ctx, 1, (float)active_pipes / p->connection_count * 0.4f, 22);
    }
}

void pipes_connection_cleanup(void* state) {
    PipesState* p = (PipesState*)state;
    if (p) {
        printf("[Pipes] Total connections: %d\n", p->connection_count);
    }
}

PipesState* pipes_connection_state(void) {
    return &pipes_state;
}

Module* pipes_connection_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "pipes", &pipes_state, pipes_connection_init, pipes_connection_run, pipes_connection_cleanup);
    }
    return &m;
}