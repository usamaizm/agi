#ifndef P2P_H
#define P2P_H

#include "module.h"
#include <stddef.h>

#define P2P_ERR_UNSUPPORTED (-2) /* No peer transport is implemented. */
#define P2P_MAX_PEERS 32
#define P2P_MAX_STREAMS 16

typedef struct {
    char peer_id[64];
    char address[128];
    int port;
    int connected;
    long connected_at;
    long last_ping;
} P2PPeer;

typedef struct {
    char stream_id[32];
    int peer_index;
    int active;
} P2PStream;

typedef struct {
    int peer_count;
    P2PPeer peers[P2P_MAX_PEERS];
    int stream_count;
    P2PStream streams[P2P_MAX_STREAMS];
    char local_peer_id[64];
} P2PState;

void p2p_init(void* state);
void p2p_run(void* state);
void p2p_cleanup(void* state);

/* Peer transport operations return P2P_ERR_UNSUPPORTED. */
int p2p_connect(P2PState* p, const char* peer_id, const char* address, int port);
int p2p_disconnect(P2PState* p, const char* peer_id);
int p2p_send(P2PState* p, const char* peer_id, const void* data, size_t len);

P2PState* p2p_module_state(void);
Module* p2p_module(void);

#endif