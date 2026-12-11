#include "pqc_quic_tls.h"
#include "pqc_quic_transport.h"

#include <openssl/x509_vfy.h>

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static int g_seen_revoked_certificate;

static int capture_verify_error(int preverify_ok, X509_STORE_CTX *store) {
    if (X509_STORE_CTX_get_error(store) == X509_V_ERR_CERT_REVOKED)
        g_seen_revoked_certificate = 1;
    return preverify_ok;
}

static SSL_CTX *load_context(int server, const char *chain,
                             const char *key, const char *trust,
                             const char *crl) {
    SSL_CTX *ctx = agi_pqc_quic_tls_context_new(server);
    assert(ctx != NULL);
    assert(agi_pqc_quic_tls_load_identity_with_crl(ctx, chain, key, trust, crl) == 1);
    return ctx;
}

static void send_replay_ack(SSL *stream, uint64_t sequence,
                             uint64_t correlation_id) {
    static const char rejected[] = "rejected";
    AgiWireMessage acknowledgement;
    memset(&acknowledgement, 0, sizeof(acknowledgement));
    acknowledgement.message_type = MSG_RESPONSE;
    acknowledgement.delivery_class = AGI_DELIVERY_RELIABLE;
    acknowledgement.sequence = sequence;
    acknowledgement.correlation_id = correlation_id;
    strcpy(acknowledgement.source, "node.server.core");
    strcpy(acknowledgement.target, "node.client.memory");
    acknowledgement.payload = rejected;
    acknowledgement.payload_size = sizeof(rejected) - 1;
    assert(agi_pqc_quic_stream_send(stream, &acknowledgement) == AGI_OK);
}

static void receive_replay_ack(SSL *stream, AgiWireMessage *response,
                               unsigned char *payload, size_t capacity) {
    static const char rejected[] = "rejected";
    assert(agi_pqc_quic_stream_receive(stream, response, payload,
                                       capacity) == AGI_OK);
    assert(response->message_type == MSG_RESPONSE);
    assert(response->payload_size == sizeof(rejected) - 1);
    assert(memcmp(payload, rejected, sizeof(rejected) - 1) == 0);
}

