#include "i2p.h"
#include <string.h>

static I2PState i2p_state = {0};

void i2p_init(void* state) {
    I2PState* i = (I2PState*)state;
    if (i) memset(i, 0, sizeof(*i));
}

void i2p_run(void* state) {
    /* No I2P daemon, tunnel transport, or peer discovery is implemented. */
    (void)state;
}

void i2p_cleanup(void* state) {
    I2PState* i = (I2PState*)state;
    if (i) memset(i, 0, sizeof(*i));
}

int i2p_create_tunnel(I2PState* i, const char* destination) {
    if (!i || !destination) return -1;
    return I2P_ERR_UNSUPPORTED;
}

int i2p_add_peer(I2PState* i, const char* peer_id, const char* destination) {
    if (!i || !peer_id || !destination) return -1;
    return I2P_ERR_UNSUPPORTED;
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
