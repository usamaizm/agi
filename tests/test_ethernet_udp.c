#include "ethernet_udp.h"
#include "interconnect_wire.h"
#include <assert.h>
#include <stdio.h>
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
int main(void) {
    AgiUdpTransport a, b;
    Capture got = {0};
    const char payload[] = "hello over UDP/IP";
    uint8_t encoded[AGI_WIRE_MAX_DATAGRAM];
    size_t encoded_size = 0;
    AgiWireMessage in, out;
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
    assert(agi_udp_transport_bound_port(&b) != 0);
    assert(agi_udp_transport_add_peer(&a, "node-b.reasoning", "127.0.0.1",
                                      agi_udp_transport_bound_port(&b)) == AGI_OK);
    assert(agi_udp_transport_start(&a, "127.0.0.1", 0) == AGI_OK);
    assert(agi_udp_transport_send(&a, "node-a.memory", "node-b.reasoning",
                                  payload, sizeof(payload), MSG_REQUEST, 77) == AGI_OK);
    assert(agi_udp_transport_poll(&b, 1000, capture, &got) == AGI_OK);
    assert(got.called == 1 && got.correlation == 77);
    assert(strcmp(got.payload, payload) == 0);
    agi_udp_transport_stop(&a); agi_udp_transport_stop(&b);
    puts("test_ethernet_udp: OK");
    return 0;
}
