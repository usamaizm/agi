#include "kernel.h"
#include "node_bus.h"
#include "reactor.h"
#include "router.h"
#include "semantic_tx_observation.h"
#include "world_model.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

/*
 * Semantic typed-TX pair sensors -> world_model: a conditioned
 * observation frame is produced, routed by declared descriptor
 * IDs, consumed by the world_model handler, and grounded as a
 * PROPOSED fact. Malformed, wrong-version, replayed, oversize,
 * and relabelled frames reject counted with the store untouched.
 * This observed exchange is distinct from assembly seed
 * corroboration: the route is learned from descriptors, and the
 * consumption counters only move when a frame actually arrives.
 */

static int sensors_seen;
static int sensors_handler(const Message* msg) {
    (void)msg;
    sensors_seen++;
    return 0;
}

static void pump(void) {
    for (int i = 0; i < 64; i++) {
        if (kernel_poll_once(0) != 0) break;
    }
}

static Observation make_obs(float value, int64_t measured_ms) {
    Observation obs;
    memset(&obs, 0, sizeof(obs));
    obs.magic = OBSERVATION_MAGIC;
    obs.seq = 1;
    obs.measured_ms = measured_ms;
    memcpy(obs.source, "port_queue_depth",
           sizeof("port_queue_depth"));
    obs.sensor_id = 7;
    obs.modality = OBS_SENSOR;
    obs.value = value;
    obs.precision = 0.9f;
    return obs;
}

