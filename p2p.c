#include "p2p.h"
#include <string.h>

static P2PState p2p_state = {0};

void p2p_init(void* state) {
    P2PState* p = (P2PState*)state;
    if (p) memset(p, 0, sizeof(*p));
}

void p2p_run(void* state) {
    /* No peer transport, ping, or stream implementation is available. */
    (void)state;
}

void p2p_cleanup(void* state) {
    P2PState* p = (P2PState*)state;
    if (p) memset(p, 0, sizeof(*p));
}

int p2p_connect(P2PState* p, const char* peer_id, const char* address, int port) {
    if (!p || !peer_id || !address || port <= 0) return -1;
    return P2P_ERR_UNSUPPORTED;
}

int p2p_disconnect(P2PState* p, const char* peer_id) {
    (void)peer_id;
    if (!p) return -1;
    return P2P_ERR_UNSUPPORTED;
}

int p2p_send(P2PState* p, const char* peer_id, const void* data, size_t len) {
    (void)peer_id; (void)data; (void)len;
    if (!p) return -1;
    return P2P_ERR_UNSUPPORTED;
}

P2PState* p2p_module_state(void) {
    return &p2p_state;
}

Module* p2p_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "p2p", &p2p_state, p2p_init, p2p_run, p2p_cleanup);
    }
    return &m;
}