static int run_server(const char *port, const char *chain,
                      const char *key, const char *trust, const char *crl) {
    SSL_CTX *ctx = load_context(1, chain, key, trust, crl);
    AgiPqcQuicListener *listener =
        agi_pqc_quic_listener_open(ctx, "127.0.0.1", port);
    SSL *connection, *stream;
    AgiWireMessage request, response;
    AgiPqcPeerIdentity peer_identity;
    const char *local_endpoints[] = { "node.server.core" };
    unsigned char payload[128];
    static const char pong[] = "pong";
    assert(listener != NULL);
    assert(agi_pqc_quic_listener_active_connections(listener) == 0);
    assert(agi_pqc_quic_listener_set_connection_limit(listener, 1) == 1);
    assert(agi_pqc_quic_listener_set_connection_limit(listener, 0) == 0);
    assert(agi_pqc_quic_listener_set_connection_limit(listener, 1025) == 0);
    assert(agi_pqc_quic_listener_set_tenant_connection_limit(
        listener, "tenant.alpha", 1) == 1);
    assert(agi_pqc_quic_listener_set_tenant_connection_limit(
        listener, "tenant.alpha", 0) == 0);
    assert(agi_pqc_quic_listener_set_tenant_connection_limit(
        listener, "tenant.alpha", 1025) == 0);
    connection = agi_pqc_quic_listener_accept(listener);
    assert(connection != NULL);
    assert(agi_pqc_quic_listener_active_connections(listener) == 1);
    assert(agi_pqc_quic_connection_identity(connection, &peer_identity) == 1);
    assert(strcmp(peer_identity.node_id, "node.client") == 0);
    assert(agi_pqc_quic_listener_active_tenant_connections(
        listener, "tenant.alpha") == 1);
    assert(agi_pqc_quic_listener_active_tenant_connections(
        listener, "tenant.unknown") == 0);
    assert(agi_pqc_quic_connection_set_stream_limit(connection, 1) == 1);
    assert(agi_pqc_quic_connection_set_io_timeout(connection, 500) == 1);
    assert(agi_pqc_quic_connection_set_io_timeout(connection, 0) == 0);
    assert(agi_pqc_quic_connection_set_io_timeout(connection, 60001) == 0);
    assert(agi_pqc_quic_listener_set_tenant_byte_rate_limit(
        listener, "tenant.alpha", 1000, 120) == 1);
    assert(agi_pqc_quic_listener_set_tenant_byte_rate_limit(
        listener, "tenant.alpha", 0, 1) == 0);
    assert(agi_pqc_quic_listener_set_tenant_byte_rate_limit(
        listener, "tenant.alpha", 1000, 16777217) == 0);
    stream = agi_pqc_quic_stream_accept(connection);
    assert(stream != NULL);
    assert(agi_pqc_quic_connection_active_streams(connection) == 1);
    assert(agi_pqc_quic_stream_receive(stream, &request, payload,
                                       sizeof(payload)) == AGI_OK);
    assert(request.message_type == MSG_REQUEST);
    assert(strcmp(request.source, "node.client.memory") == 0);
    assert(strcmp(request.target, "node.server.core") == 0);
    assert(request.payload_size == 4);
    assert(memcmp(payload, "ping", 4) == 0);
    assert(agi_pqc_identity_authorize_message_ex(
        &peer_identity, &request, local_endpoints, 1,
        AGI_PQC_MESSAGE_TYPE_BIT(MSG_REQUEST),
        "tenant.alpha", "message.invoke") == 1);

    memset(&response, 0, sizeof(response));
    response.message_type = MSG_RESPONSE;
    response.delivery_class = AGI_DELIVERY_RELIABLE;
    response.sequence = request.sequence;
    response.correlation_id = request.correlation_id;
    strcpy(response.source, "node.server.core");
    strcpy(response.target, "node.client.memory");
    response.payload = pong;
    response.payload_size = sizeof(pong) - 1;
    assert(agi_pqc_quic_stream_send(stream, &response) == AGI_OK);
    /* The preceding exchange already verifies rate backpressure. Reset the
     * bucket so subsequent replay assertions isolate sequence handling. */
    assert(agi_pqc_quic_listener_set_tenant_byte_rate_limit(
        listener, "tenant.alpha", 1073741824ULL, 1200) == 1);

    agi_pqc_quic_stream_close(stream);
    assert(agi_pqc_quic_connection_active_streams(connection) == 0);
    /* Exact duplicate sequence+content is a replay; sequence reuse with
     * changed content is a conflict. Both must be rejected before dispatch. */
    stream = agi_pqc_quic_stream_accept(connection);
    assert(stream != NULL);
    {
        agi_status replay_status = agi_pqc_quic_stream_receive(
            stream, &request, payload, sizeof(payload));
        if (replay_status != AGI_ERR_STATE)
            fprintf(stderr, "duplicate replay status: %s (%d)\\n",
                    agi_status_str(replay_status), (int)replay_status);
        assert(replay_status == AGI_ERR_STATE);
    }
    send_replay_ack(stream, request.sequence, request.correlation_id);
    agi_pqc_quic_stream_close(stream);
    stream = agi_pqc_quic_stream_accept(connection);
    assert(stream != NULL);
    assert(agi_pqc_quic_stream_receive(stream, &request, payload,
                                       sizeof(payload)) == AGI_ERR_INVALID);
    send_replay_ack(stream, 41, 9001);
    agi_pqc_quic_stream_close(stream);
    stream = agi_pqc_quic_stream_accept(connection);
    assert(stream != NULL);
    assert(agi_pqc_quic_stream_receive(stream, &request, payload,
                                       sizeof(payload)) == AGI_ERR_INVALID);
    send_replay_ack(stream, 0, 9001);
    agi_pqc_quic_stream_close(stream);
    /* A peer-created stream with an incomplete frame must time out on the
     * absolute stream receive deadline instead of blocking indefinitely. */
    stream = agi_pqc_quic_stream_accept(connection);
    assert(stream != NULL);
    assert(agi_pqc_quic_stream_receive(stream, &request, payload,
                                       sizeof(payload)) == AGI_ERR_IO);
    agi_pqc_quic_stream_close(stream);
    assert(agi_pqc_quic_listener_begin_drain(listener) == 1);
    assert(agi_pqc_quic_listener_is_draining(listener) == 1);
    assert(agi_pqc_quic_listener_accept(listener) == NULL);
    /* Draining stops new admissions but keeps accepted sessions accounted
     * for until their owners close them. */
    assert(agi_pqc_quic_listener_active_connections(listener) == 1);
    agi_pqc_quic_connection_close(connection);
    assert(agi_pqc_quic_listener_active_connections(listener) == 0);
    assert(agi_pqc_quic_listener_active_tenant_connections(
        listener, "tenant.alpha") == 0);
    agi_pqc_quic_listener_close(listener);
    SSL_CTX_free(ctx);
    return 0;
}

