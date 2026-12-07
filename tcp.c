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

int tcp_listen(TCPModuleState* t, int port) {
    if (!t || port <= 0) return -1;
    return TCP_ERR_UNSUPPORTED;
}

int tcp_connect(TCPModuleState* t, const char* ip, int port) {
    if (!t || !ip || port <= 0) return -1;
    return TCP_ERR_UNSUPPORTED;
}

int tcp_accept(TCPModuleState* t) {
    if (!t) return -1;
    return TCP_ERR_UNSUPPORTED;
}

int tcp_send(TCPModuleState* t, int connection_id, const void* data, size_t len) {
    (void)connection_id; (void)data; (void)len;
    if (!t) return -1;
    return TCP_ERR_UNSUPPORTED;
}

int tcp_close(TCPModuleState* t, int connection_id) {
    (void)connection_id;
    if (!t) return -1;
    return TCP_ERR_UNSUPPORTED;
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
