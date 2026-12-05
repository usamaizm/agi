#include "sockets.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static SocketsState sockets_state = {0};

void sockets_init(void* state) {
    SocketsState* s = (SocketsState*)state;
    socket_init(&s->base);
    s->managed_count = 0;
    s->last_activity = time(NULL);
}

void sockets_run(void* state) {
    SocketsState* s = (SocketsState*)state;
    socket_run(&s->base);
    s->last_activity = time(NULL);
}

void sockets_cleanup(void* state) {
    SocketsState* s = (SocketsState*)state;
    socket_cleanup(&s->base);
}

int sockets_create(SocketsState* s, SocketDomain domain, SocketType type) {
    if (!s) return -1;
    int fd = socket_create(&s->base, domain, type);
    if (fd >= 0 && s->managed_count < SOCKETS_MAX_MANAGED) {
        s->managed_fds[s->managed_count++] = fd;
    }
    return fd;
}

int sockets_bind(SocketsState* s, int fd, const char* ip, int port) {
    if (!s) return -1;
    return socket_bind(&s->base, fd, ip, port);
}

int sockets_listen(SocketsState* s, int fd, int backlog) {
    if (!s) return -1;
    return socket_listen(&s->base, fd, backlog);
}

int sockets_connect(SocketsState* s, int fd, const char* ip, int port) {
    if (!s) return -1;
    return socket_connect(&s->base, fd, ip, port);
}

int sockets_accept(SocketsState* s, int fd) {
    if (!s) return -1;
    return socket_accept(&s->base, fd);
}

int sockets_close(SocketsState* s, int fd) {
    if (!s) return -1;
    return socket_close(&s->base, fd);
}

int sockets_shutdown(SocketsState* s, int fd, int how) {
    (void)s; (void)fd; (void)how;
    return -1;
}

SocketsState* sockets_module_state(void) {
    return &sockets_state;
}

Module* sockets_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "sockets", &sockets_state, sockets_init, sockets_run, sockets_cleanup);
    }
    return &m;
}