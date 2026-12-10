#include "ethernet_udp.h"
#include "kernel.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef int agi_socklen_t;
typedef SOCKET agi_socket_t;
#define AGI_INVALID_SOCKET INVALID_SOCKET
#define agi_close_socket closesocket
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <netdb.h>
#include <unistd.h>
#include <errno.h>
typedef socklen_t agi_socklen_t;
typedef int agi_socket_t;
#define AGI_INVALID_SOCKET (-1)
#define agi_close_socket close
#endif

static int resolve_peer(AgiUdpTransport *t, AgiUdpPeer *peer) {
    struct addrinfo hints, *addresses = NULL, *it;
    char service[8];
    int rc, resolved = 0;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = t->address_family;
    hints.ai_socktype = SOCK_DGRAM;
    hints.ai_protocol = IPPROTO_UDP;
    (void)snprintf(service, sizeof(service), "%u", (unsigned)peer->port);
    rc = getaddrinfo(peer->host, service, &hints, &addresses);
    if (rc != 0) return 0;
    for (it = addresses; it; it = it->ai_next) {
        if ((size_t)it->ai_addrlen > sizeof(peer->address.bytes)) continue;
        memcpy(peer->address.bytes, it->ai_addr, (size_t)it->ai_addrlen);
        peer->address_length = (uint32_t)it->ai_addrlen;
        peer->address_family = it->ai_family;
        resolved = 1;
        break;
    }
    freeaddrinfo(addresses);
    return resolved;
}
static agi_socket_t socket_value(const AgiUdpTransport *t) {
    return (agi_socket_t)t->socket_handle;
}
agi_status agi_udp_transport_init(AgiUdpTransport *t) {
    if (!t) return AGI_ERR_INVALID;
    memset(t, 0, sizeof(*t));
    t->socket_handle = (intptr_t)AGI_INVALID_SOCKET;
    return AGI_OK;
}
agi_status agi_udp_transport_add_peer(AgiUdpTransport *t, const char *id,
                                       const char *host, uint16_t port) {
    size_t i, idn, hn;
    if (!t || !id || !id[0] || !host || !host[0] || !port ||
        t->started) return AGI_ERR_INVALID;
    idn = strlen(id); hn = strlen(host);
    if (idn >= AGI_WIRE_ENDPOINT_ID_SIZE || hn >= AGI_UDP_HOST_MAX)
        return AGI_ERR_INVALID;
    for (i = 0; i < t->peer_count; ++i)
        if (strcmp(t->peers[i].endpoint_id, id) == 0) return AGI_ERR_STATE;
    if (t->peer_count >= AGI_UDP_MAX_PEERS) return AGI_ERR_FULL;
    memcpy(t->peers[t->peer_count].endpoint_id, id, idn + 1);
    memcpy(t->peers[t->peer_count].host, host, hn + 1);
    t->peers[t->peer_count].port = port;
    ++t->peer_count;
    return AGI_OK;
}
agi_status agi_udp_transport_start(AgiUdpTransport *t,
                                   const char *bind_host, uint16_t port) {
    struct addrinfo hints, *addresses = NULL, *it;
    char service[8];
    int rc;
    if (!t || t->started) return AGI_ERR_INVALID;
#ifdef _WIN32
    {
        WSADATA data;
        if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return AGI_ERR_IO;
        t->network_initialized = 1;
    }
#endif
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_DGRAM;
    hints.ai_protocol = IPPROTO_UDP;
    hints.ai_flags = AI_PASSIVE;
    (void)snprintf(service, sizeof(service), "%u", (unsigned)port);
    rc = getaddrinfo((bind_host && bind_host[0]) ? bind_host : NULL,
                     service, &hints, &addresses);
    if (rc != 0) goto fail;
    for (it = addresses; it; it = it->ai_next) {
        agi_socket_t s = socket(it->ai_family, it->ai_socktype, it->ai_protocol);
        if (s == AGI_INVALID_SOCKET) continue;
        if (it->ai_family == AF_INET6) {
            int off = 0;
            (void)setsockopt(s, IPPROTO_IPV6, IPV6_V6ONLY,
#ifdef _WIN32
                             (const char *)&off,
#else
                             &off,
#endif
                             (int)sizeof(off));
        }
        if (bind(s, it->ai_addr, (int)it->ai_addrlen) == 0) {
            struct sockaddr_storage local;
            agi_socklen_t local_len = (agi_socklen_t)sizeof(local);
            if (getsockname(s, (struct sockaddr *)&local, &local_len) == 0) {
                t->bound_port = local.ss_family == AF_INET
                    ? ntohs(((struct sockaddr_in *)&local)->sin_port)
                    : ntohs(((struct sockaddr_in6 *)&local)->sin6_port);
            }
            t->socket_handle = (intptr_t)s;
            t->address_family = it->ai_family;
            t->started = 1;
            break;
        }
        agi_close_socket(s);
    }
    freeaddrinfo(addresses);
    addresses = NULL;
    if (!t->started) goto fail;
    { size_t i; for (i = 0; i < t->peer_count; ++i) {
        if (!resolve_peer(t, &t->peers[i])) { agi_udp_transport_stop(t); return AGI_ERR_NOT_FOUND; }
    } }
    return AGI_OK;
fail:
    if (addresses) freeaddrinfo(addresses);
#ifdef _WIN32
    if (t->network_initialized) { WSACleanup(); t->network_initialized = 0; }
#endif
    return AGI_ERR_IO;
}
void agi_udp_transport_stop(AgiUdpTransport *t) {
    if (!t) return;
    if (t->started) agi_close_socket(socket_value(t));
    t->socket_handle = (intptr_t)AGI_INVALID_SOCKET;
    t->started = 0;
    t->bound_port = 0;
#ifdef _WIN32
    if (t->network_initialized) { WSACleanup(); t->network_initialized = 0; }
#endif
}
uint16_t agi_udp_transport_bound_port(const AgiUdpTransport *t) {
    return t && t->started ? t->bound_port : 0;
}
agi_status agi_udp_transport_send(void *context, const char *source,
                                  const char *target, const void *payload,
                                  size_t payload_size, MessageType type,
                                  uint64_t correlation_id) {
    AgiUdpTransport *t = (AgiUdpTransport *)context;
    AgiUdpPeer *peer;
    AgiWireMessage message;
    uint8_t packet[AGI_WIRE_MAX_DATAGRAM];
    size_t packet_size, i;
    int sent;
    if (!t || !t->started || !source || !target ||
        (payload_size && !payload) || payload_size > AGI_WIRE_MAX_PAYLOAD)
        return AGI_ERR_INVALID;
    for (i = 0; i < t->peer_count; ++i)
        if (strcmp(t->peers[i].endpoint_id, target) == 0) break;
    if (i == t->peer_count) return AGI_ERR_NOT_FOUND;
    peer = &t->peers[i];
    if (peer->address_length == 0) return AGI_ERR_STATE;
    memset(&message, 0, sizeof(message));
    message.message_type = type;
    message.delivery_class = AGI_DELIVERY_BEST_EFFORT;
    message.correlation_id = correlation_id;
    if (strlen(source) >= sizeof(message.source) ||
        strlen(target) >= sizeof(message.target)) return AGI_ERR_INVALID;
    strcpy(message.source, source);
    strcpy(message.target, target);
    message.payload = payload;
    message.payload_size = payload_size;
    if (agi_wire_encode(&message, packet, sizeof(packet), &packet_size) != AGI_OK)
        return AGI_ERR_INVALID;
    sent = (int)sendto(socket_value(t), (const char *)packet,
                       (int)packet_size, 0,
                       (const struct sockaddr *)peer->address.bytes,
                       (int)peer->address_length);
    return sent == (int)packet_size ? AGI_OK : AGI_ERR_IO;
}
agi_status agi_udp_transport_poll(AgiUdpTransport *t, long timeout_ms,
                                  AgiUdpMessageHandler handler, void *ctx) {
    fd_set readfds;
    struct timeval timeout, *timeout_ptr = NULL;
    uint8_t packet[AGI_WIRE_MAX_DATAGRAM];
    int ready, received;
    AgiWireMessage message;
    if (!t || !t->started || !handler || timeout_ms < -1)
        return AGI_ERR_INVALID;
    FD_ZERO(&readfds);
    FD_SET(socket_value(t), &readfds);
    if (timeout_ms >= 0) {
        timeout.tv_sec = (long)(timeout_ms / 1000);
        timeout.tv_usec = (long)((timeout_ms % 1000) * 1000);
        timeout_ptr = &timeout;
    }
#ifdef _WIN32
    ready = select(0, &readfds, NULL, NULL, timeout_ptr);
#else
    ready = select((int)socket_value(t) + 1, &readfds, NULL, NULL, timeout_ptr);
#endif
    if (ready == 0) return AGI_ERR_NOT_FOUND;
    if (ready < 0) return AGI_ERR_IO;
    received = (int)recvfrom(socket_value(t), (char *)packet,
                             (int)sizeof(packet), 0, NULL, NULL);
    if (received <= 0) return AGI_ERR_IO;
    if (agi_wire_decode(packet, (size_t)received, &message) != AGI_OK)
        return AGI_ERR_IO;
    handler(ctx, &message);
    return AGI_OK;
}
void agi_udp_transport_set_security(AgiUdpTransport *t,
                                    AgiUdpAuthenticate authenticate,
                                    AgiUdpAuthorize authorize,
                                    void *security_context) {
    if (!t) return;
    t->authenticate = authenticate;
    t->authorize = authorize;
    t->security_context = security_context;
}

