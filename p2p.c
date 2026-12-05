#include "p2p.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static P2PState p2p_state = {0};

void p2p_init(void* state) {
    P2PState* p = (P2PState*)state;
    p->peer_count = 0;
    p->stream_count = 0;
}

void p2p_run(void* state) {
    P2PState* p = (P2PState*)state;
    long now = time(NULL);
    for (int i = 0; i < p->peer_count; i++) {
        if (p->peers[i].connected && (now - p->peers[i].last_ping) > 60) {
            p->peers[i].connected = 0;
        }
    }
}

void p2p_cleanup(void* state) {
    (void)state;
}

int p2p_connect(P2PState* p, const char* peer_id, const char* address, int port) {
    if (!p || !peer_id || p->peer_count >= P2P_MAX_PEERS) return -1;
    P2PPeer* peer = &p->peers[p->peer_count++];
    strncpy(peer->peer_id, peer_id, 63);
    peer->peer_id[63] = '\0';
    strncpy(peer->address, address, 127);
    peer->address[127] = '\0';
    peer->port = port;
    peer->connected = 1;
    peer->connected_at = time(NULL);
    peer->last_ping = time(NULL);
    return p->peer_count - 1;
}

int p2p_disconnect(P2PState* p, const char* peer_id) {
    if (!p || !peer_id) return -1;
    for (int i = 0; i < p->peer_count; i++) {
        if (strcmp(p->peers[i].peer_id, peer_id) == 0) {
            p->peers[i].connected = 0;
            return 0;
        }
    }
    return -1;
}

int p2p_send(P2PState* p, const char* peer_id, const void* data, size_t len) {
    (void)p; (void)peer_id; (void)data; (void)len;
    return -1;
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