#ifndef AGI_PQC_QUIC_TRANSPORT_H
#define AGI_PQC_QUIC_TRANSPORT_H

#include "interconnect_wire.h"
#include "pqc_identity_policy.h"
#include <openssl/ssl.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct AgiPqcQuicListener AgiPqcQuicListener;

/* POSIX transport slice. OpenSSL owns the UDP socket after SSL_set_fd().
 * Windows remains fail-closed until its socket lifecycle has its own CI. */
AgiPqcQuicListener *agi_pqc_quic_listener_open(SSL_CTX *server_ctx,
                                                const char *bind_host,
                                                const char *service);
SSL *agi_pqc_quic_listener_accept(AgiPqcQuicListener *listener);
/* Stop admitting new connections while allowing accepted sessions to drain.
 * Existing connections retain listener quota state until they are closed. */
int agi_pqc_quic_listener_begin_drain(AgiPqcQuicListener *listener);
int agi_pqc_quic_listener_is_draining(AgiPqcQuicListener *listener);
/* Bounds listener wait and each accepted peer's handshake. Defaults to 5000 ms;
 * valid values are 1..60000 ms. */
/* Bounds the wait for a new QUIC Initial (default 5000 ms). */
int agi_pqc_quic_listener_set_accept_timeout(
    AgiPqcQuicListener *listener, unsigned int timeout_ms);
/* Bounds TLS-over-QUIC authentication after a peer Initial is accepted
 * (default 5000 ms). */
int agi_pqc_quic_listener_set_handshake_timeout(
    AgiPqcQuicListener *listener, unsigned int timeout_ms);
void agi_pqc_quic_listener_close(AgiPqcQuicListener *listener);
/* Listener-wide concurrent authenticated connection quota. Default is 64;
 * configured limits are bounded to 1..1024. */
int agi_pqc_quic_listener_set_connection_limit(AgiPqcQuicListener *listener,
                                               unsigned int maximum);
unsigned int agi_pqc_quic_listener_active_connections(
    AgiPqcQuicListener *listener);
/* Per-tenant concurrent authenticated connection quota. A tenant's first
 * use receives the conservative default limit of 16; explicit limits are
 * bounded to 1..1024. Unknown tenants fail closed when the bounded table is
 * full. */
int agi_pqc_quic_listener_set_tenant_connection_limit(
    AgiPqcQuicListener *listener, const char *tenant_id,
    unsigned int maximum);
unsigned int agi_pqc_quic_listener_active_tenant_connections(
    AgiPqcQuicListener *listener, const char *tenant_id);
/* Optional aggregate ingress+egress byte token bucket per tenant. A zero
 * rate with zero burst disables limiting; otherwise rate is 1..1 GiB/s and
 * burst is 1..16 MiB. Consumption waits only within each stream I/O deadline. */
int agi_pqc_quic_listener_set_tenant_byte_rate_limit(
    AgiPqcQuicListener *listener, const char *tenant_id,
    uint64_t bytes_per_second, uint64_t burst_bytes);

SSL *agi_pqc_quic_client_connect(SSL_CTX *client_ctx,
                                  const char *host,
                                  const char *service,
                                  const char *peer_dns_name);
SSL *agi_pqc_quic_client_connect_with_timeout(
    SSL_CTX *client_ctx, const char *host, const char *service,
    const char *peer_dns_name, unsigned int timeout_ms);
void agi_pqc_quic_connection_close(SSL *connection);
/* Extract the peer identity only after the strict PQC handshake/profile
 * verifier succeeds. The returned claims are still subject to message policy. */
int agi_pqc_quic_connection_identity(SSL *connection,
                                     AgiPqcPeerIdentity *identity);
/* Per-connection concurrent bidirectional stream quota. Default is 8;
 * callers may lower or raise it up to 64 before opening additional streams. */
int agi_pqc_quic_connection_set_stream_limit(SSL *connection,
                                              unsigned int maximum);
unsigned int agi_pqc_quic_connection_active_streams(SSL *connection);
/* Absolute deadline for each stream accept/send/receive operation. Defaults
 * to 5000 ms; valid configured range is 1..60000 ms. */
int agi_pqc_quic_connection_set_io_timeout(SSL *connection,
                                            unsigned int timeout_ms);

/* Each message occupies one bidirectional QUIC stream. The stream carries a
 * 32-bit network-order envelope length followed by the AGI wire envelope.
 * QUIC supplies reliable ordered delivery and authenticated encryption. */
SSL *agi_pqc_quic_stream_open(SSL *connection);
SSL *agi_pqc_quic_stream_accept(SSL *connection);
agi_status agi_pqc_quic_stream_send(SSL *stream,
                                    const AgiWireMessage *message);
agi_status agi_pqc_quic_stream_receive(SSL *stream,
                                       AgiWireMessage *message,
                                       void *payload_buffer,
                                       size_t payload_capacity);
void agi_pqc_quic_stream_close(SSL *stream);

#ifdef __cplusplus
}
#endif
#endif