static int run_client(const char *port, const char *chain,
                      const char *key, const char *trust, const char *crl) {
    SSL_CTX *ctx = load_context(0, chain, key, trust, crl);
    SSL *connection = agi_pqc_quic_client_connect(
        ctx, "127.0.0.1", port, "agi-server.test");
    SSL *stream;
    AgiWireMessage request, response;
    AgiPqcPeerIdentity peer_identity;
    const char *local_endpoints[] = { "node.client.memory" };
    unsigned char payload[128];
    static const char ping[] = "ping";
    assert(connection != NULL);
    assert(agi_pqc_quic_connection_identity(connection, &peer_identity) == 1);
    assert(strcmp(peer_identity.node_id, "node.server") == 0);
    assert(agi_pqc_quic_connection_set_stream_limit(connection, 1) == 1);
    stream = agi_pqc_quic_stream_open(connection);
    assert(stream != NULL);
    assert(agi_pqc_quic_connection_active_streams(connection) == 1);
    assert(agi_pqc_quic_stream_open(connection) == NULL);

    memset(&request, 0, sizeof(request));
    request.message_type = MSG_REQUEST;
    request.delivery_class = AGI_DELIVERY_RELIABLE;
    request.sequence = 41;
    request.correlation_id = 9001;
    strcpy(request.source, "node.client.memory");
    strcpy(request.target, "node.server.core");
    request.payload = ping;
    request.payload_size = sizeof(ping) - 1;
    assert(agi_pqc_quic_stream_send(stream, &request) == AGI_OK);
    {
        struct timespec started, finished;
        long elapsed_ms;
        assert(clock_gettime(CLOCK_MONOTONIC, &started) == 0);
        assert(agi_pqc_quic_stream_receive(stream, &response, payload,
                                           sizeof(payload)) == AGI_OK);
        assert(clock_gettime(CLOCK_MONOTONIC, &finished) == 0);
        elapsed_ms = (long)(finished.tv_sec - started.tv_sec) * 1000L +
                     (finished.tv_nsec - started.tv_nsec) / 1000000L;
        assert(elapsed_ms >= 50 && elapsed_ms < 500);
    }
    assert(response.message_type == MSG_RESPONSE);
    assert(response.sequence == request.sequence);
    assert(response.correlation_id == request.correlation_id);
    assert(strcmp(response.source, "node.server.core") == 0);
    assert(strcmp(response.target, "node.client.memory") == 0);
    assert(response.payload_size == 4);
    assert(memcmp(payload, "pong", 4) == 0);
    assert(agi_pqc_identity_authorize_message_ex(
        &peer_identity, &response, local_endpoints, 1,
        AGI_PQC_MESSAGE_TYPE_BIT(MSG_RESPONSE),
        "tenant.alpha", "message.reply") == 1);

    agi_pqc_quic_stream_close(stream);
    assert(agi_pqc_quic_connection_active_streams(connection) == 0);
    stream = agi_pqc_quic_stream_open(connection);
    assert(stream != NULL);
    assert(agi_pqc_quic_stream_send(stream, &request) == AGI_OK);
    receive_replay_ack(stream, &response, payload, sizeof(payload));
    agi_pqc_quic_stream_close(stream);
    {
        AgiWireMessage conflicting = request;
        static const char altered[] = "evil";
        conflicting.payload = altered;
        conflicting.payload_size = sizeof(altered) - 1;
        stream = agi_pqc_quic_stream_open(connection);
        assert(stream != NULL);
        assert(agi_pqc_quic_stream_send(stream, &conflicting) == AGI_OK);
        receive_replay_ack(stream, &response, payload, sizeof(payload));
        agi_pqc_quic_stream_close(stream);
    }
    {
        AgiWireMessage missing_sequence = request;
        missing_sequence.sequence = 0;
        stream = agi_pqc_quic_stream_open(connection);
        assert(stream != NULL);
        assert(agi_pqc_quic_stream_send(stream, &missing_sequence) == AGI_OK);
        receive_replay_ack(stream, &response, payload, sizeof(payload));
        agi_pqc_quic_stream_close(stream);
    }
    /* Send an incomplete frame prefix so the server accepts the stream but
     * remains blocked waiting for the rest of the length header. */
    stream = agi_pqc_quic_stream_open(connection);
    assert(stream != NULL);
    assert(SSL_set_blocking_mode(stream, 1) == 1);
    { size_t written = 0; assert(SSL_write_ex(stream, "x", 1, &written) == 1);
      assert(written == 1); }
    { struct timespec pause = {0, 300000000L}; nanosleep(&pause, NULL); }
    agi_pqc_quic_stream_close(stream);
    assert(agi_pqc_quic_connection_set_stream_limit(connection, 65) == 0);
    agi_pqc_quic_connection_close(connection);
    SSL_CTX_free(ctx);
    return 0;
}

