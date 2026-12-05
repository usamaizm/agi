#ifndef EVENT_BUS_H
#define EVENT_BUS_H

#include "module.h"

#define EVENT_BUS_MAX_EVENTS 128
#define EVENT_BUS_MAX_PAYLOAD 128

typedef enum {
    EVENT_BUS_NONE = 0,
    EVENT_BUS_PERCEPT_RECEIVED,
    EVENT_BUS_MEMORY_STORED,
    EVENT_BUS_GOAL_CREATED,
    EVENT_BUS_PLAN_SELECTED,
    EVENT_BUS_ACTION_PROPOSED,
    EVENT_BUS_ACTION_COMPLETED,
    EVENT_BUS_ERROR_RAISED,
    EVENT_BUS_IMPROVEMENT_PROPOSED
} EventBusType;

typedef struct {
    int id;
    EventBusType type;
    char source[32];
    char payload[EVENT_BUS_MAX_PAYLOAD];
    long timestamp;
    int handled;
} EventBusEvent;

typedef struct {
    EventBusEvent events[EVENT_BUS_MAX_EVENTS];
    int event_count;
    int next_id;
    int dropped;
} EventBusState;

void event_bus_init(void* state);
void event_bus_run(void* state);
void event_bus_cleanup(void* state);

int event_bus_publish(EventBusState* bus, EventBusType type, const char* source, const char* payload);
int event_bus_mark_handled(EventBusState* bus, int id);
const EventBusEvent* event_bus_latest(EventBusState* bus);
int event_bus_count(EventBusState* bus);

EventBusState* event_bus_module_state(void);
Module* event_bus_module(void);

#endif
