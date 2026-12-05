#include "i2p.h"
#include "context.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

static I2PState i2p_state = {0};

void i2p_init(void* state) {
    I2PState* i = (I2PState*)state;
    i->tunnel_count = 0;
    i->peer_count = 0;
    i->enabled = 0;
}

void i2p_run(void* state) {
    I2PState* i = (I2PState*)state;
    SystemContext* ctx = agi_context();
    if (!i || !ctx || !i->enabled) return;
    long now = time(NULL);
    for (int j = 0; j < i->peer_count; j++) {
        if (now - i->peers[j].last_seen > 300) i->peers[j].reachable = 0;
    }
    if (i->peer_count > 0) emit_action(ctx, ACTION_REWARD, 0.03f, 0);
}

void i2p_cleanup(void* state) {
    (void)state;
}

int i2p_create_tunnel(I2PState* i, const char* destination) {
    if (!i || !destination || i->tunnel_count >= I2P_MAX_TUNNELS) return -1;
    I2PTunnel* t = &i->tunnels[i->tunnel_count++];
    strncpy(t->destination, destination, I2P_DEST_LEN - 1);
    t->destination[I2P_DEST_LEN - 1] = '\0';
    t->active = 1;
    t->created = time(NULL);
    return i->tunnel_count - 1;
}

int i2p_add_peer(I2PState* i, const char* peer_id, const char* destination) {
    if (!i || !peer_id || i->peer_count >= I2P_MAX_PEERS) return -1;
    I2PPeer* p = &i->peers[i->peer_count++];
    strncpy(p->peer_id, peer_id, 63);
    p->peer_id[63] = '\0';
    strncpy(p->destination, destination, I2P_DEST_LEN - 1);
    p->destination[I2P_DEST_LEN - 1] = '\0';
    p->reachable = 1;
    p->last_seen = time(NULL);
    return i->peer_count - 1;
}

I2PState* i2p_module_state(void) {
    return &i2p_state;
}

Module* i2p_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "i2p", &i2p_state, i2p_init, i2p_run, i2p_cleanup);
    }
    return &m;
}