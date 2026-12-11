#include "pqc_replay_window.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static size_t encode_message(const AgiWireMessage *message,
                             unsigned char output[AGI_WIRE_MAX_DATAGRAM]) {
    size_t encoded = 0;
    assert(agi_wire_encode(message, output, AGI_WIRE_MAX_DATAGRAM,
                           &encoded) == AGI_OK);
    return encoded;
}

int main(void) {
    static const char payload[] = "payload";
    AgiPqcPeerIdentity peer;
    AgiWireMessage message;
    unsigned char encoded[AGI_WIRE_MAX_DATAGRAM];
    size_t encoded_size;
    AgiPqcReplayWindow *window = agi_pqc_replay_window_new();
    assert(window != NULL);

    memset(&peer, 0, sizeof(peer));
    strcpy(peer.node_id, "node.client");
    strcpy(peer.tenant_id, "tenant.alpha");
    peer.endpoint_count = 2;
    strcpy(peer.endpoint_ids[0], "node.client.memory");
    strcpy(peer.endpoint_ids[1], "node.client.reasoning");

    memset(&message, 0, sizeof(message));
    message.message_type = MSG_REQUEST;
    message.delivery_class = AGI_DELIVERY_RELIABLE;
    message.sequence = 41;
    message.correlation_id = 9001;
    strcpy(message.source, "node.client.memory");
    strcpy(message.target, "node.server.core");
    message.payload = payload;
    message.payload_size = sizeof(payload) - 1;
    encoded_size = encode_message(&message, encoded);

    assert(agi_pqc_replay_window_check_and_record(
        window, &peer, &message, encoded, encoded_size) == AGI_OK);
    assert(agi_pqc_replay_window_check_and_record(
        window, &peer, &message, encoded, encoded_size) == AGI_ERR_STATE);

    {
        static const char altered[] = "altered";
        message.payload = altered;
        message.payload_size = sizeof(altered) - 1;
        encoded_size = encode_message(&message, encoded);
        assert(agi_pqc_replay_window_check_and_record(
            window, &peer, &message, encoded, encoded_size) == AGI_ERR_INVALID);
    }

    message.sequence = 0;
    encoded_size = encode_message(&message, encoded);
    assert(agi_pqc_replay_window_check_and_record(
        window, &peer, &message, encoded, encoded_size) == AGI_ERR_INVALID);

    message.sequence = 42;
    strcpy(message.source, "node.client.unclaimed");
    encoded_size = encode_message(&message, encoded);
    assert(agi_pqc_replay_window_check_and_record(
        window, &peer, &message, encoded, encoded_size) == AGI_ERR_INVALID);

    strcpy(message.source, "node.client.reasoning");
    encoded_size = encode_message(&message, encoded);
    assert(agi_pqc_replay_window_check_and_record(
        window, &peer, &message, encoded, encoded_size) == AGI_OK);

    message.sequence = 41;
    strcpy(message.source, "node.client.memory");
    strcpy(peer.node_id, "node.other");
    encoded_size = encode_message(&message, encoded);
    assert(agi_pqc_replay_window_check_and_record(
        window, &peer, &message, encoded, encoded_size) == AGI_OK);

    strcpy(peer.tenant_id, "tenant.beta");
    strcpy(peer.node_id, "node.client");
    assert(agi_pqc_replay_window_check_and_record(
        window, &peer, &message, encoded, encoded_size) == AGI_OK);
    agi_pqc_replay_window_free(window);

    /* A tenant cannot consume unbounded replay state. Exhaust its 64-entry
     * allowance and prove the next unique sequence fails closed. */
    window = agi_pqc_replay_window_new();
    assert(window != NULL);
    strcpy(peer.tenant_id, "tenant.alpha");
    strcpy(peer.node_id, "node.client");
    strcpy(message.source, "node.client.memory");
    message.payload = payload;
    message.payload_size = sizeof(payload) - 1;
    for (uint64_t sequence = 1; sequence <= 64; ++sequence) {
        message.sequence = sequence;
        encoded_size = encode_message(&message, encoded);
        assert(agi_pqc_replay_window_check_and_record(
            window, &peer, &message, encoded, encoded_size) == AGI_OK);
    }
    message.sequence = 65;
    encoded_size = encode_message(&message, encoded);
    assert(agi_pqc_replay_window_check_and_record(
        window, &peer, &message, encoded, encoded_size) == AGI_ERR_FULL);

    strcpy(peer.tenant_id, "tenant.beta");
    assert(agi_pqc_replay_window_check_and_record(
        window, &peer, &message, encoded, encoded_size) == AGI_OK);
    agi_pqc_replay_window_free(window);

    puts("test_pqc_replay_window: authenticated deduplication, conflicts, and bounds OK");
    return 0;
}
