#include "interconnect_wire.h"

#include <string.h>

#define AGI_WIRE_MAGIC UINT32_C(0x4147494d)
#define AGI_WIRE_CRC_OFFSET 100u

static void put16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v;
}
static void put32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v;
}
static void put64(uint8_t *p, uint64_t v) {
    put32(p, (uint32_t)(v >> 32)); put32(p + 4, (uint32_t)v);
}
static uint16_t get16(const uint8_t *p) {
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}
static uint32_t get32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}
static uint64_t get64(const uint8_t *p) {
    return ((uint64_t)get32(p) << 32) | get32(p + 4);
}
static size_t bounded_length(const char *s, size_t limit) {
    size_t n = 0;
    while (n < limit && s[n] != '\0') ++n;
    return n;
}
static uint32_t crc_update(uint32_t crc, const uint8_t *data, size_t size) {
    size_t i;
    for (i = 0; i < size; ++i) {
        unsigned bit;
        crc ^= data[i];
        for (bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ (UINT32_C(0xedb88320) & (uint32_t)-(int32_t)(crc & 1u));
    }
    return crc;
}
uint32_t agi_wire_crc32(const void *data, size_t size) {
    uint32_t crc = UINT32_C(0xffffffff);
    if (!data && size != 0) return 0;
    crc = crc_update(crc, (const uint8_t *)data, size);
    return crc ^ UINT32_C(0xffffffff);
}
static uint32_t envelope_crc(const uint8_t *data, size_t payload_size) {
    static const uint8_t zero[4] = {0, 0, 0, 0};
    uint32_t crc = UINT32_C(0xffffffff);
    crc = crc_update(crc, data, AGI_WIRE_CRC_OFFSET);
    crc = crc_update(crc, zero, sizeof(zero));
    crc = crc_update(crc, data + AGI_WIRE_HEADER_SIZE, payload_size);
    return crc ^ UINT32_C(0xffffffff);
}
agi_status agi_wire_encode(const AgiWireMessage *m, uint8_t *out,
                           size_t capacity, size_t *written) {
    size_t src_len, dst_len, total;
    if (!m || !out || !written || !m->source[0] || !m->target[0] ||
        (m->payload_size && !m->payload) ||
        m->payload_size > AGI_WIRE_MAX_PAYLOAD ||
        m->message_type < MSG_NONE || m->message_type > MSG_OBSERVATION ||
        m->delivery_class > AGI_DELIVERY_CONTROL)
        return AGI_ERR_INVALID;
    src_len = bounded_length(m->source, AGI_WIRE_ENDPOINT_ID_SIZE);
    dst_len = bounded_length(m->target, AGI_WIRE_ENDPOINT_ID_SIZE);
    if (src_len == 0 || dst_len == 0 ||
        src_len >= AGI_WIRE_ENDPOINT_ID_SIZE ||
        dst_len >= AGI_WIRE_ENDPOINT_ID_SIZE)
        return AGI_ERR_INVALID;
    total = AGI_WIRE_HEADER_SIZE + m->payload_size;
    if (capacity < total) return AGI_ERR_FULL;
    memset(out, 0, AGI_WIRE_HEADER_SIZE);
    put32(out, AGI_WIRE_MAGIC);
    put16(out + 4, AGI_WIRE_VERSION);
    put16(out + 6, AGI_WIRE_HEADER_SIZE);
    put32(out + 8, m->flags);
    put32(out + 12, (uint32_t)m->payload_size);
    put16(out + 16, (uint16_t)m->message_type);
    put16(out + 18, (uint16_t)m->delivery_class);
    put64(out + 20, m->sequence);
    put64(out + 28, m->correlation_id);
    memcpy(out + 36, m->source, src_len);
    memcpy(out + 68, m->target, dst_len);
    if (m->payload_size) memcpy(out + AGI_WIRE_HEADER_SIZE, m->payload, m->payload_size);
    put32(out + AGI_WIRE_CRC_OFFSET, envelope_crc(out, m->payload_size));
    *written = total;
    return AGI_OK;
}
agi_status agi_wire_decode(const uint8_t *in, size_t size, AgiWireMessage *m) {
    uint32_t payload_size;
    uint16_t type, delivery;
    if (!in || !m || size < AGI_WIRE_HEADER_SIZE) return AGI_ERR_INVALID;
    if (get32(in) != AGI_WIRE_MAGIC || get16(in + 4) != AGI_WIRE_VERSION ||
        get16(in + 6) != AGI_WIRE_HEADER_SIZE) return AGI_ERR_IO;
    payload_size = get32(in + 12);
    if (payload_size > AGI_WIRE_MAX_PAYLOAD ||
        size != AGI_WIRE_HEADER_SIZE + (size_t)payload_size) return AGI_ERR_INVALID;
    type = get16(in + 16);
    delivery = get16(in + 18);
    if (type > MSG_OBSERVATION || delivery > AGI_DELIVERY_CONTROL)
        return AGI_ERR_INVALID;
    if (get32(in + AGI_WIRE_CRC_OFFSET) != envelope_crc(in, payload_size))
        return AGI_ERR_IO;
    if (!memchr(in + 36, 0, AGI_WIRE_ENDPOINT_ID_SIZE) ||
        !memchr(in + 68, 0, AGI_WIRE_ENDPOINT_ID_SIZE) ||
        in[36] == 0 || in[68] == 0) return AGI_ERR_INVALID;
    memset(m, 0, sizeof(*m));
    m->flags = get32(in + 8);
    m->payload_size = payload_size;
    m->message_type = (MessageType)type;
    m->delivery_class = (AgiDeliveryClass)delivery;
    m->sequence = get64(in + 20);
    m->correlation_id = get64(in + 28);
    memcpy(m->source, in + 36, AGI_WIRE_ENDPOINT_ID_SIZE);
    memcpy(m->target, in + 68, AGI_WIRE_ENDPOINT_ID_SIZE);
    m->payload = in + AGI_WIRE_HEADER_SIZE;
    return AGI_OK;
}
