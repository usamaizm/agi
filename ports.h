#ifndef PORTS_H
#define PORTS_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_MANAGED_PORTS 32
#define PORT_SLOT_SIZE 128
#define PORT_MAX_MESSAGES 4

typedef struct {
    char name[32];
    int port_id;
    int message_count;   /* payloads currently queued, exact */
    int max_messages;
    int active;
    time_t created;
    int slot_sizes[PORT_MAX_MESSAGES];
    char slots[PORT_MAX_MESSAGES][PORT_SLOT_SIZE];
} ManagedPort;

typedef struct {
    ManagedPort ports[MAX_MANAGED_PORTS];
    int port_count;
    time_t last_activity; /* 0 until an accepted send */
} PortsState;

void ports_init(void* state);
void ports_run(void* state);
void ports_cleanup(void* state);

/* Register one port exactly; returns its id or -1. Empty or
 * over-long names, duplicates, or a full table reject with
 * state untouched. */
int ports_register(PortsState* p, const char* name);
int ports_unregister(PortsState* p, const char* name);
/* Queue one payload; returns size or -1. Payloads over
 * PORT_SLOT_SIZE reject instead of truncating. */
int ports_send_to(PortsState* p, const char* from, const char* to, const void* data, int size);
/* Queue one payload on every other active port with room;
 * returns how many accepted it. Oversize rejects outright. */
int ports_broadcast(PortsState* p, const char* from, const void* data, int size);

/* Binary MSG_NOTIFY payload for ports_handle_message. */
typedef struct {
    char name[32];       /* nonempty, zero-padded */
    int64_t timestamp;   /* >= 0, producer-reported seconds */
} PortsRegisterMsg;

/* Real handler (dummy-handler tranche 11): MSG_NOTIFY
 * PortsRegisterMsg registers the port exactly and sends
 * nothing. Unknown types and malformed payloads reject (-1)
 * with state untouched. */
int ports_handle_message(const Message* msg);

PortsState* ports_module_state(void);
Module* ports_module(void);

#endif
