#include "fabric.h"

#include "bus.h"
#include "router.h"

#include <stdio.h>
#include <string.h>

static FabricState state;

static const char* message_type_name(MessageType type) {
    switch (type) {
        case MSG_REQUEST: return "MSG_REQUEST";
        case MSG_RESPONSE: return "MSG_RESPONSE";
        case MSG_BROADCAST: return "MSG_BROADCAST";
        case MSG_NOTIFY: return "MSG_NOTIFY";
        case MSG_ERROR: return "MSG_ERROR";
        case MSG_TIMER: return "MSG_TIMER";
        case MSG_SHUTDOWN: return "MSG_SHUTDOWN";
        case MSG_OBSERVATION: return "MSG_OBSERVATION";
        case MSG_NONE:
        default: return "MSG_NONE";
    }
}

void fabric_init(void* state_ptr) {
    FabricState* fabric = (FabricState*)state_ptr;
    if (fabric) memset(fabric, 0, sizeof(*fabric));
}

int fabric_connect(FabricState* fabric, const char* source,
                   const char* target, const char* signal_type,
                   int allowed, int advisory_only) {
    if (!fabric || !source || !target || !signal_type ||
        !source[0] || !target[0] || !signal_type[0] ||
        strlen(source) >= sizeof(fabric->links[0].source) ||
        strlen(target) >= sizeof(fabric->links[0].target) ||
        strlen(signal_type) >= sizeof(fabric->links[0].signal_type)) {
        return -1;
    }

    for (int i = 0; i < fabric->link_count; ++i) {
        FabricLink* link = &fabric->links[i];
        if (strcmp(link->source, source) == 0 &&
            strcmp(link->target, target) == 0 &&
            strcmp(link->signal_type, signal_type) == 0) {
            return link->active ? i : -1;
        }
    }
    if (fabric->link_count >= FABRIC_MAX_LINKS) return -1;

    RouterState* router = router_module_state();
    int verdict = router_lookup(router, source, target, signal_type);
    if (verdict == 0) return -1; /* first-match deny cannot be overridden */
    if (verdict < 0 &&
        router_allow(router, source, target, signal_type,
                     allowed, advisory_only) < 0) return -1;
    if (verdict == 1 && !allowed && !advisory_only) return -1;

    FabricLink* link = &fabric->links[fabric->link_count];
    strncpy(link->source, source, sizeof(link->source) - 1);
    strncpy(link->target, target, sizeof(link->target) - 1);
    strncpy(link->signal_type, signal_type, sizeof(link->signal_type) - 1);
    link->active = (allowed || advisory_only) ? 1 : 0;
    return fabric->link_count++;
}

int fabric_is_connected(FabricState* fabric, const char* source,
                        const char* target, MessageType type) {
    if (!fabric || !source || !target) return 0;
    const char* signal = message_type_name(type);
    for (int i = 0; i < fabric->link_count; ++i) {
        const FabricLink* link = &fabric->links[i];
        if (link->active && strcmp(link->source, source) == 0 &&
            strcmp(link->target, target) == 0 &&
            (strcmp(link->signal_type, "*") == 0 ||
             strcmp(link->signal_type, signal) == 0)) return 1;
    }
    return 0;
}

int fabric_send(FabricState* fabric, const char* source,
                const char* target, const void* data, size_t size,
                MessageType type) {
    if (!fabric_is_connected(fabric, source, target, type)) {
        if (fabric) fabric->rejected_sends++;
        return -1;
    }
    if (bus_send(source, target, data, size, type) != 0) {
        fabric->rejected_sends++;
        return -1;
    }
    fabric->sends++;
    return 0;
}

int fabric_broadcast(const char* source, const void* data, size_t size) {
    return bus_broadcast(source, data, size);
}

FabricState* fabric_state(void) {
    return &state;
}