int main(void) {
    assert(kernel_init() == 0);
    reactor_init(reactor_module_state());
    node_bus_init();

    KernelModule sensors_mod = {0};
    KernelModule world_mod = {0};
    assert(kernel_register_module("sensors", &sensors_mod) >= 0);
    assert(kernel_register_module("world_model", &world_mod) >= 0);
    assert(kernel_set_module_handler("sensors", sensors_handler) ==
           0);
    assert(kernel_set_module_handler("world_model",
                                     world_model_handle_message) ==
           0);

    NodeBusDescriptor sensors_desc, world_desc;
    NodeBusStockIds sensors_ids, world_ids;
    assert(node_bus_stock_descriptor("sensors", &sensors_desc,
                                     &sensors_ids) == NODE_BUS_OK);
    assert(node_bus_stock_descriptor("world_model", &world_desc,
                                     &world_ids) == NODE_BUS_OK);
    assert(sensors_desc.tx_count == 2 &&
           sensors_desc.tx_ids[1] == SEMANTIC_TX_OBSERVATION_ID);
    assert(world_desc.rx_count == 2 &&
           world_desc.rx_ids[1] == SEMANTIC_TX_OBSERVATION_ID);
    assert(node_bus_adopt(&sensors_desc, sensors_handler) ==
           NODE_BUS_OK);
    assert(node_bus_adopt(&world_desc,
                          world_model_handle_message) ==
           NODE_BUS_OK);
    /* Descriptor-learned route for the semantic ID pair. */
    assert(router_lookup(router_module_state(), "sensors",
                         "world_model", "MSG_NOTIFY") == 1);

    static KnowledgeBase kb;
    kb_init(&kb);
    semantic_tx_observation_reset(&kb);
    const SemanticTxObservationCounters* c =
        semantic_tx_observation_counters();
    assert(c->published == 0 && c->consumed == 0);

    SensorGroundingBinding binding = {"port_queue_depth",
                                      "message_bus", "queue_depth",
                                      "messages"};
    Observation obs = make_obs(3.0f, 1000);
    assert(semantic_tx_observation_publish(&binding, &obs) == 0);
    pump();
    assert(c->published == 1 && c->consumed == 1);
    assert(kb.fact_count == 1);
    assert(kb.facts[0].status == KB_FACT_PROPOSED);
    assert(strcmp(kb.facts[0].subject, "message_bus") == 0);
    assert(strcmp(kb.facts[0].predicate, "queue_depth") == 0);
    assert(strcmp(kb.facts[0].source, "sensor:port_queue_depth") == 0);

    /* Craft frames directly on the bus to exercise consumer
     * rejection: wrong major version, replayed sequence,
     * non-finite value, relabelled source, oversize payload. */
    SemanticTxObservationFrame frame;
    memset(&frame, 0, sizeof(frame));
    frame.magic = SEMANTIC_TX_OBSERVATION_MAGIC;
    frame.version_major = SEMANTIC_TX_OBSERVATION_MAJOR;
    frame.sequence = 2;
    frame.observation = make_obs(4.0f, 2000);
    memcpy(frame.sensor_name, "port_queue_depth",
           sizeof("port_queue_depth"));
    memcpy(frame.entity, "message_bus", sizeof("message_bus"));
    memcpy(frame.predicate, "queue_depth", sizeof("queue_depth"));
    memcpy(frame.unit, "messages", sizeof("messages"));

    SemanticTxObservationFrame bad = frame;
    bad.version_major = 99;
    assert(node_bus_publish("sensors", SEMANTIC_TX_OBSERVATION_ID,
                            &bad, sizeof(bad)) == NODE_BUS_OK);
    pump();
    assert(c->rejected_version == 1 && kb.fact_count == 1);

    bad = frame;
    bad.sequence = 1; /* replay of the acted-on frame */
    assert(node_bus_publish("sensors", SEMANTIC_TX_OBSERVATION_ID,
                            &bad, sizeof(bad)) == NODE_BUS_OK);
    pump();
    assert(c->rejected_replay == 1 && kb.fact_count == 1);

    bad = frame;
    bad.observation.value = NAN;
    assert(node_bus_publish("sensors", SEMANTIC_TX_OBSERVATION_ID,
                            &bad, sizeof(bad)) == NODE_BUS_OK);
    pump();
    assert(c->rejected_malformed == 1 && kb.fact_count == 1);

    bad = frame;
    memcpy(bad.observation.source, "other_sensor",
           sizeof("other_sensor"));
    /* Relabelled reading: source no longer matches the binding
     * sensor name, so the consumer rejects it counted. */
    assert(node_bus_publish("sensors", SEMANTIC_TX_OBSERVATION_ID,
                            &bad, sizeof(bad)) == NODE_BUS_OK);
    pump();
    assert(c->rejected_malformed == 2 && kb.fact_count == 1);

    /* Oversize payload claiming the ID: handler routing by
     * exact size+magic does not claim it, world_model rejects
     * it under its existing contract, store untouched. */
    unsigned char oversize[sizeof(frame) + 8];
    memset(oversize, 0, sizeof(oversize));
    memcpy(oversize, &frame, sizeof(frame));
    size_t facts_before = kb.fact_count;
    assert(node_bus_publish("sensors", SEMANTIC_TX_OBSERVATION_ID,
                            oversize, sizeof(oversize)) ==
           NODE_BUS_OK);
    pump();
    assert(kb.fact_count == facts_before);

    /* Producer-side invalid input never reaches the bus. */
    Observation nan_obs = make_obs(NAN, 3000);
    uint64_t published_before = c->published;
    assert(semantic_tx_observation_publish(&binding, &nan_obs) ==
           -1);
    assert(c->published == published_before);
    assert(c->publish_rejected == 1);

    /* Unbound consumer fails closed and counts. */
    semantic_tx_observation_reset(NULL);
    assert(semantic_tx_observation_consume(&frame, sizeof(frame)) ==
           -1);
    assert(c->rejected_unbound == 1);

    /* Untagged legacy traffic still forwards unchanged. */
    WorldModelReportMsg report;
    memset(&report, 0, sizeof(report));
    memcpy(report.name, "legacy_entity", sizeof("legacy_entity"));
    memcpy(report.type, "thing", sizeof("thing"));
    report.confidence = 0.5f;
    report.last_seen = 1;
    int entities_before =
        world_model_module_state()->entity_count;
    assert(kernel_send(-1, "world_model", &report, sizeof(report),
                       MSG_NOTIFY) == 0);
    pump();
    assert(world_model_module_state()->entity_count ==
           entities_before + 1);
    (void)sensors_seen;

    printf("test_semantic_tx_observation: OK\n");
    return 0;
}
