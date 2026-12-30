#ifndef ETHERNET_UDP_H
#define ETHERNET_UDP_H

#include "error.h"
#include "interconnect.h"
#include "interconnect_wire.h"
#include <stddef.h>
#include <stdint.h>

#define AGI_UDP_MAX_PEERS 16u
#define AGI_UDP_HOST_MAX 64u

typedef struct {
    char endpoint_id[AGI_WIRE_ENDPOINT_ID_SIZE];
    char host[AGI_UDP_HOST_MAX];
    uint16_t port;
    int address_family;
    uint32_t address_length;
    /* Opaque, aligned sockaddr storage resolved once when the transport starts. */
    union { uint64_t alignment; uint8_t bytes[128]; } address;
} AgiUdpPeer;

typedef struct {
    intptr_t socket_handle;
    int address_family;
    int started;
    int network_initialized;
    uint16_t bound_port;
    size_t peer_count;
    AgiUdpPeer peers[AGI_UDP_MAX_PEERS];
} AgiUdpTransport;

typedef void (*AgiUdpMessageHandler)(void *context,
                                     const AgiWireMessage *message);
/* Bind host may be an IPv4/IPv6 literal or hostname; NULL/empty means wildcard. */
agi_status agi_udp_transport_init(AgiUdpTransport *transport);
agi_status agi_udp_transport_add_peer(AgiUdpTransport *transport,
                                      const char *endpoint_id,
                                      const char *host, uint16_t port);
agi_status agi_udp_transport_start(AgiUdpTransport *transport,
                                   const char *bind_host, uint16_t port);
void agi_udp_transport_stop(AgiUdpTransport *transport);
uint16_t agi_udp_transport_bound_port(const AgiUdpTransport *transport);
agi_status agi_udp_transport_send(void *context, const char *source,
                                  const char *target, const void *payload,
                                  size_t payload_size, MessageType message_type,
                                  uint64_t correlation_id);
/* Wait up to timeout_ms (-1 means indefinitely) for one datagram.
 * The handler runs synchronously; its payload pointer is valid only
 * until the handler returns. */
/* Compatibility stub; always returns AGI_ERR_STATE. */
agi_status agi_udp_transport_poll_kernel(AgiUdpTransport *transport,
                                         long timeout_ms);
agi_status agi_udp_transport_poll(AgiUdpTransport *transport,
                                  long timeout_ms,
                                  AgiUdpMessageHandler handler,
                                  void *handler_context);
/* Retained for source compatibility; always returns AGI_ERR_STATE because
 * raw UDP is not an eligible runtime remote provider. */
agi_status agi_udp_transport_register_provider(AgiUdpTransport *transport,
                                                const char *provider_name,
                                                int priority);

/* Measured transport state for production callers (e.g. `agi doctor`).
 * Plain UDP has no authentication, confidentiality, or replay
 * protection, so authenticated/provider_eligible/kernel_ingress_eligible
 * are always 0 for this transport; CRC-32 in the wire envelope is
 * corruption detection only. */
typedef struct {
    int started;
    int authenticated;
    int provider_eligible;
    int kernel_ingress_eligible;
    uint16_t bound_port;
    size_t peer_count;
} AgiUdpTransportStatus;

void agi_udp_transport_status(const AgiUdpTransport *transport,
                              AgiUdpTransportStatus *out);

/* Production auth gate: AGI_OK only for an authenticated transport.
 * Plain UDP always returns AGI_ERR_STATE, so a caller that requires
 * authentication fails closed instead of sending or receiving over an
 * unauthenticated socket. NULL returns AGI_ERR_INVALID. */
agi_status agi_udp_transport_require_authenticated(
    const AgiUdpTransport *transport);

#endif
