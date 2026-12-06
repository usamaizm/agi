#ifndef PROTOCOLS_H
#define PROTOCOLS_H

/*
 * protocols.h — the message conventions every module can rely on.
 * Full description: docs/PROTOCOLS.md. This header is the taxonomy
 * in code form; if the two disagree, the code here wins and the
 * doc is wrong.
 *
 * Taxonomy (MessageType -> payload convention):
 *   MSG_NOTIFY    float payload  = a sensor-style reading (sensors.c)
 *                 string payload = a named event notice (event_bus)
 *   MSG_REQUEST   string payload = "remember/do this"; sender sets
 *                 user_data to a correlation id and may expect one
 *                 MSG_RESPONSE with the same user_data
 *   MSG_RESPONSE  payload defined by the responder; user_data echoes
 *                 the request's correlation id
 *   MSG_BROADCAST any payload; fan-out to every port (kernel_broadcast)
 *   MSG_TIMER     payload set by whoever armed the timer (timer.c)
 *   MSG_ERROR     string payload describing the failure
 *   MSG_SHUTDOWN  no payload; reserved
 *   MSG_NONE      unused
 *
 * Connection policy (which source->target pairs are intended) lives
 * in the router table, seeded in init.c and consulted on every send
 * (kernel.c send hook). Undeclared sends are delivered and counted
 * during migration — see NERVOUS_SYSTEM.md §4.6.
 */

#include "kernel.h"
#include "port.h"
#include <stdint.h>
#include <string.h>

/* Sensor-style notification: one float reading to a named module. */
static inline int proto_notify_float(int from_port, const char* to_module, float value) {
    return kernel_send(from_port, to_module, &value, sizeof(value), MSG_NOTIFY);
}

/* Request with correlation id (rides in Message.user_data). */
static inline int proto_request(int from_port, const char* to_module,
                                const void* data, size_t size, uintptr_t corr_id) {
    return kernel_send_typed(from_port, to_module, data, size, MSG_REQUEST, corr_id);
}

/* Reply to a request: MSG_RESPONSE back to the requester's port,
 * echoing its correlation id. Returns -1 when the request came
 * from the system port (-1), which has nowhere to reply to. */
static inline int proto_respond(int from_port, const Message* request,
                                const void* data, size_t size) {
    if (!request || request->from_port < 0) return -1;
    PortManager* pm = get_port_manager();
    int result = port_send_typed(pm, from_port, request->from_port, data, size,
                                 MSG_RESPONSE, request->user_data);
    if (result == 0) port_notify(pm, request->from_port);
    return result;
}

#endif
