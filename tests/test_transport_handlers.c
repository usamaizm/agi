/* Dummy-handler tranche 14: transport-cluster handler contracts.
 * Accept records exactly; unknown types and malformed payloads
 * reject (-1) with state untouched; nothing fabricates a
 * request, certificate, connection, descriptor, or server. */
#include "http.h"
#include "https.h"
#include "tcp.h"
#include "socket.h"
#include "sockets.h"
#include "server.h"
#include "port.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static Message notify(const void* payload, size_t size) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = MSG_NOTIFY;
    msg.size = size;
    memcpy(msg.data, payload, size);
    return msg;
}

static void test_http(void) {
    http_init(http_module_state());
    HTTPState* h = http_module_state();
    HttpRequestMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.url, "https://example.invalid/path");
    good.method = HTTP_METHOD_POST;
    Message msg = notify(&good, sizeof(good));
    assert(http_handle_message(&msg) == 0);
    assert(h->request_count == 1);
    assert(strcmp(h->last_url, good.url) == 0);
    assert(h->response_count == 0);

    HttpRequestMsg bad;
    memset(&bad, 0, sizeof(bad));
    msg = notify(&bad, sizeof(bad)); /* empty url */
    assert(http_handle_message(&msg) == -1);
    strcpy(bad.url, "has space");
    msg = notify(&bad, sizeof(bad));
    assert(http_handle_message(&msg) == -1);
    memset(&bad, 0, sizeof(bad));
    strcpy(bad.url, "https://x.invalid");
    bad.method = HTTP_METHOD_HEAD + 1;
    msg = notify(&bad, sizeof(bad));
    assert(http_handle_message(&msg) == -1);
    bad.method = -1;
    msg = notify(&bad, sizeof(bad));
    assert(http_handle_message(&msg) == -1);
    memset(&bad, 'a', sizeof(bad)); /* unterminated */
    msg = notify(&bad, sizeof(bad));
    assert(http_handle_message(&msg) == -1);
    memset(&bad, 0, sizeof(bad));
    strcpy(bad.url, "https://x.invalid");
    bad.url[40] = 'z'; /* nonzero padding */
    msg = notify(&bad, sizeof(bad));
    assert(http_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(http_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(http_handle_message(&msg) == -1);
    assert(http_handle_message(NULL) == -1);
    assert(h->request_count == 1);
    assert(strcmp(h->last_url, good.url) == 0);

    /* Explicit API: validated, unsupported, state untouched. */
    assert(http_get(h, "https://example.invalid") ==
           HTTP_ERR_UNSUPPORTED);
    assert(http_request(h, "https://x.invalid", (HTTPMethod)99, NULL) ==
           -1);
    assert(http_get(h, "") == -1);
    assert(http_get(NULL, "https://x.invalid") == -1);
    assert(h->request_count == 1);

    for (int i = 0; i < 200; i++) http_run(h);
    assert(h->request_count == 1 && h->response_count == 0);
}

static void test_https(void) {
    https_init(https_module_state());
    HTTPSState* h = https_module_state();
    assert(h->verify_peer == 1 && h->cert_count == 0);
    HttpsCertMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.issuer, "Example CA");
    strcpy(good.subject, "example.invalid");
    strcpy(good.valid_until, "2030-01-31");
    good.verified = 0;
    Message msg = notify(&good, sizeof(good));
    assert(https_handle_message(&msg) == 0);
    assert(h->cert_count == 1);
    assert(strcmp(h->certs[0].issuer, "Example CA") == 0);
    assert(strcmp(h->certs[0].subject, "example.invalid") == 0);
    assert(strcmp(h->certs[0].valid_until, "2030-01-31") == 0);
    assert(h->certs[0].verified == 0);
    assert(h->http.request_count == 0);

    msg = notify(&good, sizeof(good)); /* duplicate */
    assert(https_handle_message(&msg) == -1);
    HttpsCertMsg bad = good;
    strcpy(bad.subject, "other.invalid");
    bad.verified = 2;
    msg = notify(&bad, sizeof(bad));
    assert(https_handle_message(&msg) == -1);
    bad.verified = 1;
    strcpy(bad.valid_until, "2030-13-01");
    msg = notify(&bad, sizeof(bad));
    assert(https_handle_message(&msg) == -1);
    strcpy(bad.valid_until, "31-01-2030");
    msg = notify(&bad, sizeof(bad));
    assert(https_handle_message(&msg) == -1);
    memset(&bad, 0, sizeof(bad));
    strcpy(bad.subject, "x.invalid");
    strcpy(bad.valid_until, "2030-01-31");
    msg = notify(&bad, sizeof(bad)); /* empty issuer */
    assert(https_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(https_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(https_handle_message(&msg) == -1);
    assert(https_handle_message(NULL) == -1);
    assert(h->cert_count == 1);

    /* Full table rejects. */
    for (int i = 1; i < HTTPS_MAX_CERTS; i++) {
        HttpsCertMsg fill;
        memset(&fill, 0, sizeof(fill));
        snprintf(fill.issuer, sizeof(fill.issuer), "CA %d", i);
        snprintf(fill.subject, sizeof(fill.subject), "h%d.invalid", i);
        strcpy(fill.valid_until, "2030-01-31");
        msg = notify(&fill, sizeof(fill));
        assert(https_handle_message(&msg) == 0);
    }
    HttpsCertMsg extra;
    memset(&extra, 0, sizeof(extra));
    strcpy(extra.issuer, "Extra CA");
    strcpy(extra.subject, "extra.invalid");
    strcpy(extra.valid_until, "2030-01-31");
    msg = notify(&extra, sizeof(extra));
    assert(https_handle_message(&msg) == -1);
    assert(h->cert_count == HTTPS_MAX_CERTS);

    assert(https_get(h, "https://example.invalid") ==
           HTTP_ERR_UNSUPPORTED);
    assert(https_request(h, "has space", HTTP_METHOD_GET, NULL) == -1);
    https_init(NULL); /* no dereference */
    https_run(NULL);
    https_cleanup(NULL);
    for (int i = 0; i < 200; i++) https_run(h);
    assert(h->cert_count == HTTPS_MAX_CERTS);
    /* Re-init clears stale certificates. */
    https_init(h);
    assert(h->cert_count == 0 && h->certs[0].issuer[0] == '\0');
}

static void test_tcp(void) {
    tcp_init(tcp_module_state());
    TCPModuleState* t = tcp_module_state();
    TcpConnectionMsg good;
    memset(&good, 0, sizeof(good));
    good.local_port = 49152;
    good.remote_port = 443;
    strcpy(good.remote_ip, "192.0.2.1");
    good.state = TCP_STATE_ESTABLISHED;
    good.sequence = 1000;
    good.acknowledgment = 2000;
    good.window_size = 65535;
    good.last_update = 123456;
    Message msg = notify(&good, sizeof(good));
    assert(tcp_handle_message(&msg) == 0);
    assert(t->connection_count == 1);
    assert(t->connections[0].local_port == 49152);
    assert(t->connections[0].remote_port == 443);
    assert(strcmp(t->connections[0].remote_ip, "192.0.2.1") == 0);
    assert(t->connections[0].state == TCP_STATE_ESTABLISHED);
    assert(t->connections[0].sequence == 1000);
    assert(t->connections[0].acknowledgment == 2000);
    assert(t->connections[0].window_size == 65535);
    assert(t->connections[0].last_update == 123456);
    assert(t->listen_port == 0 && t->active_listen == 0);

    msg = notify(&good, sizeof(good)); /* duplicate tuple */
    assert(tcp_handle_message(&msg) == -1);
    TcpConnectionMsg bad = good;
    bad.local_port = 49153;
    strcpy(bad.remote_ip, "999.0.2.1"); /* wrapping parser bait */
    msg = notify(&bad, sizeof(bad));
    assert(tcp_handle_message(&msg) == -1);
    strcpy(bad.remote_ip, "192.0.2.1x");
    msg = notify(&bad, sizeof(bad));
    assert(tcp_handle_message(&msg) == -1);
    memset(bad.remote_ip, 0, sizeof(bad.remote_ip));
    msg = notify(&bad, sizeof(bad)); /* established, no peer */
    assert(tcp_handle_message(&msg) == -1);
    strcpy(bad.remote_ip, "192.0.2.2");
    bad.local_port = 65536;
    msg = notify(&bad, sizeof(bad));
    assert(tcp_handle_message(&msg) == -1);
    bad.local_port = 49153;
    bad.state = TCP_STATE_CLOSING + 1;
    msg = notify(&bad, sizeof(bad));
    assert(tcp_handle_message(&msg) == -1);
    bad.state = TCP_STATE_ESTABLISHED;
    bad.window_size = TCP_MAX_WINDOW + 1;
    msg = notify(&bad, sizeof(bad));
    assert(tcp_handle_message(&msg) == -1);
    bad.window_size = 1024;
    bad.last_update = -1;
    msg = notify(&bad, sizeof(bad));
    assert(tcp_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(tcp_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(tcp_handle_message(&msg) == -1);
    assert(tcp_handle_message(NULL) == -1);
    assert(t->connection_count == 1);

    /* Listen-state report with no peer is exact. */
    TcpConnectionMsg listen;
    memset(&listen, 0, sizeof(listen));
    listen.local_port = 8080;
    listen.state = TCP_STATE_LISTEN;
    msg = notify(&listen, sizeof(listen));
    assert(tcp_handle_message(&msg) == 0);
    assert(t->connection_count == 2);
    assert(t->active_listen == 0); /* nothing was opened here */

    assert(tcp_listen(t, 8080) == TCP_ERR_UNSUPPORTED);
    assert(tcp_listen(t, 65536) == -1);
    assert(tcp_connect(t, "127.0.0.1", 443) == TCP_ERR_UNSUPPORTED);
    assert(tcp_connect(t, "999.0.0.1", 443) == -1);
    assert(tcp_send(t, 0, "x", 1) == TCP_ERR_UNSUPPORTED);
    assert(tcp_send(t, 0, NULL, 1) == -1);
    assert(tcp_send(t, TCP_MAX_CONNECTIONS, "x", 1) == -1);
    assert(tcp_close(t, 0) == TCP_ERR_UNSUPPORTED);
    assert(tcp_close(t, -1) == -1);
    for (int i = 0; i < 200; i++) tcp_run(t);
    assert(t->connection_count == 2);
}

static void test_socket(void) {
    socket_init(socket_module_state());
    SocketState* s = socket_module_state();
    SocketReportMsg good;
    memset(&good, 0, sizeof(good));
    good.fd = 7;
    good.type = SOCKET_TYPE_STREAM;
    good.domain = SOCKET_DOMAIN_INET;
    good.bound = 1;
    good.connected = 1;
    Message msg = notify(&good, sizeof(good));
    assert(socket_handle_message(&msg) == 0);
    assert(s->socket_count == 1 && s->max_fd == 7);
    assert(s->sockets[0].fd == 7 && s->sockets[0].bound == 1);
    assert(s->sockets[0].connected == 1);

    msg = notify(&good, sizeof(good)); /* duplicate fd */
    assert(socket_handle_message(&msg) == -1);
    SocketReportMsg bad = good;
    bad.fd = 8;
    bad.type = SOCKET_TYPE_RAW + 1;
    msg = notify(&bad, sizeof(bad));
    assert(socket_handle_message(&msg) == -1);
    bad.type = SOCKET_TYPE_DGRAM;
    bad.domain = SOCKET_DOMAIN_UNIX + 1;
    msg = notify(&bad, sizeof(bad));
    assert(socket_handle_message(&msg) == -1);
    bad.domain = SOCKET_DOMAIN_INET6;
    bad.bound = 2;
    msg = notify(&bad, sizeof(bad));
    assert(socket_handle_message(&msg) == -1);
    bad.bound = 0;
    bad.fd = -1;
    msg = notify(&bad, sizeof(bad));
    assert(socket_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(socket_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(socket_handle_message(&msg) == -1);
    assert(socket_handle_message(NULL) == -1);
    assert(s->socket_count == 1 && s->max_fd == 7);

    assert(socket_create(s, SOCKET_DOMAIN_INET, SOCKET_TYPE_STREAM) ==
           SOCKET_ERR_UNSUPPORTED);
    assert(socket_create(s, (SocketDomain)99, SOCKET_TYPE_STREAM) == -1);
    assert(socket_bind(s, 7, "127.0.0.1", 8080) ==
           SOCKET_ERR_UNSUPPORTED);
    assert(socket_bind(s, 7, "999.0.0.1", 8080) == -1);
    assert(socket_bind(s, 7, "127.0.0.1", 65536) == -1);
    assert(socket_listen(s, 7, -1) == -1);
    assert(socket_close(s, -1) == -1);
    for (int i = 0; i < 200; i++) socket_run(s);
    assert(s->socket_count == 1);
}

static void test_sockets(void) {
    sockets_init(sockets_module_state());
    SocketsState* s = sockets_module_state();
    assert(s->last_activity == 0); /* unreported, not init-stamped */
    SocketsManagedMsg good;
    memset(&good, 0, sizeof(good));
    good.fd = 7;
    Message msg = notify(&good, sizeof(good));
    assert(sockets_handle_message(&msg) == 0);
    assert(s->managed_count == 1 && s->managed_fds[0] == 7);
    assert(s->base.socket_count == 0);
    assert(s->last_activity == 0);

    msg = notify(&good, sizeof(good)); /* duplicate */
    assert(sockets_handle_message(&msg) == -1);
    SocketsManagedMsg bad;
    bad.fd = -1;
    msg = notify(&bad, sizeof(bad));
    assert(sockets_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(sockets_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(sockets_handle_message(&msg) == -1);
    assert(sockets_handle_message(NULL) == -1);
    assert(s->managed_count == 1);

    assert(sockets_create(s, SOCKET_DOMAIN_INET, SOCKET_TYPE_STREAM) ==
           SOCKET_ERR_UNSUPPORTED);
    assert(s->managed_count == 1); /* nothing created, nothing managed */
    assert(sockets_shutdown(s, 7, 2) == SOCKET_ERR_UNSUPPORTED);
    assert(sockets_shutdown(s, 7, 3) == -1);
    sockets_init(NULL);
    sockets_run(NULL);
    sockets_cleanup(NULL);
    for (int i = 0; i < 200; i++) sockets_run(s);
    assert(s->managed_count == 1);
    assert(s->last_activity == 0); /* ticking stamps no activity */
}

static void test_server(void) {
    server_init(server_module_state());
    ServerModuleState* s = server_module_state();
    ServerReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.name, "agi-http");
    good.port = 8080;
    good.status = SERVER_RUNNING;
    good.connections = 3;
    good.requests_handled = 42;
    good.bytes_served = 100000;
    Message msg = notify(&good, sizeof(good));
    assert(server_handle_message(&msg) == 0);
    assert(s->server_count == 1);
    assert(strcmp(s->servers[0].name, "agi-http") == 0);
    assert(s->servers[0].port == 8080);
    assert(s->servers[0].status == SERVER_RUNNING);
    assert(s->servers[0].connections == 3);
    assert(s->servers[0].requests_handled == 42);
    assert(s->servers[0].bytes_served == 100000);
    assert(s->total_requests == 42);
    assert(s->last_started[0] == '\0'); /* nothing started here */
    assert(s->max_connections == 0);

    msg = notify(&good, sizeof(good)); /* duplicate name */
    assert(server_handle_message(&msg) == -1);
    ServerReportMsg bad = good;
    strcpy(bad.name, "other");
    bad.port = 65536;
    msg = notify(&bad, sizeof(bad));
    assert(server_handle_message(&msg) == -1);
    bad.port = 9090;
    bad.status = SERVER_ERROR + 1;
    msg = notify(&bad, sizeof(bad));
    assert(server_handle_message(&msg) == -1);
    bad.status = SERVER_STOPPED;
    bad.connections = MAX_CONNECTIONS + 1;
    msg = notify(&bad, sizeof(bad));
    assert(server_handle_message(&msg) == -1);
    bad.connections = 0;
    bad.requests_handled = -1;
    msg = notify(&bad, sizeof(bad));
    assert(server_handle_message(&msg) == -1);
    memset(&bad, 0, sizeof(bad));
    bad.port = 9090;
    msg = notify(&bad, sizeof(bad)); /* empty name */
    assert(server_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(server_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(server_handle_message(&msg) == -1);
    assert(server_handle_message(NULL) == -1);
    assert(s->server_count == 1 && s->total_requests == 42);

    assert(server_start(s, "test", 8080) == SERVER_ERR_UNSUPPORTED);
    assert(server_start(s, "test", 65536) == -1);
    assert(server_start(s, "", 8080) == -1);
    assert(server_stop(s, "test") == SERVER_ERR_UNSUPPORTED);
    assert(server_get_status(s, "test") == SERVER_ERR_UNSUPPORTED);
    assert(server_get_status(NULL, "test") == SERVER_ERROR);
    assert(s->server_count == 1);
    for (int i = 0; i < 200; i++) server_run(s);
    assert(s->server_count == 1 && s->total_requests == 42);
}

int main(void) {
    test_http();
    test_https();
    test_tcp();
    test_socket();
    test_sockets();
    test_server();
    printf("transport handler tests passed\n");
    return 0;
}