static int run_reject_server(const char *port, const char *chain,
                             const char *key, const char *trust,
                             const char *crl, int expect_revoked) {
    SSL_CTX *ctx = load_context(1, chain, key, trust, crl);
    if (expect_revoked) {
        g_seen_revoked_certificate = 0;
        SSL_CTX_set_verify(ctx, SSL_CTX_get_verify_mode(ctx),
                           capture_verify_error);
    }
    AgiPqcQuicListener *listener =
        agi_pqc_quic_listener_open(ctx, "127.0.0.1", port);
    SSL *connection;
    assert(listener != NULL);
    connection = agi_pqc_quic_listener_accept(listener);
    if (connection != NULL) {
        agi_pqc_quic_connection_close(connection);
        agi_pqc_quic_listener_close(listener);
        SSL_CTX_free(ctx);
        return 1;
    }
    if (expect_revoked)
        assert(g_seen_revoked_certificate == 1);
    agi_pqc_quic_listener_close(listener);
    SSL_CTX_free(ctx);
    return 0;
}

static int run_revoked_client(const char *port, const char *chain,
                              const char *key, const char *trust,
                              const char *crl) {
    SSL_CTX *ctx = load_context(0, chain, key, trust, crl);
    SSL *connection = agi_pqc_quic_client_connect(
        ctx, "127.0.0.1", port, "agi-server.test");
    /* The server's certificate-verification result is authoritative: a
     * TLS 1.3 client may return before the peer's rejection alert arrives. */
    if (connection != NULL)
        agi_pqc_quic_connection_close(connection);
    SSL_CTX_free(ctx);
    return 0;
}

static int run_classical_signature_client(const char *port,
                                           const char *chain,
                                           const char *key,
                                           const char *trust,
                                           const char *crl) {
    SSL_CTX *ctx = agi_pqc_quic_tls_context_new(0);
    SSL *connection;
    assert(ctx != NULL);
    /* Keep hybrid KEX, but deliberately present an RSA client identity.
     * The strict server requests ML-DSA-65 client authentication only. */
    assert(SSL_CTX_use_certificate_chain_file(ctx, chain) == 1);
    assert(SSL_CTX_use_PrivateKey_file(ctx, key, SSL_FILETYPE_PEM) == 1);
    assert(SSL_CTX_check_private_key(ctx) == 1);
    assert(SSL_CTX_load_verify_locations(ctx, trust, NULL) == 1);
    assert(agi_pqc_quic_tls_set_crl_policy(ctx, crl) == 1);
    connection = agi_pqc_quic_client_connect(
        ctx, "127.0.0.1", port, "agi-server.test");
    /* A TLS 1.3 client can finish its side of the handshake before the
     * server processes the client Certificate message/alert. The server
     * process is the authority for this negative case; it must reject. */
    if (connection != NULL)
        agi_pqc_quic_connection_close(connection);
    SSL_CTX_free(ctx);
    return 0;
}

