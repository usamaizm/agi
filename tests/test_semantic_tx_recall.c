#include "kernel.h"
#include "node_bus.h"
#include "reactor.h"
#include "reasoning.h"
#include "router.h"
#include "semantic_tx_recall.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

/*
 * Semantic typed-TX pair memory -> reasoning: a recalled
 * verbatim item frame is produced by the adopted memory node,
 * routed by declared IDs to the adopted reasoning node, and
 * consumed fail-closed. Reasoning records the content as an
 * unverified hypothesis at neutral confidence — importance is
 * audit data, never confidence — and a repeat recall of the
 * same content is a counted duplicate. Malformed,
 * wrong-version, replayed, and oversize frames reject counted
 * with reasoning state untouched. Nothing is verified,
 * accepted, or promoted by this contract.
 */

static int memory_seen;
static int memory_handler(const Message* msg) {
    (void)msg;
    memory_seen++;
    return 0;
}

static int record_hypothesis(const char* claim) {
    ReasoningState* r = reasoning_module_state();
    if (!r || r->hypothesis_count < 0 ||
        r->hypothesis_count >= MAX_HYPOTHESES) {
        return -1;
    }
    return reasoning_add_hypothesis(r, claim, 0.5f);
}

static int hypothesis_exists(const char* claim) {
    ReasoningState* r = reasoning_module_state();
    if (!r || !claim) return 0;
    for (int i = 0; i < r->hypothesis_count; i++) {
        if (strcmp(r->hypotheses[i].claim, claim) == 0) return 1;
    }
    return 0;
}

static int reasoning_stock_handler(const Message* msg) {
    if (msg && msg->type == MSG_NOTIFY &&
        semantic_tx_recall_is_frame(msg->data, msg->size)) {
        return semantic_tx_recall_consume(msg->data, msg->size);
    }
    return reasoning_handle_message(msg);
}

static void pump(void) {
    for (int i = 0; i < 64; i++) {
        if (kernel_poll_once(0) != 0) break;
    }
}

