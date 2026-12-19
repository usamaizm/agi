/* Dummy-handler tranche 32: channel-cluster handler
 * contracts. Accept records exactly; unknown types and
 * malformed payloads reject (-1) with state untouched;
 * nothing fabricates a send, reception, stream, tunnel,
 * peer, or API call, and nothing is sent, received,
 * streamed, tunnelled, connected, or called by message. */
#include "send.h"
#include "receive.h"
#include "stream.h"
#include "i2p.h"
#include "p2p.h"
#include "api.h"
#include "port.h"

#include <assert.h>
#include <limits.h>
#include <stdint.h>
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

static void reject_all_types(int (*handler)(const Message*),
                             const void* payload, size_t size) {
    Message msg = notify(payload, size);
    msg.type = MSG_REQUEST;
    assert(handler(&msg) == -1);
    msg = notify(payload, size - 1);
    assert(handler(&msg) == -1);
    msg = notify(payload, size);
    msg.size = size + 1;
    assert(handler(&msg) == -1);
    assert(handler(NULL) == -1);
}

static void test_send(void) {
    assert(sizeof(SendReportMsg) <= MAX_MESSAGE_SIZE);
    SendState* s = send_module_state();
    send_init(s);
    assert(s->sent_count == 0 && s->error_count == 0);

    SendReportMsg good;
    memset(&good, 0, sizeof(good));
    good.sent_count = 3;
    good.last_sent_type = 1;
    good.bytes_sent = 12;
    good.error_count = 1;
    Message msg = notify(&good, sizeof(good));
    assert(send_handle_message(&msg) == 0);
    assert(s->sent_count == 3 && s->last_sent_type == 1);
    assert(s->bytes_sent == 12 && s->error_count == 1);

    SendReportMsg bad = good;
    bad.sent_count = 0; /* bytes/type must then be 0 */
    msg = notify(&bad, sizeof(bad));
    assert(send_handle_message(&msg) == -1);
    bad = good;
    bad.last_sent_type = 0;
    msg = notify(&bad, sizeof(bad));
    assert(send_handle_message(&msg) == -1);
    bad = good;
    bad.bytes_sent = -1;
    msg = notify(&bad, sizeof(bad));
    assert(send_handle_message(&msg) == -1);
    assert(s->sent_count == 3 && s->bytes_sent == 12);
    reject_all_types(send_handle_message, &good, sizeof(good));

    /* Explicit sends are refused, never counted. */
    int val = 42;
    assert(send_message(s, "cognition", 1, &val, sizeof(val)) == -1);
    assert(send_int(s, "cognition", 42) == -1);
    assert(send_float(s, "cognition", 1.5f) == -1);
    assert(send_str(s, "cognition", "hi") == -1);
    assert(send_str(s, "cognition", NULL) == -1);
    assert(send_message(NULL, "cognition", 1, &val, 4) == -1);
    assert(s->sent_count == 3 && s->error_count == 1);
    send_init(NULL);
    send_cleanup(s);
    assert(s->sent_count == 0);
}

