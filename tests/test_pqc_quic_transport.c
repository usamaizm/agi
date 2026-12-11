#include "pqc_quic_tls.h"
#include "pqc_quic_transport.h"
#include "pqc_action_gateway_adapter.h"
#include "permission_manager.h"
#include "sandbox.h"

#include <openssl/x509_vfy.h>
#include <openssl/bio.h>

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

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

static int run_stalled_handshake_server(
    const char *port, const char *chain, const char *key,
    const char *trust, const char *crl) {
    SSL_CTX *ctx = load_context(1, chain, key, trust, crl);
    AgiPqcQuicListener *listener =
        agi_pqc_quic_listener_open(ctx, "127.0.0.1", port);
    struct timespec start, finish;
    long elapsed_ms;
    assert(listener != NULL);
    assert(agi_pqc_quic_listener_set_accept_timeout(listener, 5000) == 1);
    assert(agi_pqc_quic_listener_set_handshake_timeout(listener, 100) == 1);
    assert(clock_gettime(CLOCK_MONOTONIC, &start) == 0);
    assert(agi_pqc_quic_listener_accept(listener) == NULL);
    assert(clock_gettime(CLOCK_MONOTONIC, &finish) == 0);
    elapsed_ms = (long)(finish.tv_sec - start.tv_sec) * 1000L +
                 (finish.tv_nsec - start.tv_nsec) / 1000000L;
    assert(elapsed_ms >= 50 && elapsed_ms < 1500);
    assert(agi_pqc_quic_listener_active_connections(listener) == 0);
    agi_pqc_quic_listener_close(listener);
    SSL_CTX_free(ctx);
    return 0;
}

static int run_stalled_handshake_client(
    const char *port, const char *chain, const char *key,
    const char *trust, const char *crl) {
    SSL_CTX *ctx = load_context(0, chain, key, trust, crl);
    struct sockaddr_in address;
    BIO_ADDR *peer = NULL;
    SSL *connection = NULL;
    struct timespec pause = {1, 500000000L};
    long port_number = strtol(port, NULL, 10);
    int fd, flags, result, error;
    assert(port_number > 0 && port_number <= 65535);
    fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    assert(fd >= 0);
    flags = fcntl(fd, F_GETFL, 0);
    assert(flags >= 0 && fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0);
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons((uint16_t)port_number);
    assert(inet_pton(AF_INET, "127.0.0.1", &address.sin_addr) == 1);
    assert(connect(fd, (struct sockaddr *)&address, sizeof(address)) == 0);
    peer = BIO_ADDR_new();
    assert(peer != NULL);
    assert(BIO_ADDR_rawmake(peer, AF_INET, &address.sin_addr,
                            sizeof(address.sin_addr), address.sin_port) == 1);
    connection = SSL_new(ctx);
    assert(connection != NULL);
    assert(SSL_set_fd(connection, fd) == 1);
    assert(SSL_set1_initial_peer_addr(connection, peer) == 1);
    assert(SSL_set_blocking_mode(connection, 0) == 1);
    assert(SSL_set_default_stream_mode(
        connection, SSL_DEFAULT_STREAM_MODE_NONE) == 1);
    assert(agi_pqc_quic_tls_set_client_alpn(connection) == 1);
    assert(agi_pqc_quic_tls_set_peer_name(connection, "agi-server.test") == 1);
    BIO_ADDR_free(peer);
    {
        int attempt;
        for (attempt = 0; attempt < 3; ++attempt) {
            result = SSL_connect(connection);
            assert(result != 1);
            error = SSL_get_error(connection, result);
            assert(error == SSL_ERROR_WANT_READ ||
                   error == SSL_ERROR_WANT_WRITE);
            {
                struct pollfd writable;
                writable.fd = fd;
                writable.events = POLLOUT;
                writable.revents = 0;
                assert(poll(&writable, 1, 100) >= 0);
            }
            assert(SSL_handle_events(connection) == 1);
        }
    }
    {
        struct pollfd readable;
        int poll_result;
        readable.fd = fd;
        readable.events = POLLIN;
        readable.revents = 0;
        poll_result = poll(&readable, 1, 2500);
        assert(poll_result == 1 && (readable.revents & POLLIN) != 0);
    }
    /* A server flight proves the Initial was accepted. Leave that response
     * unread so the peer never sends its certificate/Finished flight. */
    /* Keep the UDP peer alive while the server's finite handshake deadline
     * expires, without sending the remainder of the handshake. */
    while (nanosleep(&pause, &pause) != 0 && errno == EINTR) {}
    SSL_free(connection);
    SSL_CTX_free(ctx);
    return 0;
}

