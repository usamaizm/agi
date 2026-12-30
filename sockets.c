#include "sockets.h"
#include <string.h>

static SocketsState sockets_state = {0};

void sockets_init(void* state) {
    SocketsState* s = (SocketsState*)state;
    if (!s) return;
    memset(s, 0, sizeof(*s)); /* last_activity 0 = unreported */
}

void sockets_run(void* state) {
    /* No OS socket adapter is implemented; ticking stamps no
     * activity that did not happen. */
    (void)state;
}

void sockets_cleanup(void* state) {
    SocketsState* s = (SocketsState*)state;
    if (s) memset(s, 0, sizeof(*s));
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
    if (!s || fd < 0 || how < 0 || how > 2) return -1;
    return SOCKET_ERR_UNSUPPORTED;
}

int sockets_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(SocketsManagedMsg)) {
        return -1;
    }
    SocketsManagedMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.fd < 0 ||
        sockets_state.managed_count < 0 ||
        sockets_state.managed_count >= SOCKETS_MAX_MANAGED) {
        return -1;
    }
    for (int i = 0; i < sockets_state.managed_count; i++) {
        if (sockets_state.managed_fds[i] == payload.fd) return -1;
    }
    sockets_state.managed_fds[sockets_state.managed_count++] =
        payload.fd;
    return 0;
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
