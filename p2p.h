#ifndef P2P_H
#define P2P_H

#include "module.h"
#include "port.h"
#include <stddef.h>
#include <stdint.h>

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

/* Binary MSG_NOTIFY payload: one producer-reported peer,
 * appended exactly; no peer is connected or contacted by
 * message, and streams/local_peer_id are untouched.
 * Peer_id and address nonempty zero-padded, port
 * 1..65535, connected exactly 0/1, times >= 0. A duplicate
 * peer_id rejects. */
typedef struct {
    char peer_id[64];  /* zero-padded */
    char address[128]; /* zero-padded */
    int32_t port;
    int32_t connected;
    int64_t connected_at;
    int64_t last_ping;
} P2PReportMsg;

/* Real handler (dummy-handler tranche 32): MSG_NOTIFY
 * P2PReportMsg appends the producer-reported peer exactly.
 * Unknown types and malformed payloads reject (-1) with
 * state untouched. */
int p2p_handle_message(const Message* msg);

P2PState* p2p_module_state(void);
Module* p2p_module(void);

#endif
