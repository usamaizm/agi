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

/* Shared reply frame for typed command handlers (sensors, agency,
 * body/memory tranches): one MSG_RESPONSE per well-formed local
 * MSG_REQUEST, user_data echoing the request correlation id.
 * result mirrors the handler return (0 ok, -1 rejected/abstained);
 * value_i/value_f/text carry the op's primary observable (count,
 * score, latest text) when one exists, else zero/empty — an
 * abstention never fabricates a value. Malformed or remote-origin
 * requests get no reply at all (fail closed, nothing to correlate). */
#define PROTO_REPLY_MAGIC UINT32_C(0x52504C59) /* "RPLY" */
typedef struct {
    uint32_t magic;   /* PROTO_REPLY_MAGIC */
    int32_t op;       /* echoed command op */
    int32_t result;   /* handler result: 0 or -1 */
    int64_t value_i;  /* primary integer observable, else 0 */
    double value_f;   /* primary float observable, else 0 */
    char text[64];    /* primary text observable, else empty */
} ProtoReplyMsg;

static inline int proto_reply_module(const char* module, const Message* request,
                                     int32_t op, int32_t result,
                                     int64_t value_i, double value_f,
                                     const char* text) {
    if (!module || !request || request->from_port < 0) return -1;
    ProtoReplyMsg reply;
    memset(&reply, 0, sizeof(reply));
    reply.magic = PROTO_REPLY_MAGIC;
    reply.op = op;
    reply.result = result;
    reply.value_i = value_i;
    reply.value_f = value_f;
    if (text) {
        size_t n = strlen(text);
        if (n >= sizeof(reply.text)) n = sizeof(reply.text) - 1;
        memcpy(reply.text, text, n);
    }
    int self = port_find(get_port_manager(), module);
    return proto_respond(self, request, &reply, sizeof(reply));
}

#endif
