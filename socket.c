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

static int valid_ipv4_text(const char* ip) {
    if (!ip || strlen(ip) >= 16) return 0;
    const char* p = ip;
    for (int part = 0; part < 4; part++) {
        if (*p < '0' || *p > '9') return 0;
        if (p[0] == '0' && p[1] >= '0' && p[1] <= '9') return 0;
        int value = 0;
        int digits = 0;
        while (*p >= '0' && *p <= '9') {
            value = value * 10 + (*p - '0');
            if (value > 255 || ++digits > 3) return 0;
            p++;
        }
        if (part < 3) {
            if (*p != '.') return 0;
            p++;
        } else if (*p != '\0') {
            return 0;
        }
    }
    return 1;
}

static int valid_port(int port) {
    return port >= 1 && port <= 65535;
}

int socket_create(SocketState* s, SocketDomain domain, SocketType type) {
    if (!s || domain < SOCKET_DOMAIN_INET ||
        domain > SOCKET_DOMAIN_UNIX ||
        type < SOCKET_TYPE_STREAM || type > SOCKET_TYPE_RAW) {
        return -1;
    }
    return SOCKET_ERR_UNSUPPORTED;
}

int socket_bind(SocketState* s, int fd, const char* ip, int port) {
    if (!s || fd < 0 || !valid_ipv4_text(ip) || !valid_port(port)) {
        return -1;
    }
    return SOCKET_ERR_UNSUPPORTED;
}

int socket_listen(SocketState* s, int fd, int backlog) {
    if (!s || fd < 0 || backlog < 0) return -1;
    return SOCKET_ERR_UNSUPPORTED;
}

int socket_connect(SocketState* s, int fd, const char* ip, int port) {
    if (!s || fd < 0 || !valid_ipv4_text(ip) || !valid_port(port)) {
        return -1;
    }
    return SOCKET_ERR_UNSUPPORTED;
}

int socket_accept(SocketState* s, int fd) {
    if (!s || fd < 0) return -1;
    return SOCKET_ERR_UNSUPPORTED;
}

int socket_close(SocketState* s, int fd) {
    if (!s || fd < 0) return -1;
    return SOCKET_ERR_UNSUPPORTED;
}

int socket_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(SocketReportMsg)) {
        return -1;
    }
    SocketReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.fd < 0 ||
        payload.type < SOCKET_TYPE_STREAM ||
        payload.type > SOCKET_TYPE_RAW ||
        payload.domain < SOCKET_DOMAIN_INET ||
        payload.domain > SOCKET_DOMAIN_UNIX ||
        (payload.bound != 0 && payload.bound != 1) ||
        (payload.connected != 0 && payload.connected != 1) ||
        socket_state.socket_count < 0 ||
        socket_state.socket_count >= SOCKET_MAX_FD) {
        return -1;
    }
    for (int i = 0; i < socket_state.socket_count; i++) {
        if (socket_state.sockets[i].fd == payload.fd) return -1;
    }
    Socket* sock = &socket_state.sockets[socket_state.socket_count];
    sock->fd = payload.fd;
    sock->type = (SocketType)payload.type;
    sock->domain = (SocketDomain)payload.domain;
    sock->bound = payload.bound;
    sock->connected = payload.connected;
    socket_state.socket_count++;
    if (payload.fd > socket_state.max_fd) {
        socket_state.max_fd = payload.fd;
    }
    return 0;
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
