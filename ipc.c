/*
 * ipc.c — legacy in-process IPC channels, exact. Channels are
 * created explicitly (seeded topology at init, then producer
 * reports); sending queues one payload and receiving copies the
 * waiting bytes out. Nothing truncates, overwrites undelivered
 * bytes, or invents traffic or activity times.
 */
#include "ipc.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

#define IPC_BUFFER_SIZE 256

static IPCState ipc_state = {0};

static int ipc_create_at(IPCState* ipc, const char* name, IPCType type,
                         int source, int dest, time_t created) {
    if (!ipc || !name || !name[0] || strlen(name) >= 32 ||
        type < IPC_TYPE_PORT || type > IPC_TYPE_PIPELINE ||
        source < 0 || dest < 0 ||
        ipc->channel_count >= MAX_IPC_CHANNELS) {
        return -1;
    }
    for (int i = 0; i < ipc->channel_count; i++) {
        if (strcmp(ipc->channels[i].name, name) == 0) return -1;
    }
    IPCChannel* ch = &ipc->channels[ipc->channel_count];
    memset(ch, 0, sizeof(*ch));
    memcpy(ch->name, name, strlen(name));
    ch->type = type;
    ch->source = source;
    ch->destination = dest;
    ch->active = 1;
    ch->last_used = created;
    ipc->channel_count++;
    return ipc->channel_count - 1;
}

void ipc_init(void* state) {
    IPCState* ipc = (IPCState*)state;
    if (!ipc) return;
    memset(ipc, 0, sizeof(*ipc));
    ipc->default_port = 0;
    ipc->default_pipe = 1;
    /* Seeded declared topology; no traffic has occurred. */
    time_t now = time(NULL);
    ipc_create_at(ipc, "knowledge_port", IPC_TYPE_PORT, 2, 3, now);
    ipc_create_at(ipc, "reasoning_port", IPC_TYPE_PORT, 3, 4, now);
    ipc_create_at(ipc, "io_to_lang", IPC_TYPE_PIPE, 4, 5, now);
    ipc_create_at(ipc, "vision_to_ai", IPC_TYPE_PIPE, 6, 9, now);
    ipc_create_at(ipc, "ai_brain_loop", IPC_TYPE_PIPELINE, 9, 15, now);
    ipc_create_at(ipc, "brain_reasoning", IPC_TYPE_PIPELINE, 15, 3, now);
    ipc_create_at(ipc, "goal_action", IPC_TYPE_PORT, 1, 11, now);
    ipc_create_at(ipc, "language_output", IPC_TYPE_PIPE, 5, 11, now);
    ipc_create_at(ipc, "knowledge_ai", IPC_TYPE_PIPELINE, 2, 9, now);
    ipc_create_at(ipc, "brain_heart", IPC_TYPE_PORT, 15, 18, now);
}

int ipc_create_channel(IPCState* ipc, const char* name, IPCType type,
                       int source, int dest) {
    return ipc_create_at(ipc, name, type, source, dest, time(NULL));
}

static IPCChannel* ipc_find(IPCState* ipc, const char* channel) {
    if (!ipc || !channel) return NULL;
    for (int i = 0; i < ipc->channel_count; i++) {
        if (ipc->channels[i].active &&
            strcmp(ipc->channels[i].name, channel) == 0) {
            return &ipc->channels[i];
        }
    }
    return NULL;
}

int ipc_send(IPCState* ipc, const char* channel, const void* data, int size) {
    IPCChannel* ch = ipc_find(ipc, channel);
    if (!ch || !data || size <= 0 || size > IPC_BUFFER_SIZE ||
        ch->pending_size > 0) {
        return -1;
    }
    memcpy(ch->pending, data, (size_t)size);
    ch->pending_size = size;
    ch->message_count++;
    ch->last_used = time(NULL);
    ipc->last_ipc_activity = ch->last_used;
    return size;
}

int ipc_receive(IPCState* ipc, const char* channel, void* data, int max_size) {
    IPCChannel* ch = ipc_find(ipc, channel);
    if (!ch || !data || max_size <= 0 || ch->pending_size <= 0) return -1;
    int size = max_size < ch->pending_size ? max_size : ch->pending_size;
    memcpy(data, ch->pending, (size_t)size);
    ch->pending_size -= size;
    if (ch->pending_size > 0) {
        memmove(ch->pending, ch->pending + size, (size_t)ch->pending_size);
    }
    return size;
}

int ipc_route(IPCState* ipc, const char* from_module, const char* to_module,
              const void* data, int size) {
    if (!ipc || !from_module || !to_module || !data || size <= 0) return -1;
    /* Reject instead of truncating the route name into a collision. */
    size_t from_len = strlen(from_module);
    size_t to_len = strlen(to_module);
    if (from_len + to_len + 4 >= 64) return -1;
    char route_name[64];
    memcpy(route_name, from_module, from_len);
    memcpy(route_name + from_len, "_to_", 4);
    memcpy(route_name + from_len + 4, to_module, to_len + 1);
    return ipc_send(ipc, route_name, data, size);
}

void ipc_run(void* state) {
    /* Channels have no registered autonomous producers. Messages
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

static int ipc_padded_field(const char* field, size_t size) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == 0 || len == size) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

int ipc_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(IpcChannelMsg)) {
        return -1;
    }
    IpcChannelMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.type < IPC_TYPE_PORT || payload.type > IPC_TYPE_PIPELINE ||
        payload.source < 0 || payload.destination < 0 ||
        payload.timestamp < 0 ||
        !ipc_padded_field(payload.name, sizeof(payload.name))) {
        return -1;
    }
    return ipc_create_at(&ipc_state, payload.name, (IPCType)payload.type,
                         payload.source, payload.destination,
                         (time_t)payload.timestamp) >= 0 ? 0 : -1;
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
