/*
 * ports.c — legacy in-process managed-port compatibility API.
 * Autonomous traffic is disabled because no real producers/consumers are
 * registered; explicit send calls are the only source of messages.
 */
#include "ports.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

#define PORT_MSG_BUFFER 512

static char message_buffers[MAX_MANAGED_PORTS][PORT_MSG_BUFFER];
static PortsState ports_state = {0};

void ports_init(void* state) {
    PortsState* p = (PortsState*)state;
    p->port_count = 0;
    p->last_activity = time(NULL);

    
    ports_register(p, "identity");
    ports_register(p, "goal");
    ports_register(p, "knowledge");
    ports_register(p, "reasoning");
    ports_register(p, "io");
    ports_register(p, "language");
    ports_register(p, "vision");
    ports_register(p, "hearing");
    ports_register(p, "speech");
    ports_register(p, "ai");
    ports_register(p, "network");
    ports_register(p, "motor");
    ports_register(p, "emotion");
    ports_register(p, "consolidation");
    ports_register(p, "brain");
    ports_register(p, "soul");
    ports_register(p, "heart");
    ports_register(p, "knowledge_graph");
    ports_register(p, "vitals");
    ports_register(p, "notes");
    ports_register(p, "propagation");
    ports_register(p, "backup");
    ports_register(p, "spawn");
    ports_register(p, "reproduction");
    ports_register(p, "confusion");
    ports_register(p, "goals");
    ports_register(p, "pipe");
    ports_register(p, "pipes");
    ports_register(p, "pipeline");
    ports_register(p, "pipelines");
    ports_register(p, "ports");
}

int ports_register(PortsState* p, const char* name) {
    if (!p || !name || p->port_count >= MAX_MANAGED_PORTS) return -1;

    
    for (int i = 0; i < p->port_count; i++) {
        if (strcmp(p->ports[i].name, name) == 0) {
            return p->ports[i].port_id;
        }
    }

    ManagedPort* port = &p->ports[p->port_count];
    strncpy(port->name, name, 31);
    port->name[31] = '\0';
    port->port_id = p->port_count;
    port->message_count = 0;
    port->max_messages = 4;
    port->active = 1;
    port->created = time(NULL);

    p->port_count++;
    return port->port_id;
}

int ports_unregister(PortsState* p, const char* name) {
    if (!p || !name) return -1;

    for (int i = 0; i < p->port_count; i++) {
        if (strcmp(p->ports[i].name, name) == 0) {
            p->ports[i].active = 0;
            return 0;
        }
    }
    return -1;
}

int ports_send_to(PortsState* p, const char* from, const char* to, const void* data, int size) {
    if (!p || !from || !to || !data || size <= 0) return -1;

    int from_idx = -1, to_idx = -1;

    for (int i = 0; i < p->port_count; i++) {
        if (p->ports[i].active) {
            if (strcmp(p->ports[i].name, from) == 0) from_idx = i;
            if (strcmp(p->ports[i].name, to) == 0) to_idx = i;
        }
    }

    if (from_idx < 0 || to_idx < 0) return -1;

    
    if (p->ports[to_idx].message_count < p->ports[to_idx].max_messages) {
        if (size > 128) size = 128;
        memcpy(message_buffers[to_idx] + p->ports[to_idx].message_count * 128, data, size);
        p->ports[to_idx].message_count++;
        p->last_activity = time(NULL);
        return size;
    }

    return -1;
}

int ports_broadcast(PortsState* p, const char* from, const void* data, int size) {
    if (!p || !from || !data || size <= 0) return 0;

    int sent = 0;
    int from_idx = -1;

    for (int i = 0; i < p->port_count; i++) {
        if (p->ports[i].active && strcmp(p->ports[i].name, from) == 0) {
            from_idx = i;
            break;
        }
    }

    if (from_idx < 0) return 0;

    for (int i = 0; i < p->port_count; i++) {
        if (i != from_idx && p->ports[i].active) {
            if (p->ports[i].message_count < p->ports[i].max_messages) {
                if (size > 128) size = 128;
                memcpy(message_buffers[i] + p->ports[i].message_count * 128, data, size);
                p->ports[i].message_count++;
                sent++;
            }
        }
    }

    p->last_activity = time(NULL);
    return sent;
}

void ports_run(void* state) {
    /* Legacy managed ports have no real producers or consumers.
       Traffic is created only through the explicit send APIs. */
    (void)state;
}

void ports_cleanup(void* state) {
    PortsState* p = (PortsState*)state;
    if (p) {
        printf("[Ports] Total ports: %d\n", p->port_count);
        int active = 0;
        int total_msgs = 0;
        for (int i = 0; i < p->port_count; i++) {
            if (p->ports[i].active) active++;
            total_msgs += p->ports[i].message_count;
        }
        printf("[Ports] Active: %d, Total messages: %d\n", active, total_msgs);
    }
}

PortsState* ports_module_state(void) {
    return &ports_state;
}

Module* ports_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "ports", &ports_state, 
                      ports_init, ports_run, ports_cleanup);
    }
    return &m;
}