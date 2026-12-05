#include "socket.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static SocketState socket_state = {0};

void socket_init(void* state) {
    SocketState* s = (SocketState*)state;
    s->socket_count = 0;
    s->max_fd = 0;
}

void socket_run(void* state) {
    SocketState* s = (SocketState*)state;
    SystemContext* ctx = agi_context();
    if (!s || !ctx) return;
    for (int i = 0; i < s->socket_count; i++) {
        if (s->sockets[i].fd >= 0 && s->sockets[i].connected) {
            if (s->sockets[i].fd > s->max_fd) s->max_fd = s->sockets[i].fd;
        }
    }
    if (s->socket_count > 0) emit_action(ctx, ACTION_REWARD, 0.02f, 0);
}

void socket_cleanup(void* state) {
    SocketState* s = (SocketState*)state;
    for (int i = 0; i < s->socket_count; i++) {
        if (s->sockets[i].fd >= 0) {
            s->sockets[i].fd = -1;
        }
    }
}

int socket_create(SocketState* s, SocketDomain domain, SocketType type) {
    if (!s || s->socket_count >= SOCKET_MAX_FD) return -1;
    Socket* sock = &s->sockets[s->socket_count++];
    sock->fd = s->socket_count;
    sock->domain = domain;
    sock->type = type;
    sock->bound = 0;
    sock->connected = 0;
    return sock->fd;
}

int socket_bind(SocketState* s, int fd, const char* ip, int port) {
    (void)s; (void)fd; (void)ip; (void)port;
    return -1;
}

int socket_listen(SocketState* s, int fd, int backlog) {
    (void)s; (void)fd; (void)backlog;
    return -1;
}

int socket_connect(SocketState* s, int fd, const char* ip, int port) {
    (void)s; (void)fd; (void)ip; (void)port;
    return -1;
}

int socket_accept(SocketState* s, int fd) {
    (void)s; (void)fd;
    return -1;
}

int socket_close(SocketState* s, int fd) {
    if (!s || fd < 0) return -1;
    for (int i = 0; i < s->socket_count; i++) {
        if (s->sockets[i].fd == fd) {
            s->sockets[i].fd = -1;
            return 0;
        }
    }
    return -1;
}

SocketState* socket_module_state(void) {
    return &socket_state;
}

Module* socket_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "socket", &socket_state, socket_init, socket_run, socket_cleanup);
    }
    return &m;
}