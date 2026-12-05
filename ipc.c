#include "ipc.h"
#include "knowledge.h"
#include "ai.h"
#include "reasoning.h"
#include "brain.h"
#include "language.h"
#include "motor.h"
#include <stdio.h>
#include <stdlib.h>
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
    IPCState* ipc = (IPCState*)state;
    SystemContext* ctx = agi_context();
    if (!ipc || !ctx) return;

    KnowledgeState* k = knowledge_module_state();
    AIState* ai = ai_module_state();
    ReasoningState* r = reasoning_module_state();
    BrainState* b = brain_module_state();

    
    if (k && k->fact_count > 0 && rand() % 100 < 12) {
        char data[64];
        snprintf(data, 64, "knowledge:%d", k->fact_count);
        ipc_route(ipc, "knowledge", "reasoning", data, strlen(data));
        ipc_send(ipc, "knowledge_port", data, strlen(data));
    }

    if (ai && ai->training_iterations > 0 && rand() % 100 < 15) {
        char data[64];
        snprintf(data, 64, "ai:%.2f", ai->total_error);
        ipc_route(ipc, "ai", "brain", data, strlen(data));
    }

    if (r && r->conclusion_count > 0 && rand() % 100 < 12) {
        ipc_route(ipc, "reasoning", "brain", "reasoning_done", 14);
    }

    if (b && b->global_activity > 0.5f && rand() % 100 < 10) {
        char data[64];
        snprintf(data, 64, "brain:%.2f", b->global_activity);
        ipc_route(ipc, "brain", "heart", data, strlen(data));
    }

    
    int active_channels = 0;
    int total_messages = 0;
    for (int i = 0; i < ipc->channel_count; i++) {
        if (ipc->channels[i].active) {
            active_channels++;
            total_messages += ipc->channels[i].message_count;
        }
    }

    
    if (active_channels > 0) {
        float activity = (float)active_channels / ipc->channel_count;
        emit_action(ctx, 1, activity * 0.5f, 25);
    }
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