typedef struct {
    AgiUdpTransport *transport;
    agi_status status;
} AgiUdpKernelDispatch;

static void dispatch_authenticated_to_kernel(void *opaque,
                                              const AgiWireMessage *message) {
    AgiUdpKernelDispatch *dispatch = (AgiUdpKernelDispatch *)opaque;
    AgiUdpTransport *t = dispatch->transport;
    char principal[64];
    if (!t->authenticate || !t->authorize) {
        dispatch->status = AGI_ERR_STATE;
        return;
    }
    memset(principal, 0, sizeof(principal));
    if (t->authenticate(t->security_context, message,
                        principal, sizeof(principal)) != 1 ||
        principal[0] == '\0' ||
        !memchr(principal, '\0', sizeof(principal))) {
        dispatch->status = AGI_ERR_IO;
        return;
    }
    if (t->authorize(t->security_context, principal, message->source,
                     message->target, message->message_type) != 1) {
        dispatch->status = AGI_ERR_INVALID;
        return;
    }
    if (message->payload_size > MAX_MESSAGE_SIZE) {
        dispatch->status = AGI_ERR_FULL;
        return;
    }
    if (kernel_send_remote_typed(message->source, principal, message->target,
                                 message->payload, message->payload_size,
                                 message->message_type,
                                 (uintptr_t)message->correlation_id) != 0) {
        dispatch->status = AGI_ERR_NOT_FOUND;
        return;
    }
    dispatch->status = AGI_OK;
}