static void test_receive(void) {
    assert(sizeof(ReceiveReportMsg) <= MAX_MESSAGE_SIZE);
    ReceiveState* r = receive_module_state();
    receive_init(r);
    assert(r->queue_size == 0 && r->recv_count == 0);

    ReceiveReportMsg good;
    memset(&good, 0, sizeof(good));
    good.type = 3;
    good.size = 5;
    strcpy(good.port, "cognition");
    memcpy(good.data, "hello", 5);
    Message msg = notify(&good, sizeof(good));
    assert(receive_handle_message(&msg) == 0);
    assert(r->queue_size == 1 && r->recv_count == 0);
    assert(receive_peek(r, "cognition") == 3);
    assert(receive_peek(r, "motor") == -1);

    ReceiveReportMsg bad = good;
    bad.type = 0;
    msg = notify(&bad, sizeof(bad));
    assert(receive_handle_message(&msg) == -1);
    bad = good;
    bad.size = RECEIVE_REPORT_DATA_MAX + 1;
    msg = notify(&bad, sizeof(bad));
    assert(receive_handle_message(&msg) == -1);
    bad = good;
    bad.data[20] = 'x'; /* garbage past size */
    msg = notify(&bad, sizeof(bad));
    assert(receive_handle_message(&msg) == -1);
    bad = good;
    bad.port[20] = 'x'; /* garbage past the NUL */
    msg = notify(&bad, sizeof(bad));
    assert(receive_handle_message(&msg) == -1);
    assert(r->queue_size == 1);
    reject_all_types(receive_handle_message, &good, sizeof(good));

    /* Too-small poll buffer rejects, entry stays queued. */
    char small[4];
    assert(receive_str(r, "cognition", small, sizeof(small)) == -1);
    assert(r->queue_size == 1 && r->recv_count == 0);
    char out[16];
    int type = 0;
    assert(receive_poll(r, "cognition", &type, out, sizeof(out)) == 0);
    assert(type == 3 && strcmp(out, "hello") == 0);
    assert(r->queue_size == 0 && r->recv_count == 1);
    assert(r->last_recv_type == 3 && r->bytes_received == 5);

    /* Explicit push/poll exact, int copied whole. */
    int val = 0x01020304;
    assert(receive_push(r, "p", 1, &val, sizeof(val)) == 0);
    int got = 0;
    assert(receive_int(r, "p", &got) == 0 && got == val);
    assert(receive_push(r, "p", 1, &val, -1) == -1);
    assert(receive_push(r, "p", 1, &val, 256) == -1);
    assert(receive_push(r, "01234567890123456789012345678901",
                        1, &val, 4) == -1); /* 32 chars: no truncation */
    assert(receive_push(r, "", 1, &val, 4) == -1);
    assert(receive_push(NULL, "p", 1, &val, 4) == -1);
    assert(r->queue_size == 0);

    /* Full queue rejects. */
    for (int i = 0; i < RECEIVE_QUEUE_MAX; i++) {
        assert(receive_push(r, "p", 1, &val, 4) == 0);
    }
    assert(receive_push(r, "p", 1, &val, 4) == -1);
    msg = notify(&good, sizeof(good));
    assert(receive_handle_message(&msg) == -1);
    receive_init(NULL);
    receive_cleanup(r);
    assert(r->queue_size == 0 && r->recv_count == 0);
}

