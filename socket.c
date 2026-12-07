#include "socket.h"
#include <string.h>

static SocketState socket_state = {0};

void socket_init(void* state) {
    SocketState* s = (SocketState*)state;
    if (s) memset(s, 0, sizeof(*s));
}

void socket_run(void* state) {
    /* No operating-system socket adapter is implemented. */
    (void)state;
}

void socket_cleanup(void* state) {
    SocketState* s = (SocketState*)state;
    if (s) memset(s, 0, sizeof(*s));
}

int socket_create(SocketState* s, SocketDomain domain, SocketType type) {
    (void)domain;
    (void)type;
    if (!s) return -1;
    return SOCKET_ERR_UNSUPPORTED;
}

int socket_bind(SocketState* s, int fd, const char* ip, int port) {
    (void)ip; (void)port;
    if (!s || fd < 0) return -1;
    return SOCKET_ERR_UNSUPPORTED;
}

int socket_listen(SocketState* s, int fd, int backlog) {
    (void)backlog;
    if (!s || fd < 0) return -1;
    return SOCKET_ERR_UNSUPPORTED;
}

int socket_connect(SocketState* s, int fd, const char* ip, int port) {
    (void)ip; (void)port;
    if (!s || fd < 0) return -1;
    return SOCKET_ERR_UNSUPPORTED;
}

int socket_accept(SocketState* s, int fd) {
    if (!s || fd < 0) return -1;
    return SOCKET_ERR_UNSUPPORTED;
}

int socket_close(SocketState* s, int fd) {
    (void)fd;
    if (!s) return -1;
    return SOCKET_ERR_UNSUPPORTED;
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
