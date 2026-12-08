#ifndef IPC_H
#define IPC_H

#include "module.h"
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
    time_t last_used;
    int message_count;
} IPCChannel;

typedef struct {
    IPCChannel channels[MAX_IPC_CHANNELS];
    int channel_count;
    int default_port;
    int default_pipe;
    time_t last_ipc_activity;
} IPCState;

void ipc_init(void* state);
void ipc_run(void* state);
void ipc_cleanup(void* state);

int ipc_create_channel(IPCState* ipc, const char* name, IPCType type, int source, int dest);
int ipc_send(IPCState* ipc, const char* channel, const void* data, int size);
int ipc_receive(IPCState* ipc, const char* channel, void* data, int max_size);
int ipc_route(IPCState* ipc, const char* from_module, const char* to_module, const void* data, int size);

IPCState* ipc_module_state(void);
Module* ipc_module(void);

#endif