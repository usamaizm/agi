#include "kernel.h"
#include "node_bus.h"
#include "planning.h"
#include "reactor.h"
#include "router.h"
#include "semantic_tx_conclusion.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

/*
 * Semantic typed-TX pair reasoning -> planning: a consult
 * outcome frame is produced by the adopted reasoning node,
 * routed by declared IDs to the plug-and-play planning node,
 * and consumed fail-closed. An unverified outcome is a measured
 * knowledge gap and creates one learning plan for the subject;
 * a verified outcome is counted and creates nothing; a repeat
 * gap for a subject with an active plan is a counted duplicate.
 * Malformed, wrong-version, replayed, and oversize frames
 * reject counted with planning state untouched. Nothing is
 * accepted or promoted by this contract.
 */

static int reasoning_seen;
static int reasoning_handler(const Message* msg) {
    (void)msg;
    reasoning_seen++;
    return 0;
}

static int active_plan_exists(const char* target) {
    planning_state* ps = planning_get();
    for (int i = 0; i < ps->plan_count && i < MAX_PLANS; i++) {
        if (ps->plans[i].active &&
            ps->plans[i].status == PLAN_ACTIVE &&
            strcmp(ps->plans[i].target_word, target) == 0) {
            return 1;
        }
    }
    return 0;
}

