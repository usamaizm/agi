/*
 * ports.c — legacy in-process managed ports, exact. Ports are
 * registered explicitly (seeded topology at init, then producer
 * reports); explicit sends queue payloads verbatim. Nothing
 * truncates a payload, invents traffic, or stamps activity
 * that did not happen.
 */
#include "ports.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static PortsState ports_state = {0};

static int ports_register_at(PortsState* p, const char* name, time_t created) {
    if (!p || !name || !name[0] || strlen(name) >= 32 ||
        p->port_count >= MAX_MANAGED_PORTS) {
        return -1;
    }
    for (int i = 0; i < p->port_count; i++) {
        if (strcmp(p->ports[i].name, name) == 0) return -1;
    }
    ManagedPort* port = &p->ports[p->port_count];
    memset(port, 0, sizeof(*port));
    memcpy(port->name, name, strlen(name));
    port->port_id = p->port_count;
    port->max_messages = PORT_MAX_MESSAGES;
    port->active = 1;
    port->created = created;
    p->port_count++;
    return port->port_id;
}

void ports_init(void* state) {
    PortsState* p = (PortsState*)state;
    if (!p) return;
    memset(p, 0, sizeof(*p));
    /* Seeded declared topology; no traffic has occurred. */
    time_t now = time(NULL);
    const char* seeds[] = {
        "identity", "goal", "knowledge", "reasoning", "io",
        "language", "vision", "hearing", "speech", "ai",
        "network", "motor", "emotion", "consolidation", "brain",
        "soul", "heart", "knowledge_graph", "vitals", "notes",
        "propagation", "backup", "spawn", "reproduction",
        "confusion", "goals", "pipe", "pipes", "pipeline",
        "pipelines", "ports"
    };
    for (unsigned int i = 0; i < sizeof(seeds) / sizeof(seeds[0]); i++) {
        ports_register_at(p, seeds[i], now);
    }
}

int ports_register(PortsState* p, const char* name) {
    return ports_register_at(p, name, time(NULL));
}

int ports_unregister(PortsState* p, const char* name) {
    if (!p || !name) return -1;
    for (int i = 0; i < p->port_count; i++) {
        if (strcmp(p->ports[i].name, name) == 0) {
            if (!p->ports[i].active) return -1;
            p->ports[i].active = 0;
            return 0;
        }
    }
    return -1;
}

static int ports_queue(ManagedPort* port, const void* data, int size) {
    if (port->message_count >= port->max_messages) return -1;
    memcpy(port->slots[port->message_count], data, (size_t)size);
    port->slot_sizes[port->message_count] = size;
    port->message_count++;
    return size;
}

int ports_send_to(PortsState* p, const char* from, const char* to,
                  const void* data, int size) {
    if (!p || !from || !to || !data || size <= 0 ||
        size > PORT_SLOT_SIZE) {
        return -1;
    }
    int from_idx = -1, to_idx = -1;
    for (int i = 0; i < p->port_count; i++) {
        if (p->ports[i].active) {
            if (strcmp(p->ports[i].name, from) == 0) from_idx = i;
            if (strcmp(p->ports[i].name, to) == 0) to_idx = i;
        }
    }
    if (from_idx < 0 || to_idx < 0) return -1;
    if (ports_queue(&p->ports[to_idx], data, size) < 0) return -1;
    p->last_activity = time(NULL);
    return size;
}

int ports_broadcast(PortsState* p, const char* from, const void* data,
                    int size) {
    if (!p || !from || !data || size <= 0 || size > PORT_SLOT_SIZE) {
        return 0;
    }
    int from_idx = -1;
    for (int i = 0; i < p->port_count; i++) {
        if (p->ports[i].active && strcmp(p->ports[i].name, from) == 0) {
            from_idx = i;
            break;
        }
    }
    if (from_idx < 0) return 0;
    int sent = 0;
    for (int i = 0; i < p->port_count; i++) {
        if (i != from_idx && p->ports[i].active &&
            ports_queue(&p->ports[i], data, size) >= 0) {
            sent++;
        }
    }
    if (sent > 0) p->last_activity = time(NULL);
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

static int ports_padded_field(const char* field, size_t size) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == 0 || len == size) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

int ports_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(PortsRegisterMsg)) {
        return -1;
    }
    PortsRegisterMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.timestamp < 0 ||
        !ports_padded_field(payload.name, sizeof(payload.name))) {
        return -1;
    }
    return ports_register_at(&ports_state, payload.name,
                             (time_t)payload.timestamp) >= 0 ? 0 : -1;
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
