#include "ethernet_udp.h"
#include "interconnect_wire.h"
#include "kernel.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { int called; char payload[64]; uint64_t correlation; } Capture;
static void capture(void *ctx, const AgiWireMessage *m) {
    Capture *c = (Capture *)ctx;
    assert(strcmp(m->source, "node-a.memory") == 0);
    assert(strcmp(m->target, "node-b.reasoning") == 0);
    assert(m->message_type == MSG_REQUEST);
    assert(m->correlation_id == 77);
    assert(m->payload_size < sizeof(c->payload));
    memcpy(c->payload, m->payload, m->payload_size);
    c->payload[m->payload_size] = '\0';
    c->correlation = m->correlation_id;
    c->called++;
}
static int remote_handler_calls;
static int remote_handler(const Message *message) {
    remote_handler_calls++;
    assert(message->is_remote == 1);
    assert(strcmp(message->remote_source, "node-a.memory") == 0);
    assert(strcmp(message->remote_principal, "node-a-principal") == 0);
    assert(message->from_port == -2);
    assert(message->type == MSG_REQUEST);
    assert(message->size == sizeof("hello over UDP/IP"));
    assert(memcmp(message->data, "hello over UDP/IP", message->size) == 0);
    return 0;
}
static int authenticate_test_peer(void *ctx, const AgiWireMessage *message,
                                  char *principal, size_t capacity) {
    (void)ctx;
    if (strcmp(message->source, "node-a.memory") != 0 ||
        capacity < sizeof("node-a-principal")) return 0;
    strcpy(principal, "node-a-principal");
    return 1;
}
static int authorize_test_peer(void *ctx, const char *principal,
                               const char *source, const char *target,
                               MessageType type) {
    (void)ctx;
    return strcmp(principal, "node-a-principal") == 0 &&
           strcmp(source, "node-a.memory") == 0 &&
           strcmp(target, "reasoning") == 0 && type == MSG_REQUEST;
}
static int reject_test_peer(void *ctx, const char *principal,
                            const char *source, const char *target,
                            MessageType type) {
    (void)ctx; (void)principal; (void)source; (void)target; (void)type;
    return 0;
}
static int run_authenticated_dispatch(void) {
    AgiUdpTransport sender, receiver;
    KernelModule module = {0};
    const char payload[] = "hello over UDP/IP";
    assert(kernel_init() == 0);
    module.handle_message = remote_handler;
    module.priority = 1;
    assert(kernel_register_module("reasoning", &module) >= 0);
    assert(agi_udp_transport_init(&sender) == AGI_OK);
    assert(agi_udp_transport_init(&receiver) == AGI_OK);
    assert(agi_udp_transport_start(&receiver, "127.0.0.1", 0) == AGI_OK);
    assert(agi_udp_transport_add_peer(&sender, "reasoning", "127.0.0.1",
                                      agi_udp_transport_bound_port(&receiver)) == AGI_OK);
    assert(agi_udp_transport_start(&sender, "127.0.0.1", 0) == AGI_OK);
    agi_udp_transport_set_security(&receiver, authenticate_test_peer,
                                   authorize_test_peer, NULL);
    assert(agi_udp_transport_send(&sender, "node-a.memory", "reasoning",
                                  payload, sizeof(payload), MSG_REQUEST, 91) == AGI_OK);
    remote_handler_calls = 0;
    assert(agi_udp_transport_poll_kernel(&receiver, 1000) == AGI_OK);
    assert(kernel_poll_once(0) == 0);
    assert(remote_handler_calls == 1);
    /* A rejected authorization policy must prevent enqueue. */
    agi_udp_transport_set_security(&receiver, authenticate_test_peer,
                                   reject_test_peer, NULL);
    assert(agi_udp_transport_send(&sender, "node-a.memory", "reasoning",
                                  payload, sizeof(payload), MSG_REQUEST, 92) == AGI_OK);
    assert(agi_udp_transport_poll_kernel(&receiver, 1000) == AGI_ERR_INVALID);
    assert(kernel_get_stats()->total_messages == 1);
    /* A forged source identity must fail the verifier. */
    assert(agi_udp_transport_send(&sender, "node-x.spoofed", "reasoning",
                                  payload, sizeof(payload), MSG_REQUEST, 93) == AGI_OK);
    agi_udp_transport_set_security(&receiver, authenticate_test_peer,
                                   authorize_test_peer, NULL);
    assert(agi_udp_transport_poll_kernel(&receiver, 1000) == AGI_ERR_IO);
    /* Missing authentication policy is a closed failure, never a bypass. */
    agi_udp_transport_set_security(&receiver, NULL, NULL, NULL);
    assert(agi_udp_transport_send(&sender, "node-a.memory", "reasoning",
                                  payload, sizeof(payload), MSG_REQUEST, 94) == AGI_OK);
    assert(agi_udp_transport_poll_kernel(&receiver, 1000) == AGI_ERR_STATE);
    assert(kernel_get_stats()->total_messages == 1);
    agi_udp_transport_stop(&sender);
    agi_udp_transport_stop(&receiver);
    kernel_shutdown();
    port_manager_destroy(get_port_manager());
    return 0;
}

