#ifndef IPC_H
#define IPC_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_IPC_CHANNELS 16

typedef enum {
    IPC_TYPE_PORT,
    IPC_TYPE_PIPE,
    IPC_TYPE_PIPELINE
} IPCType;

typedef struct {
    char name[32];
    IPCType type;
    int source;
    int destination;
    int active;
    time_t last_used;    /* creation, then last accepted send */
    int message_count;   /* accepted sends, exact */
    int pending_size;    /* bytes waiting for ipc_receive */
    char pending[256];   /* the waiting payload, exact */
} IPCChannel;

typedef struct {
    IPCChannel channels[MAX_IPC_CHANNELS];
    int channel_count;
    int default_port;
    int default_pipe;
    time_t last_ipc_activity; /* 0 until an accepted send */
} IPCState;

void ipc_init(void* state);
void ipc_run(void* state);
void ipc_cleanup(void* state);

/* Create one channel exactly; returns its index or -1. Empty or
 * over-long names, duplicate names, an out-of-range type,
 * negative endpoints, or a full table reject with state
 * untouched — names are never truncated into a collision. */
int ipc_create_channel(IPCState* ipc, const char* name, IPCType type, int source, int dest);
/* Queue one payload on an active channel; returns size or -1.
 * Oversize payloads and a channel still holding undelivered
 * bytes reject instead of truncating or overwriting. */
int ipc_send(IPCState* ipc, const char* channel, const void* data, int size);
/* Copy out waiting bytes; returns bytes copied or -1 when none
 * wait. A short buffer leaves the remainder pending. */
int ipc_receive(IPCState* ipc, const char* channel, void* data, int max_size);
int ipc_route(IPCState* ipc, const char* from_module, const char* to_module, const void* data, int size);

/* Binary MSG_NOTIFY payload for ipc_handle_message. */
typedef struct {
    char name[32];       /* nonempty, zero-padded */
    int type;            /* IPCType, as reported */
    int source;          /* >= 0, as reported */
    int destination;     /* >= 0, as reported */
    int64_t timestamp;   /* >= 0, producer-reported seconds */
} IpcChannelMsg;

/* Real handler (dummy-handler tranche 11): MSG_NOTIFY
 * IpcChannelMsg creates the channel exactly and sends nothing —
 * no traffic is fabricated by message. Unknown types and
 * malformed payloads reject (-1) with state untouched. */
int ipc_handle_message(const Message* msg);

IPCState* ipc_module_state(void);
Module* ipc_module(void);

#endif
