#include "event_bus.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static EventBusState state = {0};

void event_bus_init(void* state_ptr) {
    EventBusState* bus = (EventBusState*)state_ptr;
    if (!bus) return;
    memset(bus, 0, sizeof(EventBusState));
    bus->next_id = 1;
}

void event_bus_run(void* state_ptr) {
    EventBusState* bus = (EventBusState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!bus || !ctx) return;
    if (bus->event_count > 0) emit_action(ctx, ACTION_REWARD, 0.01f, 0);
}

void event_bus_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int event_bus_publish(EventBusState* bus, EventBusType type, const char* source, const char* payload) {
    if (!bus || !source) return -1;
    if (bus->event_count >= EVENT_BUS_MAX_EVENTS) {
        bus->dropped++;
        return -1;
    }

    EventBusEvent* e = &bus->events[bus->event_count++];
    e->id = bus->next_id++;
    e->type = type;
    strncpy(e->source, source, sizeof(e->source) - 1);
    e->source[sizeof(e->source) - 1] = '\0';
    if (payload) {
        strncpy(e->payload, payload, sizeof(e->payload) - 1);
        e->payload[sizeof(e->payload) - 1] = '\0';
    } else {
        e->payload[0] = '\0';
    }
    e->timestamp = time(NULL);
    e->handled = 0;

    /* Notify fabric subscribers (best-effort: a full subscriber
     * queue drops the notice, counted by the port's drop counter). */
    PortManager* pm = get_port_manager();
    int from_port = port_find(pm, "event_bus");
    for (int i = 0; i < bus->sub_count; i++) {
        port_send(pm, from_port, bus->sub_ports[i], e->payload,
                  strlen(e->payload) + 1, MSG_NOTIFY);
    }
    return e->id;
}

int event_bus_subscribe(EventBusState* bus, int port) {
    if (!bus || port < 0 || bus->sub_count >= EVENT_BUS_MAX_SUBSCRIBERS) return -1;
    if (port == port_find(get_port_manager(), "event_bus")) return -1;   /* no self-loop */
    for (int i = 0; i < bus->sub_count; i++) {
        if (bus->sub_ports[i] == port) return 0;   /* already subscribed */
    }
    bus->sub_ports[bus->sub_count++] = port;
    return 0;
}

int event_bus_handle_message(const Message* msg) {
    if (!msg) return -1;
    EventBusType type;
    if (msg->type == MSG_ERROR) {
        type = EVENT_BUS_ERROR_RAISED;
    } else if (msg->type == MSG_NOTIFY || msg->type == MSG_BROADCAST) {
        type = EVENT_BUS_PERCEPT_RECEIVED;
    } else {
        return 0;   /* absorbed */
    }

    const char* source = "system";
    PortManager* pm = get_port_manager();
    if (pm && msg->from_port >= 0 && msg->from_port < MAX_PORTS &&
        pm->ports[msg->from_port].name[0] != '\0') {
        source = pm->ports[msg->from_port].name;
    }

    char payload[EVENT_BUS_MAX_PAYLOAD];
    if (msg->type == MSG_NOTIFY && msg->size == sizeof(float)) {
        float v;
        memcpy(&v, msg->data, sizeof(v));
        snprintf(payload, sizeof(payload), "%.3f", (double)v);
    } else {
        size_t n = msg->size < sizeof(payload) - 1 ? msg->size : sizeof(payload) - 1;
        memcpy(payload, msg->data, n);
        payload[n] = '\0';
    }
    event_bus_publish(&state, type, source, payload);
    return 0;
}

int event_bus_mark_handled(EventBusState* bus, int id) {
    if (!bus || id <= 0) return -1;
    for (int i = 0; i < bus->event_count; i++) {
        if (bus->events[i].id == id) {
            bus->events[i].handled = 1;
            return 0;
        }
    }
    return -1;
}

const EventBusEvent* event_bus_latest(EventBusState* bus) {
    if (!bus || bus->event_count == 0) return NULL;
    return &bus->events[bus->event_count - 1];
}

int event_bus_count(EventBusState* bus) {
    return bus ? bus->event_count : 0;
}

EventBusState* event_bus_module_state(void) {
    return &state;
}

Module* event_bus_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "event_bus", &state, event_bus_init, event_bus_run, event_bus_cleanup);
    }
    return &m;
}
