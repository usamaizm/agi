#include "ethernet_udp.h"
#include "memory_safety.h"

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
        if (bind(s, it->ai_addr, (agi_socklen_t)it->ai_addrlen) == 0) {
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
    safe_strcpy(message.source, source, sizeof(message.source));
    safe_strcpy(message.target, target, sizeof(message.target));
    message.payload = payload;
    message.payload_size = payload_size;
    if (agi_wire_encode(&message, packet, sizeof(packet), &packet_size) != AGI_OK)
        return AGI_ERR_INVALID;
    sent = (int)sendto(socket_value(t), (const char *)packet,
#ifdef _WIN32
                       (int)packet_size,
#else
                       packet_size,
#endif
                       0,
                       (const struct sockaddr *)peer->address.bytes,
                       (agi_socklen_t)peer->address_length);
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
agi_status agi_udp_transport_poll_kernel(AgiUdpTransport *t,
                                         long timeout_ms) {
    (void)timeout_ms;
    if (!t || !t->started) return AGI_ERR_STATE;
    /* A callback over plaintext UDP is not a secure transport. Keep this
     * legacy symbol fail-closed so raw datagrams cannot reach module mailboxes. */
    return AGI_ERR_STATE;
}

agi_status agi_udp_transport_register_provider(AgiUdpTransport *t,
                                                const char *name,
                                                int priority) {
    (void)name;
    (void)priority;
    /* Plain UDP is a test/prototype transport only. Never advertise it to
     * the runtime provider registry as a remote production capability. */
    (void)t;
    return AGI_ERR_STATE;
}

void agi_udp_transport_status(const AgiUdpTransport *t,
                              AgiUdpTransportStatus *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    if (!t) return;
    out->started = t->started ? 1 : 0;
    /* Plain UDP is never authenticated and never eligible as a
     * runtime provider or kernel ingress route. */
    out->authenticated = 0;
    out->provider_eligible = 0;
    out->kernel_ingress_eligible = 0;
    out->bound_port = agi_udp_transport_bound_port(t);
    out->peer_count = t->peer_count;
}

agi_status agi_udp_transport_require_authenticated(
    const AgiUdpTransport *t) {
    AgiUdpTransportStatus status;
    if (!t) return AGI_ERR_INVALID;
    agi_udp_transport_status(t, &status);
    return status.authenticated ? AGI_OK : AGI_ERR_STATE;
}
