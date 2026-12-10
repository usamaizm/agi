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
void agi_udp_transport_set_security(AgiUdpTransport *transport,
                                    AgiUdpAuthenticate authenticate,
                                    AgiUdpAuthorize authorize,
                                    void *security_context);
/* Raw UDP is never admitted to module mailboxes. This compatibility entry
 * point always returns AGI_ERR_STATE; use the PQ-secure QUIC provider. */
agi_status agi_udp_transport_poll_kernel(AgiUdpTransport *transport,
                                         long timeout_ms);
agi_status agi_udp_transport_poll(AgiUdpTransport *transport,
                                  long timeout_ms,
                                  AgiUdpMessageHandler handler,
                                  void *handler_context);
agi_status agi_udp_transport_register_provider(AgiUdpTransport *transport,
                                                const char *provider_name,
                                                int priority);

#endif