static int run_classical_client(const char *port, const char *chain,
                                const char *key, const char *trust,
                                const char *crl) {
    SSL_CTX *ctx = agi_pqc_quic_tls_context_new(0);
    SSL *connection;
    assert(ctx != NULL);
    /* Deliberately remove ML-KEM from the offered key shares. The strict
     * server must reject this classical-only offer instead of downgrading. */
    assert(SSL_CTX_set1_groups_list(ctx, "X25519") == 1);
    assert(agi_pqc_quic_tls_load_identity_with_crl(ctx, chain, key, trust, crl) == 1);
    connection = agi_pqc_quic_client_connect(
        ctx, "127.0.0.1", port, "agi-server.test");
    if (connection != NULL) {
        agi_pqc_quic_connection_close(connection);
        SSL_CTX_free(ctx);
        return 1;
    }
    SSL_CTX_free(ctx);
    return 0;
}

static int run_accept_timeout(const char *port, const char *chain,
                               const char *key, const char *trust,
                               const char *crl) {
    SSL_CTX *ctx = load_context(1, chain, key, trust, crl);
    AgiPqcQuicListener *listener =
        agi_pqc_quic_listener_open(ctx, "127.0.0.1", port);
    struct timespec start, finish;
    long elapsed_ms;
    assert(listener != NULL);
    assert(agi_pqc_quic_listener_set_handshake_timeout(listener, 100) == 1);
    assert(agi_pqc_quic_listener_set_handshake_timeout(listener, 0) == 0);
    assert(agi_pqc_quic_listener_set_handshake_timeout(listener, 60001) == 0);
    assert(clock_gettime(CLOCK_MONOTONIC, &start) == 0);
    assert(agi_pqc_quic_listener_accept(listener) == NULL);
    assert(clock_gettime(CLOCK_MONOTONIC, &finish) == 0);
    elapsed_ms = (long)(finish.tv_sec - start.tv_sec) * 1000L +
                 (finish.tv_nsec - start.tv_nsec) / 1000000L;
    assert(elapsed_ms >= 50 && elapsed_ms < 1500);
    agi_pqc_quic_listener_close(listener);
    SSL_CTX_free(ctx);
    return 0;
}

static int run_no_crl_policy(const char *port, const char *chain,
                                 const char *key, const char *trust) {
    SSL_CTX *server = agi_pqc_quic_tls_context_new(1);
    SSL_CTX *client = agi_pqc_quic_tls_context_new(0);
    assert(server != NULL && client != NULL);
    assert(agi_pqc_quic_tls_load_identity(server, chain, key, trust) == 1);
    assert(agi_pqc_quic_tls_load_identity(client, chain, key, trust) == 1);
    assert(agi_pqc_quic_listener_open(server, "127.0.0.1", port) == NULL);
    assert(agi_pqc_quic_client_connect(
        client, "127.0.0.1", port, "agi-server.test") == NULL);
    SSL_CTX_free(server);
    SSL_CTX_free(client);
    return 0;
}

int main(int argc, char **argv) {
    assert(agi_pqc_quic_tls_supported());
    if (argc == 6 && strcmp(argv[1], "no-crl") == 0)
        return run_no_crl_policy(argv[2], argv[3], argv[4], argv[5]);
    if (argc == 7 && strcmp(argv[1], "server") == 0)
        return run_server(argv[2], argv[3], argv[4], argv[5], argv[6]);
    if (argc == 7 && strcmp(argv[1], "accept-timeout") == 0)
        return run_accept_timeout(argv[2], argv[3], argv[4], argv[5], argv[6]);
    if (argc == 7 && strcmp(argv[1], "client") == 0)
        return run_client(argv[2], argv[3], argv[4], argv[5], argv[6]);
    if (argc == 7 && strcmp(argv[1], "reject-server") == 0)
        return run_reject_server(argv[2], argv[3], argv[4], argv[5], argv[6], 0);
    if (argc == 7 && strcmp(argv[1], "revoked-server") == 0)
        return run_reject_server(argv[2], argv[3], argv[4], argv[5], argv[6], 1);
    if (argc == 7 && strcmp(argv[1], "classical-client") == 0)
        return run_classical_client(argv[2], argv[3], argv[4], argv[5], argv[6]);
    if (argc == 7 && strcmp(argv[1], "revoked-client") == 0)
        return run_revoked_client(argv[2], argv[3], argv[4], argv[5], argv[6]);
    if (argc == 7 && strcmp(argv[1], "classical-signature-client") == 0)
        return run_classical_signature_client(argv[2], argv[3], argv[4],
                                              argv[5], argv[6]);
    fprintf(stderr, "usage: %s mode port chain key trust crl\\n", argv[0]);
    return 2;
}
