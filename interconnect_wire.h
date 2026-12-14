#ifndef INTERCONNECT_WIRE_H
#define INTERCONNECT_WIRE_H

#include "error.h"
#include "port.h"
#include <stddef.h>
#include <stdint.h>

#define AGI_WIRE_VERSION 1u
#define AGI_WIRE_HEADER_SIZE 104u
#define AGI_WIRE_MAX_DATAGRAM 1200u
#define AGI_WIRE_MAX_PAYLOAD (AGI_WIRE_MAX_DATAGRAM - AGI_WIRE_HEADER_SIZE)
#define AGI_WIRE_ENDPOINT_ID_SIZE 32u

typedef enum {
    AGI_DELIVERY_BEST_EFFORT = 0,
    AGI_DELIVERY_RELIABLE = 1,
    AGI_DELIVERY_ORDERED = 2,
    AGI_DELIVERY_BULK = 3,
    AGI_DELIVERY_CONTROL = 4
} AgiDeliveryClass;

typedef struct {
    uint32_t flags;
    MessageType message_type;
    AgiDeliveryClass delivery_class;
    uint64_t sequence;
    uint64_t correlation_id;
    char source[AGI_WIRE_ENDPOINT_ID_SIZE];
    char target[AGI_WIRE_ENDPOINT_ID_SIZE];
    const void *payload;
    size_t payload_size;
} AgiWireMessage;

/* Encode/decode a portable network-byte-order envelope. The decoder's
 * payload pointer refers into the caller-owned datagram buffer. */
agi_status agi_wire_encode(const AgiWireMessage *message,
                           uint8_t *output, size_t output_capacity,
                           size_t *written);
agi_status agi_wire_decode(const uint8_t *input, size_t input_size,
                           AgiWireMessage *message);
uint32_t agi_wire_crc32(const void *data, size_t size);

#endif
