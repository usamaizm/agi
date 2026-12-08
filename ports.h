#ifndef PORTS_H
#define PORTS_H

#include "module.h"
#include <time.h>

#define MAX_MANAGED_PORTS 32

typedef struct {
    char name[32];
    int port_id;
    int message_count;
    int max_messages;
    int active;
    time_t created;
} ManagedPort;

typedef struct {
    ManagedPort ports[MAX_MANAGED_PORTS];
    int port_count;
    time_t last_activity;
} PortsState;

void ports_init(void* state);
void ports_run(void* state);
void ports_cleanup(void* state);

int ports_register(PortsState* p, const char* name);
int ports_unregister(PortsState* p, const char* name);
int ports_send_to(PortsState* p, const char* from, const char* to, const void* data, int size);
int ports_broadcast(PortsState* p, const char* from, const void* data, int size);

PortsState* ports_module_state(void);
Module* ports_module(void);

#endif