static int run_loopback(void) {
    AgiUdpTransport a, b;
    Capture got = {0};
    const char payload[] = "hello over UDP/IP";
    uint8_t encoded[AGI_WIRE_MAX_DATAGRAM];
    size_t encoded_size = 0;
    AgiWireMessage in, out;
    InterconnectRequirements requirements = { INTERCONNECT_CAP_MESSAGES | INTERCONNECT_CAP_REMOTE, 0u, AGI_WIRE_VERSION, 0, 0 };
    InterconnectSelection selected;
    assert(agi_udp_transport_init(&a) == AGI_OK);
    assert(agi_udp_transport_init(&b) == AGI_OK);
    memset(&in, 0, sizeof(in));
    strcpy(in.source, "node-a.memory"); strcpy(in.target, "node-b.reasoning");
    in.message_type = MSG_REQUEST; in.delivery_class = AGI_DELIVERY_RELIABLE;
    in.correlation_id = 77; in.payload = payload; in.payload_size = sizeof(payload);
    assert(agi_wire_encode(&in, encoded, sizeof(encoded), &encoded_size) == AGI_OK);
    assert(agi_wire_decode(encoded, encoded_size, &out) == AGI_OK);
    assert(out.payload_size == sizeof(payload));
    assert(memcmp(out.payload, payload, sizeof(payload)) == 0);
    encoded[encoded_size - 1] ^= 0x01;
    assert(agi_wire_decode(encoded, encoded_size, &out) == AGI_ERR_IO);
    assert(agi_udp_transport_start(&b, "127.0.0.1", 0) == AGI_OK);
    assert(agi_udp_transport_add_peer(&a, "node-b.reasoning", "127.0.0.1",
                                      agi_udp_transport_bound_port(&b)) == AGI_OK);
    assert(agi_udp_transport_start(&a, "127.0.0.1", 0) == AGI_OK);
    interconnect_reset();
    assert(agi_udp_transport_register_provider(&a, "agi-ethernet-udp-test", 50) == AGI_OK);
    assert(interconnect_send_auto(&requirements, "node-a.memory", "node-b.reasoning",
                                  payload, sizeof(payload), MSG_REQUEST, 77,
                                  &selected) == AGI_OK);
    assert(selected.transport == INTERCONNECT_TRANSPORT_ETHERNET);
    assert(agi_udp_transport_poll(&b, 1000, capture, &got) == AGI_OK);
    assert(got.called == 1 && got.correlation == 77);
    assert(strcmp(got.payload, payload) == 0);
    assert(interconnect_unregister_provider("agi-ethernet-udp-test") == AGI_OK);
    interconnect_reset();
    agi_udp_transport_stop(&a); agi_udp_transport_stop(&b);
    return 0;
}
static int run_receiver(unsigned long port) {
    AgiUdpTransport receiver;
    Capture got = {0};
    agi_status status;
    if (agi_udp_transport_init(&receiver) != AGI_OK ||
        agi_udp_transport_start(&receiver, "127.0.0.1", (uint16_t)port) != AGI_OK)
        return 2;
    printf("READY %u\n", (unsigned)agi_udp_transport_bound_port(&receiver));
    fflush(stdout);
    status = agi_udp_transport_poll(&receiver, 5000, capture, &got);
    agi_udp_transport_stop(&receiver);
    if (status != AGI_OK || got.called != 1 ||
        strcmp(got.payload, "hello over UDP/IP") != 0) return 3;
    puts("RECEIVED");
    return 0;
}
static int run_sender(unsigned long port) {
    AgiUdpTransport sender;
    const char payload[] = "hello over UDP/IP";
    if (port == 0 || port > 65535 ||
        agi_udp_transport_init(&sender) != AGI_OK ||
        agi_udp_transport_add_peer(&sender, "node-b.reasoning", "127.0.0.1",
                                   (uint16_t)port) != AGI_OK ||
        agi_udp_transport_start(&sender, "127.0.0.1", 0) != AGI_OK)
        return 2;
    if (agi_udp_transport_send(&sender, "node-a.memory", "node-b.reasoning",
                               payload, sizeof(payload), MSG_REQUEST, 77) != AGI_OK) {
        agi_udp_transport_stop(&sender);
        return 3;
    }
    agi_udp_transport_stop(&sender);
    return 0;
}
int main(int argc, char **argv) {
    if (argc == 3 && strcmp(argv[1], "--receiver") == 0)
        return run_receiver(strtoul(argv[2], NULL, 10));
    if (argc == 3 && strcmp(argv[1], "--sender") == 0)
        return run_sender(strtoul(argv[2], NULL, 10));
    assert(run_loopback() == 0);
    assert(run_authenticated_dispatch() == 0);
    puts("test_ethernet_udp: OK");
    return 0;
}