static void test_stream(void) {
    assert(sizeof(StreamReportMsg) <= MAX_MESSAGE_SIZE);
    StreamState* s = stream_module_state();
    stream_init(s);
    assert(s->stream_count == 0);

    StreamReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.name, "events");
    good.type = STREAM_TYPE_EVENT;
    good.status = STREAM_STATUS_PAUSED;
    good.total_bytes = 100;
    good.created_at = 1700000000;
    good.last_activity = 1700000100;
    Message msg = notify(&good, sizeof(good));
    assert(stream_handle_message(&msg) == 0);
    assert(s->stream_count == 1);
    assert(s->streams[0].state == STREAM_STATUS_PAUSED);
    assert(s->streams[0].chunk_count == 0);
    assert(s->streams[0].subscriber_count == 0);
    assert(s->total_bytes_transferred == 100);
    assert(s->total_chunks_processed == 0);
    assert(stream_available(s, "events") == 0);
    assert(stream_available(s, "nope") == -1);

    assert(stream_handle_message(&msg) == -1); /* duplicate */
    StreamReportMsg bad = good;
    strcpy(bad.name, "other");
    bad.type = 9;
    msg = notify(&bad, sizeof(bad));
    assert(stream_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.status = 0;
    msg = notify(&bad, sizeof(bad));
    assert(stream_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.last_activity = bad.created_at - 1;
    msg = notify(&bad, sizeof(bad));
    assert(stream_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.name[20] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(stream_handle_message(&msg) == -1);
    assert(s->stream_count == 1);
    reject_all_types(stream_handle_message, &good, sizeof(good));

    /* Explicit create/write/read exact. */
    assert(stream_create(s, "data", STREAM_TYPE_DATA) == 1);
    assert(stream_create(s, "data", STREAM_TYPE_DATA) == -1);
    assert(stream_create(s, "01234567890123456789012345678901",
                         STREAM_TYPE_DATA) == -1);
    assert(stream_create(s, "x", (StreamType)9) == -1);
    assert(stream_write(s, "data", "abc", 3, 7) == 0);
    char big[STREAM_BUFFER_SIZE + 1];
    memset(big, 'y', sizeof(big));
    assert(stream_write(s, "data", big, sizeof(big), 7) == -1);
    assert(stream_available(s, "data") == 1);
    char buf[8];
    size_t sz = 2; /* too small: chunk stays */
    assert(stream_read(s, "data", buf, &sz) == -1);
    assert(stream_available(s, "data") == 1);
    sz = sizeof(buf);
    assert(stream_read(s, "data", buf, &sz) == 0 && sz == 3);
    assert(memcmp(buf, "abc", 3) == 0);
    assert(stream_read(s, "data", buf, &sz) == -1);

    /* Subscribe exact; broadcast refused, nothing sent. */
    assert(stream_subscribe(s, "data", 5) == 0);
    assert(stream_subscribe(s, "data", 5) == -1);
    assert(stream_subscribe(s, "data", -1) == -1);
    assert(stream_broadcast(s, "data", "hi", 2) == -1);
    assert(stream_available(s, "data") == 0);
    assert(stream_unsubscribe(s, "data", 5) == 0);
    assert(stream_unsubscribe(s, "data", 5) == -1);
    assert(stream_close(s, "data") == 0);
    assert(stream_write(s, "data", "hi", 2, 7) == -1);
    assert(stream_open(s, "data") == 0);
    stream_init(NULL);
    stream_cleanup(s);
    assert(s->stream_count == 0);
}

static void test_i2p(void) {
    assert(sizeof(I2PReportMsg) <= MAX_MESSAGE_SIZE);
    I2PState* s = i2p_module_state();
    i2p_init(s);
    assert(s->tunnel_count == 0 && s->peer_count == 0);
    assert(s->enabled == 0);

    I2PReportMsg tunnel;
    memset(&tunnel, 0, sizeof(tunnel));
    tunnel.kind = 1;
    tunnel.flag = 1;
    tunnel.when = 1700000000;
    strcpy(tunnel.destination, "dest-a");
    Message msg = notify(&tunnel, sizeof(tunnel));
    assert(i2p_handle_message(&msg) == 0);
    assert(s->tunnel_count == 1 && s->enabled == 0);
    assert(strcmp(s->tunnels[0].destination, "dest-a") == 0);
    assert(s->tunnels[0].active == 1);
    assert(s->tunnels[0].inbound_tunnel[0] == '\0');
    assert(i2p_handle_message(&msg) == -1); /* duplicate */

    I2PReportMsg peer;
    memset(&peer, 0, sizeof(peer));
    peer.kind = 2;
    peer.flag = 0;
    peer.when = 1700000100;
    strcpy(peer.name, "peer-1");
    strcpy(peer.destination, "dest-b");
    msg = notify(&peer, sizeof(peer));
    assert(i2p_handle_message(&msg) == 0);
    assert(s->peer_count == 1 && s->peers[0].reachable == 0);
    assert(i2p_handle_message(&msg) == -1); /* duplicate */

    I2PReportMsg bad = peer;
    strcpy(bad.name, "peer-2");
    bad.flag = 2; /* no coercion */
    msg = notify(&bad, sizeof(bad));
    assert(i2p_handle_message(&msg) == -1);
    bad = tunnel;
    strcpy(bad.destination, "dest-c");
    strcpy(bad.name, "named"); /* tunnels carry no name */
    msg = notify(&bad, sizeof(bad));
    assert(i2p_handle_message(&msg) == -1);
    bad = peer;
    bad.name[0] = '\0';
    msg = notify(&bad, sizeof(bad));
    assert(i2p_handle_message(&msg) == -1);
    bad = peer;
    strcpy(bad.name, "peer-2");
    bad.kind = 3;
    msg = notify(&bad, sizeof(bad));
    assert(i2p_handle_message(&msg) == -1);
    assert(s->tunnel_count == 1 && s->peer_count == 1);
    reject_all_types(i2p_handle_message, &peer, sizeof(peer));

    /* Operations remain unsupported, state untouched. */
    assert(i2p_create_tunnel(s, "dest-x") == I2P_ERR_UNSUPPORTED);
    assert(i2p_add_peer(s, "p", "dest-x") == I2P_ERR_UNSUPPORTED);
    assert(i2p_create_tunnel(s, "") == -1);
    assert(i2p_add_peer(s, "", "dest-x") == -1);
    assert(s->tunnel_count == 1 && s->peer_count == 1);
    i2p_init(NULL);
    i2p_cleanup(s);
    assert(s->tunnel_count == 0 && s->peer_count == 0);
}

static void test_p2p(void) {
    assert(sizeof(P2PReportMsg) <= MAX_MESSAGE_SIZE);
    P2PState* s = p2p_module_state();
    p2p_init(s);
    assert(s->peer_count == 0 && s->local_peer_id[0] == '\0');

    P2PReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.peer_id, "peer-1");
    strcpy(good.address, "127.0.0.1");
    good.port = 9000;
    good.connected = 1;
    good.connected_at = 1700000000;
    good.last_ping = 1700000100;
    Message msg = notify(&good, sizeof(good));
    assert(p2p_handle_message(&msg) == 0);
    assert(s->peer_count == 1 && s->stream_count == 0);
    assert(s->peers[0].connected == 1 && s->peers[0].port == 9000);
    assert(p2p_handle_message(&msg) == -1); /* duplicate */

    P2PReportMsg bad = good;
    strcpy(bad.peer_id, "peer-2");
    bad.port = 0;
    msg = notify(&bad, sizeof(bad));
    assert(p2p_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.peer_id, "peer-2");
    bad.port = 65536;
    msg = notify(&bad, sizeof(bad));
    assert(p2p_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.peer_id, "peer-2");
    bad.connected = 2;
    msg = notify(&bad, sizeof(bad));
    assert(p2p_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.peer_id, "peer-2");
    bad.address[20] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(p2p_handle_message(&msg) == -1);
    assert(s->peer_count == 1);
    reject_all_types(p2p_handle_message, &good, sizeof(good));

    assert(p2p_connect(s, "p", "127.0.0.1", 9000) ==
           P2P_ERR_UNSUPPORTED);
    assert(p2p_disconnect(s, "peer-1") == P2P_ERR_UNSUPPORTED);
    assert(p2p_send(s, "peer-1", "x", 1) == P2P_ERR_UNSUPPORTED);
    assert(p2p_connect(s, "p", "127.0.0.1", 70000) == -1);
    assert(p2p_disconnect(s, "") == -1);
    assert(p2p_send(s, "peer-1", NULL, 1) == -1);
    assert(s->peer_count == 1);
    p2p_init(NULL);
    p2p_cleanup(s);
    assert(s->peer_count == 0);
}

static void test_api(void) {
    assert(sizeof(APIReportMsg) <= MAX_MESSAGE_SIZE);
    APIState* s = api_module_state();
    api_init(s);
    assert(s->endpoint_count == 0 && s->request_count == 0);

    APIReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.endpoint, "/status");
    good.method = API_METHOD_GET;
    good.request_count = 2;
    good.last_request = 1700000000;
    Message msg = notify(&good, sizeof(good));
    assert(api_handle_message(&msg) == 0);
    assert(s->endpoint_count == 1 && s->request_count == 2);
    assert(strcmp(s->registered_endpoints[0], "/status") == 0);
    assert(api_handle_message(&msg) == -1); /* duplicate */

    APIReportMsg bad = good;
    strcpy(bad.endpoint, "/other");
    bad.method = 9;
    msg = notify(&bad, sizeof(bad));
    assert(api_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.endpoint, "/other");
    bad.request_count = 0; /* last_request must then be 0 */
    msg = notify(&bad, sizeof(bad));
    assert(api_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.endpoint, "/other");
    bad.endpoint[20] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(api_handle_message(&msg) == -1);
    assert(s->endpoint_count == 1 && s->request_count == 2);
    reject_all_types(api_handle_message, &good, sizeof(good));

    /* Explicit register exact; call refused, no fake success. */
    assert(api_register_endpoint(s, "/health", API_METHOD_GET) == 0);
    assert(api_register_endpoint(s, "/health", API_METHOD_GET) == -1);
    assert(api_register_endpoint(s, "", API_METHOD_GET) == -1);
    assert(api_register_endpoint(
               s, "0123456789012345678901234567890123456789012345678901234567890123",
               API_METHOD_GET) == -1); /* 64 chars: no truncation */
    char response[16] = "keep";
    assert(api_call(s, "/status", API_METHOD_GET, NULL, 0,
                    response) == -1);
    assert(strcmp(response, "keep") == 0);
    assert(s->request_count == 2);
    assert(api_get_response(s) == NULL);
    api_init(NULL);
    api_cleanup(s);
    assert(s->endpoint_count == 0 && s->request_count == 0);
}

static void test_no_drift(void) {
    SendState* send = send_module_state();
    ReceiveState* receive = receive_module_state();
    StreamState* stream = stream_module_state();
    I2PState* i2p = i2p_module_state();
    P2PState* p2p = p2p_module_state();
    APIState* api = api_module_state();
    send_init(send);
    receive_init(receive);
    stream_init(stream);
    i2p_init(i2p);
    p2p_init(p2p);
    api_init(api);
    for (int i = 0; i < 200; i++) {
        send_run(send);
        receive_run(receive);
        stream_run(stream);
        i2p_run(i2p);
        p2p_run(p2p);
        api_run(api);
    }
    assert(send->sent_count == 0 && receive->queue_size == 0);
    assert(stream->stream_count == 0 && i2p->tunnel_count == 0);
    assert(p2p->peer_count == 0 && api->endpoint_count == 0);
}

int main(void) {
    test_send();
    test_receive();
    test_stream();
    test_i2p();
    test_p2p();
    test_api();
    test_no_drift();
    printf("test_channel_handlers: ok\n");
    return 0;
}
