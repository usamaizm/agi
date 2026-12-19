#include "tcp.h"
#include <string.h>

static TCPModuleState tcp_state = {0};

void tcp_init(void* state) {
    TCPModuleState* t = (TCPModuleState*)state;
    if (t) memset(t, 0, sizeof(*t));
}

void tcp_run(void* state) {
    /* No TCP transport is implemented; do not simulate connection progress. */
    (void)state;
}

void tcp_cleanup(void* state) {
    TCPModuleState* t = (TCPModuleState*)state;
    if (t) memset(t, 0, sizeof(*t));
}

static int valid_port(int port) {
    return port >= 1 && port <= 65535;
}

/* Strict dotted quad: 0..255, no leading zeros/signs/spaces/junk. */
static int valid_ipv4_text(const char* ip, size_t cap) {
    size_t len = 0;
    while (len < cap && ip[len]) len++;
    if (len == 0 || len == cap) return 0;
    for (size_t i = len + 1; i < cap; i++)
        if (ip[i]) return 0;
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

int tcp_listen(TCPModuleState* t, int port) {
    if (!t || !valid_port(port)) return -1;
    return TCP_ERR_UNSUPPORTED;
}

int tcp_connect(TCPModuleState* t, const char* ip, int port) {
    if (!t || !ip || strlen(ip) >= 16 ||
        !valid_ipv4_text(ip, strlen(ip) + 1) || !valid_port(port)) {
        return -1;
    }
    return TCP_ERR_UNSUPPORTED;
}

int tcp_accept(TCPModuleState* t) {
    if (!t) return -1;
    return TCP_ERR_UNSUPPORTED;
}

int tcp_send(TCPModuleState* t, int connection_id, const void* data, size_t len) {
    if (!t || connection_id < 0 ||
        connection_id >= TCP_MAX_CONNECTIONS ||
        !data || len == 0) {
        return -1;
    }
    return TCP_ERR_UNSUPPORTED;
}

int tcp_close(TCPModuleState* t, int connection_id) {
    if (!t || connection_id < 0 ||
        connection_id >= TCP_MAX_CONNECTIONS) {
        return -1;
    }
    return TCP_ERR_UNSUPPORTED;
}

int tcp_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(TcpConnectionMsg)) {
        return -1;
    }
    TcpConnectionMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    int ip_empty = payload.remote_ip[0] == '\0';
    if (!valid_port(payload.local_port) ||
        payload.remote_port < 0 || payload.remote_port > 65535 ||
        payload.state < TCP_STATE_CLOSED ||
        payload.state > TCP_STATE_CLOSING ||
        payload.window_size < 0 ||
        payload.window_size > TCP_MAX_WINDOW ||
        payload.last_update < 0 ||
        tcp_state.connection_count < 0 ||
        tcp_state.connection_count >= TCP_MAX_CONNECTIONS) {
        return -1;
    }
    if (ip_empty) {
        for (size_t i = 1; i < sizeof(payload.remote_ip); i++)
            if (payload.remote_ip[i]) return -1;
        if (payload.state != TCP_STATE_CLOSED &&
            payload.state != TCP_STATE_LISTEN) {
            return -1;
        }
    } else if (!valid_ipv4_text(payload.remote_ip,
                                 sizeof(payload.remote_ip))) {
        return -1;
    }
    for (int i = 0; i < tcp_state.connection_count; i++) {
        const TCPConnection* c = &tcp_state.connections[i];
        if (c->local_port == payload.local_port &&
            c->remote_port == payload.remote_port &&
            strcmp(c->remote_ip, payload.remote_ip) == 0) {
            return -1;
        }
    }
    TCPConnection* conn =
        &tcp_state.connections[tcp_state.connection_count];
    memset(conn, 0, sizeof(*conn));
    conn->local_port = payload.local_port;
    conn->remote_port = payload.remote_port;
    memcpy(conn->remote_ip, payload.remote_ip,
           sizeof(payload.remote_ip));
    conn->state = (TCPState)payload.state;
    conn->sequence = payload.sequence;
    conn->acknowledgment = payload.acknowledgment;
    conn->window_size = payload.window_size;
    conn->last_update = payload.last_update;
    tcp_state.connection_count++;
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