static int execute_pqc_action(void *context, const char *action,
                               const char *resource, char *result,
                               size_t result_size) {
    int *executed = context;
    if (!action || strcmp(action, "message.invoke") != 0 ||
        !resource || strcmp(resource, "file") != 0 ||
        !result || result_size < 5)
        return -1;
    (*executed)++;
    memcpy(result, "pong", 5);
    return 0;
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
    AgiPqcActionGatewayPolicy policy = {
        local_endpoints, 1, "tenant.alpha",
        AGI_PQC_MESSAGE_TYPE_BIT(MSG_REQUEST), "message.invoke"
    };
    PermissionManager permissions;
    SandboxPolicy sandbox;
    IdempotencyStore idempotency;
    ActionGateway gateway, volatile_gateway;
    IdempotencyStore volatile_idempotency;
    uint64_t now_ms = 100;
    int executed = 0;
    const char *journal_path = "test-pqc-action-gateway.journal";
    char action_result[ACTION_GATEWAY_RESULT];
    unsigned char payload[128];
    assert(listener != NULL);
    permission_manager_init(&permissions);
    assert(permission_manager_set(&permissions, PERMISSION_WRITE, "file", true) == 0);
    sandbox_policy_init(&sandbox, &permissions);
    sandbox.enabled = true;
    remove(journal_path);
    assert(idempotency_store_open(&idempotency, journal_path));
    action_gateway_init(&gateway, &permissions, &sandbox, NULL, NULL, NULL,
                        &idempotency, NULL, &now_ms);
    idempotency_store_init(&volatile_idempotency);
    action_gateway_init(&volatile_gateway, &permissions, &sandbox,
                        NULL, NULL, NULL, &volatile_idempotency, NULL, &now_ms);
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
    /* Remote action execution requires a crash-recoverable idempotency
     * store; an in-memory-only gateway is rejected before authorization. */
    assert(!agi_pqc_action_gateway_execute(
        connection, &volatile_gateway, &request, &policy,
        PERMISSION_WRITE, "message.invoke", "file", 0, 0.0,
        execute_pqc_action, &executed, action_result, sizeof(action_result)));
    /* Reject a wrong capability, tenant, and source claim before any
     * action is invoked. The valid path derives requester from the cert. */
    {
        AgiPqcActionGatewayPolicy denied_policy = policy;
        AgiWireMessage spoofed = request;
        denied_policy.required_capability = "message.delete";
        assert(!agi_pqc_action_gateway_execute(
            connection, &gateway, &request, &denied_policy,
            PERMISSION_WRITE, "message.invoke", "file", 0, 0.0,
            execute_pqc_action, &executed, action_result, sizeof(action_result)));
        denied_policy = policy;
        denied_policy.local_tenant_id = "tenant.beta";
        assert(!agi_pqc_action_gateway_execute(
            connection, &gateway, &request, &denied_policy,
            PERMISSION_WRITE, "message.invoke", "file", 0, 0.0,
            execute_pqc_action, &executed, action_result, sizeof(action_result)));
        strcpy(spoofed.source, "node.client.rogue");
        assert(!agi_pqc_action_gateway_execute(
            connection, &gateway, &spoofed, &policy,
            PERMISSION_WRITE, "message.invoke", "file", 0, 0.0,
            execute_pqc_action, &executed, action_result, sizeof(action_result)));
    }
    assert(agi_pqc_action_gateway_execute(
        connection, &gateway, &request, &policy,
        PERMISSION_WRITE, "message.invoke", "file", 0, 0.0,
        execute_pqc_action, &executed, action_result, sizeof(action_result)));
    assert(strcmp(action_result, "pong") == 0 && executed == 1);
    assert(gateway.executed == 1);
    /* The durable idempotency result survives store restart and is replayed
     * without re-running the action. */
    assert(agi_pqc_action_gateway_execute(
        connection, &gateway, &request, &policy,
        PERMISSION_WRITE, "message.invoke", "file", 0, 0.0,
        execute_pqc_action, &executed, action_result, sizeof(action_result)));
    assert(executed == 1 && gateway.replayed == 1);
    idempotency_store_close(&idempotency);
    assert(idempotency_store_open(&idempotency, journal_path));
    assert(agi_pqc_action_gateway_execute(
        connection, &gateway, &request, &policy,
        PERMISSION_WRITE, "message.invoke", "file", 0, 0.0,
        execute_pqc_action, &executed, action_result, sizeof(action_result)));
    assert(executed == 1 && gateway.replayed == 2);

    memset(&response, 0, sizeof(response));
    response.message_type = MSG_RESPONSE;
    response.delivery_class = AGI_DELIVERY_RELIABLE;
    response.sequence = request.sequence;
    response.correlation_id = request.correlation_id;
    strcpy(response.source, "node.server.core");
    strcpy(response.target, "node.client.memory");
    response.payload = action_result;
    response.payload_size = strlen(action_result);
    assert(agi_pqc_quic_stream_send(stream, &response) == AGI_OK);
    agi_pqc_quic_stream_close(stream);
    assert(agi_pqc_quic_connection_active_streams(connection) == 0);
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
    idempotency_store_close(&idempotency);
    remove(journal_path);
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
    /* Let the server begin its bounded accept wait before creating the
     * next stream, avoiding a race between accept and stream creation. */
    { struct timespec pause = {0, 300000000L}; nanosleep(&pause, NULL); }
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
    assert(agi_pqc_quic_listener_set_accept_timeout(listener, 100) == 1);
    assert(agi_pqc_quic_listener_set_accept_timeout(listener, 0) == 0);
    assert(agi_pqc_quic_listener_set_accept_timeout(listener, 60001) == 0);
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
    if (argc == 7 && strcmp(argv[1], "stalled-server") == 0)
        return run_stalled_handshake_server(argv[2], argv[3], argv[4], argv[5], argv[6]);
    if (argc == 7 && strcmp(argv[1], "stalled-client") == 0)
        return run_stalled_handshake_client(argv[2], argv[3], argv[4], argv[5], argv[6]);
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
