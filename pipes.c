/*
 * pipes.c — named pipe connections, exact. A send stores the
 * payload verbatim and a receive copies the waiting bytes out;
 * nothing claims a size for data that was discarded, truncates
 * a payload, or overwrites undelivered bytes.
 */
#include "pipes.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static PipesState pipes_state = {0};

void pipes_connection_init(void* state) {
    PipesState* p = (PipesState*)state;
    if (!p) return;
    memset(p, 0, sizeof(*p));
    /* Seeded declared topology; no bytes have moved. */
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
    if (!p || !name || !name[0] || strlen(name) >= 32 ||
        source < 0 || dest < 0 ||
        p->connection_count >= MAX_PIPE_CONNECTIONS) {
        return -1;
    }
    for (int i = 0; i < p->connection_count; i++) {
        if (strcmp(p->connections[i].name, name) == 0) return -1;
    }
    PipeConnection* c = &p->connections[p->connection_count];
    memset(c, 0, sizeof(*c));
    memcpy(c->name, name, strlen(name));
    c->source_port = source;
    c->dest_port = dest;
    c->buffer_size = PIPE_CONNECTION_BUFFER;
    c->active = 1;
    p->connection_count++;
    return 0;
}

int pipes_disconnect(PipesState* p, const char* name) {
    if (!p || !name) return -1;
    for (int i = 0; i < p->connection_count; i++) {
        if (strcmp(p->connections[i].name, name) == 0) {
            if (!p->connections[i].active) return -1;
            p->connections[i].active = 0;
            return 0;
        }
    }
    return -1;
}

static PipeConnection* pipes_find(PipesState* p, const char* pipe_name) {
    if (!p || !pipe_name) return NULL;
    for (int i = 0; i < p->connection_count; i++) {
        if (p->connections[i].active &&
            strcmp(p->connections[i].name, pipe_name) == 0) {
            return &p->connections[i];
        }
    }
    return NULL;
}

int pipes_send(PipesState* p, const char* pipe_name, const void* data,
               int size) {
    PipeConnection* c = pipes_find(p, pipe_name);
    if (!c || !data || size <= 0 || size > c->buffer_size ||
        c->current_size > 0) {
        return -1;
    }
    memcpy(c->pending, data, (size_t)size);
    c->current_size = size;
    p->last_activity = time(NULL);
    return size;
}

int pipes_receive(PipesState* p, const char* pipe_name, void* data,
                  int max_size) {
    PipeConnection* c = pipes_find(p, pipe_name);
    if (!c || !data || max_size <= 0 || c->current_size <= 0) return -1;
    int size = max_size < c->current_size ? max_size : c->current_size;
    memcpy(data, c->pending, (size_t)size);
    c->current_size -= size;
    if (c->current_size > 0) {
        memmove(c->pending, c->pending + size, (size_t)c->current_size);
    }
    p->last_activity = time(NULL);
    return size;
}

void pipes_connection_run(void* state) {
    /* Connections move only by explicit send/receive calls. */
    (void)state;
}

void pipes_connection_cleanup(void* state) {
    PipesState* p = (PipesState*)state;
    if (p) {
        printf("[Pipes] Total connections: %d\n", p->connection_count);
    }
}

static int pipes_padded_field(const char* field, size_t size) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == 0 || len == size) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int pipes_handle_command(const Message* msg) {
    if (msg->is_remote || msg->size != sizeof(PipesCmdMsg)) return -1;
    PipesCmdMsg cmd;
    memcpy(&cmd, msg->data, sizeof(cmd));
    if (cmd.magic != PIPES_CMD_MAGIC ||
        !pipes_padded_field(cmd.name, sizeof(cmd.name))) return -1;
    if (cmd.op == PIPES_CMD_CONNECT) {
        if (cmd.size != 0) return -1;
        for (size_t i = 0; i < sizeof(cmd.data); i++)
            if (cmd.data[i] != '\0') return -1;
        return pipes_connect(&pipes_state, cmd.name, cmd.source,
                             cmd.dest);
    }
    if (cmd.source != 0 || cmd.dest != 0) return -1;
    if (cmd.op == PIPES_CMD_SEND) {
        if (cmd.size < 1 || cmd.size > (int)sizeof(cmd.data))
            return -1;
        for (int i = cmd.size; i < (int)sizeof(cmd.data); i++)
            if (cmd.data[i] != '\0') return -1;
        return pipes_send(&pipes_state, cmd.name, cmd.data,
                          cmd.size) == cmd.size ? 0 : -1;
    }
    for (size_t i = 0; i < sizeof(cmd.data); i++)
        if (cmd.data[i] != '\0') return -1;
    if (cmd.op == PIPES_CMD_DISCONNECT) {
        if (cmd.size != 0) return -1;
        return pipes_disconnect(&pipes_state, cmd.name);
    }
    if (cmd.op != PIPES_CMD_QUERY_PENDING || cmd.size < 0) return -1;
    PipeConnection* c = pipes_find(&pipes_state, cmd.name);
    return c && c->current_size == cmd.size ? 0 : -1;
}

int pipes_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST)
        return pipes_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(PipesConnectMsg)) {
        return -1;
    }
    PipesConnectMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.source_port < 0 || payload.dest_port < 0 ||
        !pipes_padded_field(payload.name, sizeof(payload.name))) {
        return -1;
    }
    return pipes_connect(&pipes_state, payload.name,
                         payload.source_port, payload.dest_port);
}

PipesState* pipes_connection_state(void) {
    return &pipes_state;
}

Module* pipes_connection_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "pipes", &pipes_state,
                      pipes_connection_init, pipes_connection_run,
                      pipes_connection_cleanup);
    }
    return &m;
}