static int planning_node_handler(const NodeBusFrame* frame,
                                 void* state) {
    (void)state;
    if (frame && frame->id == SEMANTIC_TX_CONCLUSION_ID &&
        semantic_tx_conclusion_is_frame(frame->data, frame->size)) {
        return semantic_tx_conclusion_consume(frame->data,
                                              frame->size);
    }
    return -1;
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
    planning_init();

    KernelModule reasoning_mod = {0};
    assert(kernel_register_module("reasoning", &reasoning_mod) >= 0);
    assert(kernel_set_module_handler("reasoning",
                                     reasoning_handler) == 0);

    NodeBusDescriptor reasoning_desc;
    NodeBusStockIds reasoning_ids;
    assert(node_bus_stock_descriptor("reasoning", &reasoning_desc,
                                     &reasoning_ids) == NODE_BUS_OK);
    assert(reasoning_desc.tx_count == 2 &&
           reasoning_desc.tx_ids[1] == SEMANTIC_TX_CONCLUSION_ID);
    assert(node_bus_adopt(&reasoning_desc, reasoning_handler) ==
           NODE_BUS_OK);

    /* Planning joins plug-and-play: no stock descriptor, one
     * declared RX ID, its own receiver handler. */
    static const uint32_t planning_rx[] = {
        SEMANTIC_TX_CONCLUSION_ID};
    NodeBusDescriptor planning_desc;
    memset(&planning_desc, 0, sizeof(planning_desc));
    planning_desc.name = SEMANTIC_TX_CONCLUSION_CONSUMER_NAME;
    planning_desc.version_major = NODE_BUS_PROTOCOL_MAJOR;
    planning_desc.version_minor = NODE_BUS_PROTOCOL_MINOR;
    planning_desc.rx_ids = planning_rx;
    planning_desc.rx_count = 1;
    planning_desc.capabilities = NODE_BUS_CAP_CONSUME;
    planning_desc.transport = NODE_BUS_TRANSPORT_IN_PROCESS;
    planning_desc.handler = planning_node_handler;
    assert(node_bus_register(&planning_desc) == NODE_BUS_OK);
    assert(router_lookup(router_module_state(), "reasoning",
                         "planning", "MSG_NOTIFY") == 1);

    semantic_tx_conclusion_reset(planning_create,
                                 active_plan_exists);
    const SemanticTxConclusionCounters* c =
        semantic_tx_conclusion_counters();
    assert(c->published == 0 && c->plans_created == 0);

    /* Unverified consult: one learning plan for the subject. */
    assert(semantic_tx_conclusion_publish("quasar", "is_a", "star",
                                          0, 0.0f, 0.0f, NULL,
                                          0) == 0);
    pump();
    assert(c->published == 1 && c->plans_created == 1);
    assert(planning_get()->plan_count == 1);
    assert(strcmp(planning_get()->plans[0].target_word,
                  "quasar") == 0);
    assert(planning_get()->plans[0].step_count >= 1);

    /* Same gap again: active plan exists, counted duplicate,
     * no second plan. */
    assert(semantic_tx_conclusion_publish("quasar", "is_a", "star",
                                          0, 0.2f, 0.0f, NULL,
                                          0) == 0);
    pump();
    assert(c->duplicates == 1);
    assert(planning_get()->plan_count == 1);

    /* Verified conclusion with premises: counted, no plan. */
    uint64_t premises[] = {11, 12};
    assert(semantic_tx_conclusion_publish("dog", "is_a", "mammal",
                                          1, 1.8f, 0.0f, premises,
                                          2) == 0);
    pump();
    assert(c->consumed_verified == 1);
    assert(planning_get()->plan_count == 1);

    /* Craft frames directly on the bus: wrong major version,
     * replayed sequence, non-finite support, bad verified flag,
     * oversize payload. Planning state untouched throughout. */
    SemanticTxConclusionFrame frame;
    memset(&frame, 0, sizeof(frame));
    frame.magic = SEMANTIC_TX_CONCLUSION_MAGIC;
    frame.version_major = SEMANTIC_TX_CONCLUSION_MAJOR;
    frame.sequence = 4;
    memcpy(frame.subject, "nebula", sizeof("nebula"));
    memcpy(frame.predicate, "is_a", sizeof("is_a"));
    memcpy(frame.object, "cloud", sizeof("cloud"));

    SemanticTxConclusionFrame bad = frame;
    bad.version_major = 99;
    assert(node_bus_publish("reasoning",
                            SEMANTIC_TX_CONCLUSION_ID, &bad,
                            sizeof(bad)) == NODE_BUS_OK);
    pump();
    assert(c->rejected_version == 1);
    assert(planning_get()->plan_count == 1);

    bad = frame;
    bad.sequence = 3; /* replay of the acted-on verified frame */
    assert(node_bus_publish("reasoning",
                            SEMANTIC_TX_CONCLUSION_ID, &bad,
                            sizeof(bad)) == NODE_BUS_OK);
    pump();
    assert(c->rejected_replay == 1);
    assert(planning_get()->plan_count == 1);

    bad = frame;
    bad.support = NAN;
    assert(node_bus_publish("reasoning",
                            SEMANTIC_TX_CONCLUSION_ID, &bad,
                            sizeof(bad)) == NODE_BUS_OK);
    pump();
    assert(c->rejected_malformed == 1);
    assert(planning_get()->plan_count == 1);

    bad = frame;
    bad.verified = 2;
    assert(node_bus_publish("reasoning",
                            SEMANTIC_TX_CONCLUSION_ID, &bad,
                            sizeof(bad)) == NODE_BUS_OK);
    pump();
    assert(c->rejected_malformed == 2);
    assert(planning_get()->plan_count == 1);

    /* The rejected sequence was not burned: the corrected frame
     * with the same sequence is acted on. */
    assert(node_bus_publish("reasoning",
                            SEMANTIC_TX_CONCLUSION_ID, &frame,
                            sizeof(frame)) == NODE_BUS_OK);
    pump();
    assert(c->plans_created == 2);
    assert(planning_get()->plan_count == 2);
    assert(strcmp(planning_get()->plans[1].target_word,
                  "nebula") == 0);

    unsigned char oversize[sizeof(frame) + 8];
    memset(oversize, 0, sizeof(oversize));
    memcpy(oversize, &frame, sizeof(frame));
    assert(node_bus_publish("reasoning",
                            SEMANTIC_TX_CONCLUSION_ID, oversize,
                            sizeof(oversize)) == NODE_BUS_OK);
    pump();
    assert(planning_get()->plan_count == 2);

    /* Producer-side invalid input never reaches the bus. */
    uint64_t published_before = c->published;
    assert(semantic_tx_conclusion_publish("", "is_a", "star", 0,
                                          0.0f, 0.0f, NULL,
                                          0) == -1);
    assert(semantic_tx_conclusion_publish("x", "is_a", "star", 0,
                                          NAN, 0.0f, NULL,
                                          0) == -1);
    assert(c->published == published_before);
    assert(c->publish_rejected == 2);

    /* Unbound consumer fails closed and counts. */
    semantic_tx_conclusion_reset(NULL, NULL);
    frame.sequence = 9;
    assert(semantic_tx_conclusion_consume(&frame,
                                          sizeof(frame)) == -1);
    assert(c->rejected_unbound == 1);
    assert(planning_get()->plan_count == 2);
    (void)reasoning_seen;

    printf("test_semantic_tx_conclusion: OK\n");
    return 0;
}
