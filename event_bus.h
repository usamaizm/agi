#ifndef EVENT_BUS_H
#define EVENT_BUS_H

#include <time.h>

/*
 * event_bus.h — typed event log with a port-fabric bridge.
 *
 * In-memory ring of (type, source, payload) events. Fabric ->
 * bus: MSG_NOTIFY/MSG_BROADCAST become PERCEPT_RECEIVED,
 * MSG_ERROR becomes ERROR_RAISED. Bus -> fabric: publish also
 * notifies subscribed ports (self-subscription rejected so the
 * bridge cannot loop). See docs/PROTOCOLS.md §4.
 */

#include "module.h"
#include "port.h"

#define EVENT_BUS_MAX_EVENTS 128
#define EVENT_BUS_MAX_PAYLOAD 128
#define EVENT_BUS_MAX_SUBSCRIBERS 8

typedef enum {
    EVENT_BUS_NONE = 0,
    EVENT_BUS_PERCEPT_RECEIVED,
    EVENT_BUS_MEMORY_STORED,
    EVENT_BUS_GOAL_CREATED,
    EVENT_BUS_PLAN_SELECTED,
    EVENT_BUS_ACTION_PROPOSED,
    EVENT_BUS_ACTION_COMPLETED,
    EVENT_BUS_ERROR_RAISED,
    EVENT_BUS_IMPROVEMENT_PROPOSED,
    EVENT_BUS_KNOWLEDGE_CHANGED,
    /* Milestone D: working memory publishes this (instead of a
     * scalar penalty) when its central-executive load crosses the
     * threshold. The payload carries the load ("load=<n>"). New
     * types are appended so existing values never shift. */
    EVENT_BUS_LOAD_HIGH
} EventBusType;

typedef struct {
    int id;
    EventBusType type;
    char source[32];
    char payload[EVENT_BUS_MAX_PAYLOAD];
    time_t timestamp;
    int handled;
} EventBusEvent;

typedef struct {
    EventBusEvent events[EVENT_BUS_MAX_EVENTS];
    int event_count;
    int next_id;
    int dropped;
    int sub_ports[EVENT_BUS_MAX_SUBSCRIBERS];   /* ports notified on publish */
    int sub_count;
} EventBusState;

void event_bus_init(void* state);
void event_bus_run(void* state);
void event_bus_cleanup(void* state);

int event_bus_publish(EventBusState* bus, EventBusType type, const char* source, const char* payload);
int event_bus_mark_handled(EventBusState* bus, int id);
const EventBusEvent* event_bus_latest(EventBusState* bus);
int event_bus_count(EventBusState* bus);

/* Pub/sub bridge to the port fabric (docs/PROTOCOLS.md): publish
 * also sends MSG_NOTIFY (payload = event payload string) to every
 * subscribed port. Subscribing the bus's own port is rejected so
 * the bridge cannot loop. Returns 0, or -1 on bad port/full. */
int event_bus_subscribe(EventBusState* bus, int port);

/* Fabric -> bus direction: MSG_NOTIFY/MSG_BROADCAST become
 * PERCEPT_RECEIVED events, MSG_ERROR becomes ERROR_RAISED. Source
 * is the sender's port name. Anything else is absorbed. */
int event_bus_handle_message(const Message* msg);

EventBusState* event_bus_module_state(void);
Module* event_bus_module(void);

#endif
