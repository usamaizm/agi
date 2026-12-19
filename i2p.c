#include "i2p.h"

#include <string.h>

static I2PState i2p_state = {0};

static int i2p_padded(const char* field, size_t size, int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

void i2p_init(void* state) {
    I2PState* i = (I2PState*)state;
    if (i) memset(i, 0, sizeof(*i));
}

void i2p_run(void* state) {
    /* No I2P daemon, tunnel transport, or peer discovery is implemented. */
    (void)state;
}

void i2p_cleanup(void* state) {
    i2p_init(state);
}

int i2p_create_tunnel(I2PState* i, const char* destination) {
    if (!i || !destination || !destination[0]) return -1;
    return I2P_ERR_UNSUPPORTED;
}

int i2p_add_peer(I2PState* i, const char* peer_id, const char* destination) {
    if (!i || !peer_id || !peer_id[0] ||
        !destination || !destination[0]) {
        return -1;
    }
    return I2P_ERR_UNSUPPORTED;
}

int i2p_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(I2PReportMsg)) {
        return -1;
    }
    I2PReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if ((payload.kind != 1 && payload.kind != 2) ||
        (payload.flag != 0 && payload.flag != 1) ||
        payload.when < 0 ||
        !i2p_padded(payload.destination,
                     sizeof(payload.destination), 0) ||
        !i2p_padded(payload.name, sizeof(payload.name),
                     payload.kind == 1) ||
        (payload.kind == 1 && payload.name[0] != '\0')) {
        return -1;
    }
    if (payload.kind == 1) {
        if (i2p_state.tunnel_count < 0 ||
            i2p_state.tunnel_count >= I2P_MAX_TUNNELS) {
            return -1;
        }
        for (int i = 0; i < i2p_state.tunnel_count; i++) {
            if (strcmp(i2p_state.tunnels[i].destination,
                       payload.destination) == 0) {
                return -1; /* duplicate */
            }
        }
        I2PTunnel* t = &i2p_state.tunnels[i2p_state.tunnel_count];
        memset(t, 0, sizeof(*t));
        memcpy(t->destination, payload.destination,
               strlen(payload.destination) + 1);
        t->active = payload.flag;
        t->created = (long)payload.when;
        i2p_state.tunnel_count++;
    } else {
        if (i2p_state.peer_count < 0 ||
            i2p_state.peer_count >= I2P_MAX_PEERS) {
            return -1;
        }
        for (int i = 0; i < i2p_state.peer_count; i++) {
            if (strcmp(i2p_state.peers[i].peer_id,
                       payload.name) == 0) {
                return -1; /* duplicate */
            }
        }
        I2PPeer* p = &i2p_state.peers[i2p_state.peer_count];
        memset(p, 0, sizeof(*p));
        memcpy(p->peer_id, payload.name, strlen(payload.name) + 1);
        memcpy(p->destination, payload.destination,
               strlen(payload.destination) + 1);
        p->reachable = payload.flag;
        p->last_seen = (long)payload.when;
        i2p_state.peer_count++;
    }
    return 0;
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
