#include "tcp.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static TCPModuleState tcp_state = {0};

void tcp_init(void* state) {
    TCPModuleState* t = (TCPModuleState*)state;
    t->connection_count = 0;
    t->listen_port = 0;
    t->active_listen = 0;
}

void tcp_run(void* state) {
    TCPModuleState* t = (TCPModuleState*)state;
    for (int i = 0; i < t->connection_count; i++) {
        t->connections[i].last_update = time(NULL);
    }
}

void tcp_cleanup(void* state) {
    (void)state;
}

int tcp_listen(TCPModuleState* t, int port) {
    if (!t || port <= 0) return -1;
    t->listen_port = port;
    t->active_listen = 1;
    return 0;
}

int tcp_connect(TCPModuleState* t, const char* ip, int port) {
    if (!t || !ip || port <= 0 || t->connection_count >= TCP_MAX_CONNECTIONS) return -1;
    TCPConnection* c = &t->connections[t->connection_count++];
    strncpy(c->remote_ip, ip, 15);
    c->remote_ip[15] = '\0';
    c->remote_port = port;
    c->state = TCP_STATE_SYN_SENT;
    c->sequence = 0;
    c->acknowledgment = 0;
    c->window_size = TCP_MAX_WINDOW;
    c->last_update = time(NULL);
    return t->connection_count - 1;
}

int tcp_accept(TCPModuleState* t) {
    (void)t;
    return -1;
}

int tcp_send(TCPModuleState* t, int connection_id, const void* data, size_t len) {
    (void)t; (void)connection_id; (void)data; (void)len;
    return -1;
}

int tcp_close(TCPModuleState* t, int connection_id) {
    if (!t || connection_id < 0 || connection_id >= t->connection_count) return -1;
    t->connections[connection_id].state = TCP_STATE_CLOSED;
    return 0;
}

TCPModuleState* tcp_module_state(void) {
    return &tcp_state;
}

Module* tcp_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "tcp", &tcp_state, tcp_init, tcp_run, tcp_cleanup);
    }
    return &m;
}