int main(void) {
    assert(kernel_init() == 0);
    reactor_init(reactor_module_state());
    node_bus_init();
    reasoning_init(reasoning_module_state());

    KernelModule memory_mod = {0};
    KernelModule reasoning_mod = {0};
    assert(kernel_register_module("memory", &memory_mod) >= 0);
    assert(kernel_register_module("reasoning", &reasoning_mod) >= 0);
    assert(kernel_set_module_handler("memory", memory_handler) == 0);
    assert(kernel_set_module_handler("reasoning",
                                     reasoning_stock_handler) == 0);

    /* Both nodes are adopted stock: memory declares the recall
     * ID transmit beside its report ID; reasoning declares it
     * receive beside its report ID and keeps its conclusion
     * transmit ID from the second pair. */
    NodeBusDescriptor memory_desc;
    NodeBusStockIds memory_ids;
    assert(node_bus_stock_descriptor("memory", &memory_desc,
                                     &memory_ids) == NODE_BUS_OK);
    assert(memory_desc.tx_count == 2 &&
           memory_desc.tx_ids[1] == SEMANTIC_TX_RECALL_ID);
    assert(memory_desc.rx_count == 1);
    assert(node_bus_adopt(&memory_desc, memory_handler) ==
           NODE_BUS_OK);

    NodeBusDescriptor reasoning_desc;
    NodeBusStockIds reasoning_ids;
    assert(node_bus_stock_descriptor("reasoning", &reasoning_desc,
                                     &reasoning_ids) == NODE_BUS_OK);
    assert(reasoning_desc.tx_count == 2 &&
           reasoning_desc.tx_ids[1] == 0x12001u);
    assert(reasoning_desc.rx_count == 2 &&
           reasoning_desc.rx_ids[1] == SEMANTIC_TX_RECALL_ID);
    assert(node_bus_adopt(&reasoning_desc,
                          reasoning_stock_handler) == NODE_BUS_OK);
    assert(router_lookup(router_module_state(), "memory",
                         "reasoning", "MSG_NOTIFY") == 1);

    semantic_tx_recall_reset(record_hypothesis, hypothesis_exists);
    const SemanticTxRecallCounters* c =
        semantic_tx_recall_counters();
    ReasoningState* r = reasoning_module_state();
    assert(c->published == 0 && c->hypotheses_created == 0);
    assert(r->hypothesis_count == 0);

    /* Recalled item: one unverified hypothesis at neutral
     * confidence, even though importance is 0.9. */
    assert(semantic_tx_recall_publish(
               "the kettle is on the stove",
               SEMANTIC_TX_RECALL_KIND_LTM, 0.9f, 42, 3, -1) == 0);
    pump();
    assert(c->published == 1 && c->hypotheses_created == 1);
    assert(r->hypothesis_count == 1);
    assert(strcmp(r->hypotheses[0].claim,
                  "the kettle is on the stove") == 0);
    assert(r->hypotheses[0].confidence == 0.5f);
    assert(!r->hypotheses[0].verified);

    /* Same recall again: counted duplicate, no second
     * hypothesis, existing one untouched. */
    assert(semantic_tx_recall_publish(
               "the kettle is on the stove",
               SEMANTIC_TX_RECALL_KIND_LTM, 0.9f, 42, 4, -1) == 0);
    pump();
    assert(c->duplicates == 1 && c->hypotheses_created == 1);
    assert(r->hypothesis_count == 1);

    /* A cited assertion id is provenance, not verification. */
    assert(semantic_tx_recall_publish(
               "water boils at sea level",
               SEMANTIC_TX_RECALL_KIND_STM, 0.5f, 43, 1, 7) == 0);
    pump();
    assert(c->hypotheses_created == 2);
    assert(r->hypothesis_count == 2);
    assert(!r->hypotheses[1].verified);
    assert(r->hypotheses[1].confidence == 0.5f);

    /* Rejections leave reasoning untouched and do not burn
     * their sequence: build frames by hand at the next
     * sequence (4) and break one field at a time. */
    SemanticTxRecallFrame frame;
    memset(&frame, 0, sizeof(frame));
    frame.magic = SEMANTIC_TX_RECALL_MAGIC;
    frame.version_major = SEMANTIC_TX_RECALL_MAJOR;
    frame.sequence = 4;
    memcpy(frame.content, "a corrected recall",
           sizeof("a corrected recall"));
    frame.kind = SEMANTIC_TX_RECALL_KIND_STM;
    frame.importance = 0.5f;
    frame.timestamp = 44;
    frame.access_count = 1;
    frame.source_assertion_id = -1;

    SemanticTxRecallFrame bad = frame;
    bad.version_major = SEMANTIC_TX_RECALL_MAJOR + 1;
    assert(semantic_tx_recall_consume(&bad, sizeof(bad)) == -1);
    assert(c->rejected_version == 1);

    bad = frame;
    bad.importance = NAN;
    assert(semantic_tx_recall_consume(&bad, sizeof(bad)) == -1);
    bad = frame;
    bad.kind = 9;
    assert(semantic_tx_recall_consume(&bad, sizeof(bad)) == -1);
    bad = frame;
    bad.source_assertion_id = 0;
    assert(semantic_tx_recall_consume(&bad, sizeof(bad)) == -1);
    bad = frame;
    bad.access_count = -1;
    assert(semantic_tx_recall_consume(&bad, sizeof(bad)) == -1);
    bad = frame;
    bad.content[20] = 'x'; /* smuggled past the NUL */
    assert(semantic_tx_recall_consume(&bad, sizeof(bad)) == -1);
    assert(semantic_tx_recall_consume(&frame, sizeof(frame) - 1) ==
           -1);
    assert(c->rejected_malformed == 6);
    assert(r->hypothesis_count == 2);

    /* Corrected retransmission at the same sequence is acted
     * on; its replay is then refused. */
    assert(semantic_tx_recall_consume(&frame, sizeof(frame)) == 0);
    assert(c->hypotheses_created == 3);
    assert(r->hypothesis_count == 3);
    assert(semantic_tx_recall_consume(&frame, sizeof(frame)) == -1);
    assert(c->rejected_replay == 1);
    assert(r->hypothesis_count == 3);

    /* Producer-invalid input rejects counted, nothing queued:
     * empty, overlong (>= claim bound), bad kind, NaN. */
    char overlong[SEMANTIC_TX_RECALL_CONTENT_MAX + 1];
    memset(overlong, 'a', sizeof(overlong) - 1);
    overlong[sizeof(overlong) - 1] = '\0';
    assert(semantic_tx_recall_publish(
               "", SEMANTIC_TX_RECALL_KIND_STM, 0.5f, 1, 1, -1) ==
           -1);
    assert(semantic_tx_recall_publish(
               overlong, SEMANTIC_TX_RECALL_KIND_STM, 0.5f, 1, 1,
               -1) == -1);
    assert(semantic_tx_recall_publish("x", 9, 0.5f, 1, 1, -1) ==
           -1);
    assert(semantic_tx_recall_publish(
               "x", SEMANTIC_TX_RECALL_KIND_STM, NAN, 1, 1, -1) ==
           -1);
    assert(c->publish_rejected == 4);
    pump();
    assert(r->hypothesis_count == 3);

    /* Unbound consumption fails closed and is counted. */
    semantic_tx_recall_reset(NULL, NULL);
    frame.sequence = 1;
    assert(semantic_tx_recall_consume(&frame, sizeof(frame)) == -1);
    assert(semantic_tx_recall_counters()->rejected_unbound == 1);
    assert(r->hypothesis_count == 3);

    printf("test_semantic_tx_recall: OK\n");
    return 0;
}
