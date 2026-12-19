#ifndef I2P_H
#define I2P_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define I2P_ERR_UNSUPPORTED (-2) /* No I2P transport or daemon adapter. */
#define I2P_MAX_TUNNELS 8
#define I2P_MAX_PEERS 16
#define I2P_DEST_LEN 512
/* Message-bounded destination; the state field holds 511. */
#define I2P_REPORT_DEST_MAX 160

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

/* Binary MSG_NOTIFY payload: one producer-reported tunnel
 * (kind 1) or peer (kind 2), appended exactly; no tunnel
 * is created and no peer is contacted by message, and
 * enabled is untouched. Name is the peer_id for a peer and
 * empty for a tunnel (inbound/outbound tunnel names are
 * unreported); destination nonempty zero-padded; flag is
 * active/reachable, exactly 0/1; when is created/last_seen,
 * >= 0. Duplicate tunnel destination or peer_id rejects. */
typedef struct {
    int32_t kind;
    int32_t flag;
    int64_t when;
    char name[64]; /* zero-padded */
    char destination[I2P_REPORT_DEST_MAX]; /* zero-padded */
} I2PReportMsg;

/* Real handler (dummy-handler tranche 32): MSG_NOTIFY
 * I2PReportMsg appends the producer-reported descriptor
 * exactly. Unknown types and malformed payloads reject (-1)
 * with state untouched. */
int i2p_handle_message(const Message* msg);

I2PState* i2p_module_state(void);
Module* i2p_module(void);

#endif