agi_status agi_udp_transport_poll_kernel(AgiUdpTransport *t,
                                         long timeout_ms) {
    AgiUdpKernelDispatch dispatch;
    agi_status status;
    if (!t || !t->started) return AGI_ERR_STATE;
    if (!t->authenticate || !t->authorize) return AGI_ERR_STATE;
    dispatch.transport = t;
    dispatch.status = AGI_ERR_IO;
    status = agi_udp_transport_poll(t, timeout_ms,
                                    dispatch_authenticated_to_kernel,
                                    &dispatch);
    return status == AGI_OK ? dispatch.status : status;
}

agi_status agi_udp_transport_register_provider(AgiUdpTransport *t,
                                                const char *name,
                                                int priority) {
    InterconnectCapabilities caps;
    agi_status status;
    if (!t || !t->started || !name) return AGI_ERR_STATE;
    memset(&caps, 0, sizeof(caps));
    caps.flags = INTERCONNECT_CAP_MESSAGES | INTERCONNECT_CAP_REMOTE;
    caps.protocol_revision = AGI_WIRE_VERSION;
    caps.max_payload_bytes = AGI_WIRE_MAX_PAYLOAD;
    status = interconnect_register_provider(name, INTERCONNECT_TRANSPORT_ETHERNET,
                                             priority, caps,
                                             agi_udp_transport_send, t);
    return status;
}
