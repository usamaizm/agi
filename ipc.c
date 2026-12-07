/*
 * ipc.c — legacy in-process IPC channel compatibility API.
 * Channels remain explicitly driven; the module callback does not invent
 * traffic or imply inter-module communication that has not occurred.
 */
#include "ipc.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

#define IPC_BUFFER_SIZE 256

static char ipc_buffers[MAX_IPC_CHANNELS][IPC_BUFFER_SIZE];
static IPCState ipc_state = {0};

void ipc_init(void* state) {
    IPCState* ipc = (IPCState*)state;
    ipc->channel_count = 0;
    ipc->default_port = 0;
    ipc->default_pipe = 1;
    ipc->last_ipc_activity = time(NULL);

    
    ipc_create_channel(ipc, "knowledge_port", IPC_TYPE_PORT, 2, 3);
    ipc_create_channel(ipc, "reasoning_port", IPC_TYPE_PORT, 3, 4);
    ipc_create_channel(ipc, "io_to_lang", IPC_TYPE_PIPE, 4, 5);
    ipc_create_channel(ipc, "vision_to_ai", IPC_TYPE_PIPE, 6, 9);
    ipc_create_channel(ipc, "ai_brain_loop", IPC_TYPE_PIPELINE, 9, 15);
    ipc_create_channel(ipc, "brain_reasoning", IPC_TYPE_PIPELINE, 15, 3);
    ipc_create_channel(ipc, "goal_action", IPC_TYPE_PORT, 1, 11);
    ipc_create_channel(ipc, "language_output", IPC_TYPE_PIPE, 5, 11);
    ipc_create_channel(ipc, "knowledge_ai", IPC_TYPE_PIPELINE, 2, 9);
    ipc_create_channel(ipc, "brain_heart", IPC_TYPE_PORT, 15, 18);
}

int ipc_create_channel(IPCState* ipc, const char* name, IPCType type, int source, int dest) {
    if (!ipc || !name || ipc->channel_count >= MAX_IPC_CHANNELS) return -1;

    IPCChannel* ch = &ipc->channels[ipc->channel_count];
    strncpy(ch->name, name, 31);
    ch->name[31] = '\0';
    ch->type = type;
    ch->source = source;
    ch->destination = dest;
    ch->active = 1;
    ch->last_used = time(NULL);
    ch->message_count = 0;

    ipc->channel_count++;
    return ipc->channel_count - 1;
}

int ipc_send(IPCState* ipc, const char* channel, const void* data, int size) {
    if (!ipc || !channel || !data || size <= 0) return -1;

    for (int i = 0; i < ipc->channel_count; i++) {
        if (ipc->channels[i].active && strcmp(ipc->channels[i].name, channel) == 0) {
            if (size > IPC_BUFFER_SIZE) return -1;
            memcpy(ipc_buffers[i], data, size);
            ipc->channels[i].last_used = time(NULL);
            ipc->channels[i].message_count++;
            ipc->last_ipc_activity = time(NULL);
            return size;
        }
    }
    return -1;
}

int ipc_receive(IPCState* ipc, const char* channel, void* data, int max_size) {
    if (!ipc || !channel || !data || max_size <= 0) return -1;

    for (int i = 0; i < ipc->channel_count; i++) {
        if (ipc->channels[i].active && strcmp(ipc->channels[i].name, channel) == 0) {
            if (ipc->channels[i].message_count > 0) {
                int size = max_size > IPC_BUFFER_SIZE ? IPC_BUFFER_SIZE : max_size;
                memcpy(data, ipc_buffers[i], size);
                ipc->channels[i].message_count--;
                return size;
            }
        }
    }
    return -1;
}

int ipc_route(IPCState* ipc, const char* from_module, const char* to_module, const void* data, int size) {
    if (!ipc || !from_module || !to_module || !data || size <= 0) return -1;

    
    char route_name[64];
    snprintf(route_name, 64, "%s_to_%s", from_module, to_module);

    
    for (int i = 0; i < ipc->channel_count; i++) {
        if (strcmp(ipc->channels[i].name, route_name) == 0) {
            return ipc_send(ipc, route_name, data, size);
        }
    }

    
    return -1;
}

void ipc_run(void* state) {
    /* Channels have no registered autonomous producers.  Messages
       are created only by explicit ipc_send()/ipc_route() calls. */
    (void)state;
}

void ipc_cleanup(void* state) {
    IPCState* ipc = (IPCState*)state;
    if (ipc) {
        printf("[IPC] Channels: %d\n", ipc->channel_count);
        int active = 0;
        int total_msgs = 0;
        for (int i = 0; i < ipc->channel_count; i++) {
            if (ipc->channels[i].active) {
                active++;
                printf("  - %s: %d messages\n", 
                       ipc->channels[i].name, 
                       ipc->channels[i].message_count);
            }
            total_msgs += ipc->channels[i].message_count;
        }
        printf("[IPC] Active: %d, Total: %d\n", active, total_msgs);
    }
}

IPCState* ipc_module_state(void) {
    return &ipc_state;
}

Module* ipc_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "ipc", &ipc_state, 
                      ipc_init, ipc_run, ipc_cleanup);
    }
    return &m;
}