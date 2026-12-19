#include "p2p.h"

#include <string.h>

static P2PState p2p_state = {0};

static int p2p_padded(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

void p2p_init(void* state) {
    P2PState* p = (P2PState*)state;
    if (p) memset(p, 0, sizeof(*p));
}

void p2p_run(void* state) {
    /* No peer transport, ping, or stream implementation is available. */
    (void)state;
}

void p2p_cleanup(void* state) {
    p2p_init(state);
}

int p2p_connect(P2PState* p, const char* peer_id, const char* address, int port) {
    if (!p || !peer_id || !peer_id[0] ||
        !address || !address[0] || port < 1 || port > 65535) {
        return -1;
    }
    return P2P_ERR_UNSUPPORTED;
}

int p2p_disconnect(P2PState* p, const char* peer_id) {
    if (!p || !peer_id || !peer_id[0]) return -1;
    return P2P_ERR_UNSUPPORTED;
}

int p2p_send(P2PState* p, const char* peer_id, const void* data, size_t len) {
    if (!p || !peer_id || !peer_id[0] || (len > 0 && !data)) {
        return -1;
    }
    return P2P_ERR_UNSUPPORTED;
}

int p2p_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(P2PReportMsg)) {
        return -1;
    }
    P2PReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!p2p_padded(payload.peer_id, sizeof(payload.peer_id)) ||
        !p2p_padded(payload.address, sizeof(payload.address)) ||
        payload.port < 1 || payload.port > 65535 ||
        (payload.connected != 0 && payload.connected != 1) ||
        payload.connected_at < 0 || payload.last_ping < 0 ||
        p2p_state.peer_count < 0 ||
        p2p_state.peer_count >= P2P_MAX_PEERS) {
        return -1;
    }
    for (int i = 0; i < p2p_state.peer_count; i++) {
        if (strcmp(p2p_state.peers[i].peer_id, payload.peer_id) == 0) {
            return -1; /* duplicate */
        }
    }
    P2PPeer* peer = &p2p_state.peers[p2p_state.peer_count];
    memset(peer, 0, sizeof(*peer));
    memcpy(peer->peer_id, payload.peer_id, sizeof(peer->peer_id));
    memcpy(peer->address, payload.address, sizeof(peer->address));
    peer->port = payload.port;
    peer->connected = payload.connected;
    peer->connected_at = (long)payload.connected_at;
    peer->last_ping = (long)payload.last_ping;
    p2p_state.peer_count++;
    return 0;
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
