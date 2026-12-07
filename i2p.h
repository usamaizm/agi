#ifndef I2P_H
#define I2P_H

#include "module.h"

#define I2P_ERR_UNSUPPORTED (-2) /* No I2P transport or daemon adapter. */
#define I2P_MAX_TUNNELS 8
#define I2P_MAX_PEERS 16
#define I2P_DEST_LEN 512

typedef struct {
    char destination[I2P_DEST_LEN];
    char inbound_tunnel[64];
    char outbound_tunnel[64];
    int active;
    long created;
} I2PTunnel;

typedef struct {
    char peer_id[64];
    char destination[I2P_DEST_LEN];
    int reachable;
    long last_seen;
} I2PPeer;

typedef struct {
    int tunnel_count;
    I2PTunnel tunnels[I2P_MAX_TUNNELS];
    int peer_count;
    I2PPeer peers[I2P_MAX_PEERS];
    int enabled;
} I2PState;

void i2p_init(void* state);
void i2p_run(void* state);
void i2p_cleanup(void* state);

/* Tunnel and peer operations return I2P_ERR_UNSUPPORTED. */
int i2p_create_tunnel(I2PState* i, const char* destination);
int i2p_add_peer(I2PState* i, const char* peer_id, const char* destination);

I2PState* i2p_module_state(void);
Module* i2p_module(void);

#endif