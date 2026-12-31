#include "kernel.h"
#include "node_bus.h"
#include "reactor.h"
#include "router.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

/*
 * Plug-and-play node bus: modules that are not among the 269 stock
 * registry entries join by descriptor, are discovered, arbitrate
 * by message ID, and exchange frames with no pre-wired handler
 * table. Legacy-format modules join through the adapter, and the
 * only transport bridge exercised is the software loopback mock —
 * no hardware transport is claimed.
 */

typedef struct {
    uint32_t ids[160];
    char payloads[160][16];
    char senders[160][32];
    int count;
} Recorder;

static int record_handler(const NodeBusFrame* frame, void* state) {
    Recorder* rec = (Recorder*)state;
    assert(frame != NULL);
    assert(rec->count < 160);
    rec->ids[rec->count] = frame->id;
    size_t copy = frame->size < sizeof(rec->payloads[0]) - 1
                      ? frame->size
                      : sizeof(rec->payloads[0]) - 1;
    memcpy(rec->payloads[rec->count], frame->data, copy);
    rec->payloads[rec->count][copy] = '\0';
    strcpy(rec->senders[rec->count], frame->sender);
    rec->count++;
    return strcmp(rec->payloads[rec->count - 1], "bad") == 0 ? -1 : 0;
}

typedef struct {
    uint16_t ids[16];
    char payloads[16][16];
    int count;
} LegacyRecorder;

static int legacy_record_handler(uint16_t id, const unsigned char* data,
                                 size_t size, void* context) {
    LegacyRecorder* rec = (LegacyRecorder*)context;
    assert(rec->count < 16);
    rec->ids[rec->count] = id;
    size_t copy = size < sizeof(rec->payloads[0]) - 1
                      ? size
                      : sizeof(rec->payloads[0]) - 1;
    memcpy(rec->payloads[rec->count], data, copy);
    rec->payloads[rec->count][copy] = '\0';
    rec->count++;
    return 0;
}

/* Software loopback bridge mock: translates a frame received on
 * its inbound ID back onto the bus on its outbound ID, the way a
 * real transport bridge would translate wire frames. It touches
 * no hardware and is labelled loopback in its descriptor. */
static int loopback_bridge_handler(const NodeBusFrame* frame, void* state) {
    (void)state;
    return node_bus_publish("loopback_bridge", 0x700, frame->data,
                            frame->size);
}

static int stock_seen;
static char stock_payload[16];
static int stock_capture_handler(const Message* msg) {
    stock_seen++;
    size_t copy = msg->size < sizeof(stock_payload) - 1
                      ? msg->size
                      : sizeof(stock_payload) - 1;
    memcpy(stock_payload, msg->data, copy);
    stock_payload[copy] = '\0';
    return 0;
}

static NodeBusDescriptor descriptor(const char* name,
                                    const uint32_t* tx, size_t tx_count,
                                    const uint32_t* rx, size_t rx_count,
                                    NodeBusHandler handler, void* state) {
    NodeBusDescriptor desc = {0};
    desc.name = name;
    desc.version_major = NODE_BUS_PROTOCOL_MAJOR;
    desc.version_minor = NODE_BUS_PROTOCOL_MINOR;
    desc.tx_ids = tx;
    desc.tx_count = tx_count;
    desc.rx_ids = rx;
    desc.rx_count = rx_count;
    desc.transport = NODE_BUS_TRANSPORT_IN_PROCESS;
    desc.handler = handler;
    desc.state = state;
    return desc;
}

int main(void) {
    /* Registration before kernel_init fails closed, recorded. */
    node_bus_init();
    static const uint32_t early_tx[] = {0x100};
    NodeBusDescriptor early = descriptor("early_node", early_tx, 1,
                                         NULL, 0, NULL, NULL);
    assert(node_bus_register(&early) == NODE_BUS_ERR_FULL);
    assert(node_bus_stats()->rejected_registrations == 1);
    assert(node_bus_count() == 0);

    assert(kernel_init() == 0);
    reactor_init(reactor_module_state());
    node_bus_init();

    /* A stock module already owns its port; a node cannot take
     * the name, exactly as it cannot collide with any of the 269. */
    KernelModule stock = {0};
    assert(kernel_register_module("cognition", &stock) >= 0);
    NodeBusDescriptor squatter = descriptor("cognition", early_tx, 1,
                                            NULL, 0, NULL, NULL);
    assert(node_bus_register(&squatter) == NODE_BUS_ERR_DUPLICATE);

    /* Two unknown modules, in no registry or handler table, join
     * purely by presenting descriptors. lidar_front also receives
     * its own transmit ID type from others (tx/rx overlap is
     * allowed); it must never receive its own frames. */
    Recorder lidar_rec = {0};
    Recorder planner_rec = {0};
    static const uint32_t lidar_tx[] = {0x100, 0x300};
    static const uint32_t lidar_rx[] = {0x100, 0x200};
    static const uint32_t planner_tx[] = {0x200};
    static const uint32_t planner_rx[] = {0x100, 0x300};
    NodeBusDescriptor lidar = descriptor("lidar_front", lidar_tx, 2,
                                         lidar_rx, 2, record_handler,
                                         &lidar_rec);
    lidar.version_minor = 9; /* newer minor negotiates down */
    NodeBusDescriptor planner = descriptor("planner_ext", planner_tx, 1,
                                           planner_rx, 2, record_handler,
                                           &planner_rec);
    assert(node_bus_register(&lidar) == NODE_BUS_OK);
    assert(node_bus_register(&planner) == NODE_BUS_OK);
    assert(kernel_module_count() == 3); /* stock + 2 joined nodes */
    assert(kernel_get_port("lidar_front") >= 0);

    /* Discovery: enumeration, lookup, producer, receiver count. */
    NodeBusNodeInfo info;
    assert(node_bus_count() == 2);
    assert(node_bus_discover(0, &info) == NODE_BUS_OK);
    assert(strcmp(info.name, "lidar_front") == 0);
    assert(info.negotiated_minor == NODE_BUS_PROTOCOL_MINOR);
    assert(info.legacy == 0);
    assert((info.capabilities & NODE_BUS_CAP_PRODUCE) != 0);
    assert((info.capabilities & NODE_BUS_CAP_CONSUME) != 0);
    assert(node_bus_find("planner_ext", &info) == NODE_BUS_OK);
    assert(info.tx_count == 1 && info.tx_ids[0] == 0x200);
    assert(node_bus_producer_of(0x100, &info) == NODE_BUS_OK);
    assert(strcmp(info.name, "lidar_front") == 0);
    assert(node_bus_producer_of(0x999, &info) == NODE_BUS_ERR_NOT_FOUND);
    assert(node_bus_receiver_count(0x100) == 2);
    assert(node_bus_find("no_such_node", &info) == NODE_BUS_ERR_NOT_FOUND);

    /* Arbitration: lowest ID wins regardless of publish order;
     * equal IDs keep publish order. Delivery is by ID to every
     * declaring receiver except the sender. */
    assert(node_bus_publish("lidar_front", 0x300, "c", 2) == NODE_BUS_OK);
    assert(node_bus_publish("lidar_front", 0x100, "a1", 3) == NODE_BUS_OK);
    assert(node_bus_publish("lidar_front", 0x100, "a2", 3) == NODE_BUS_OK);
    assert(node_bus_pending_count() == 3);
    assert(node_bus_dispatch_all(10) == 3);
    assert(kernel_poll_once(0) == 0);
    assert(planner_rec.count == 3);
    assert(planner_rec.ids[0] == 0x100 && strcmp(planner_rec.payloads[0], "a1") == 0);
    assert(planner_rec.ids[1] == 0x100 && strcmp(planner_rec.payloads[1], "a2") == 0);
    assert(planner_rec.ids[2] == 0x300 && strcmp(planner_rec.payloads[2], "c") == 0);
    assert(strcmp(planner_rec.senders[0], "lidar_front") == 0);
    assert(lidar_rec.count == 0); /* never its own frames */

    assert(node_bus_publish("planner_ext", 0x200, "go", 3) == NODE_BUS_OK);
    assert(node_bus_dispatch_all(10) == 1);
    assert(kernel_poll_once(0) == 0);
    assert(lidar_rec.count == 1 && lidar_rec.ids[0] == 0x200);
    assert(strcmp(lidar_rec.senders[0], "planner_ext") == 0);

    /* Handler rejection is recorded, not swallowed. */
    unsigned long rejections_before = node_bus_stats()->handler_rejections;
    assert(node_bus_publish("lidar_front", 0x100, "bad", 4) == NODE_BUS_OK);
    assert(node_bus_dispatch_all(10) == 1);
    assert(kernel_poll_once(0) == 0);
    assert(node_bus_stats()->handler_rejections == rejections_before + 1);
    assert(node_bus_find("planner_ext", &info) == NODE_BUS_OK);
    assert(info.handler_rejections == 1);
    assert(info.received == 3);

    /* Unknown messages fail closed and are recorded: an ID the
     * sender never declared, and an untagged direct send that
     * tries to bypass the bus. */
    unsigned long unknown_before = node_bus_stats()->unknown_messages;
    assert(node_bus_publish("lidar_front", 0x999, "x", 2) ==
           NODE_BUS_ERR_UNKNOWN_MESSAGE);
    assert(node_bus_pending_count() == 0);
    int planner_before = planner_rec.count;
    assert(kernel_send(-1, "planner_ext", "x", 2, MSG_NOTIFY) == 0);
    assert(kernel_poll_once(0) == 0);
    assert(planner_rec.count == planner_before);
    assert(node_bus_stats()->unknown_messages == unknown_before + 2);
    assert(node_bus_stats()->last_reject_reason ==
           NODE_BUS_ERR_UNKNOWN_MESSAGE);

    /* A declared ID nobody receives is also fail-closed. The
     * node can unplug and a later node reuse its name and ID. */
    static const uint32_t orphan_tx[] = {0x400};
    NodeBusDescriptor orphan = descriptor("orphan_tx", orphan_tx, 1,
                                          NULL, 0, NULL, NULL);
    assert(node_bus_register(&orphan) == NODE_BUS_OK);
    assert(node_bus_publish("orphan_tx", 0x400, "x", 2) ==
           NODE_BUS_ERR_NO_RECEIVER);
    assert(node_bus_unregister("orphan_tx") == NODE_BUS_OK);
    assert(node_bus_unregister("orphan_tx") == NODE_BUS_ERR_NOT_FOUND);
    assert(node_bus_register(&orphan) == NODE_BUS_OK);
    assert(node_bus_unregister("orphan_tx") == NODE_BUS_OK);

    /* Duplicate, conflict, version, and malformed descriptors
     * reject without disturbing the incumbents. */
    assert(node_bus_register(&lidar) == NODE_BUS_ERR_DUPLICATE);
    NodeBusDescriptor conflict = descriptor("lidar_clone", lidar_tx, 1,
                                            NULL, 0, NULL, NULL);
    assert(node_bus_register(&conflict) == NODE_BUS_ERR_CONFLICT);
    assert(node_bus_stats()->last_rejected_id == 0x100);
    NodeBusDescriptor future = descriptor("future_node", orphan_tx, 1,
                                          NULL, 0, NULL, NULL);
    future.version_major = NODE_BUS_PROTOCOL_MAJOR + 1;
    assert(node_bus_register(&future) == NODE_BUS_ERR_VERSION);
    NodeBusDescriptor bad_cap = descriptor("bad_cap", orphan_tx, 1,
                                           NULL, 0, NULL, NULL);
    bad_cap.capabilities = 1u << 9;
    assert(node_bus_register(&bad_cap) == NODE_BUS_ERR_INVALID);
    NodeBusDescriptor bad_name = descriptor("Bad Name", orphan_tx, 1,
                                            NULL, 0, NULL, NULL);
    assert(node_bus_register(&bad_name) == NODE_BUS_ERR_INVALID);
    static const uint32_t zero_id[] = {0};
    NodeBusDescriptor bad_id = descriptor("bad_id", zero_id, 1,
                                          NULL, 0, NULL, NULL);
    assert(node_bus_register(&bad_id) == NODE_BUS_ERR_INVALID);
    static const uint32_t dup_ids[] = {0x500, 0x500};
    NodeBusDescriptor dup = descriptor("dup_ids", dup_ids, 2,
                                       NULL, 0, NULL, NULL);
    assert(node_bus_register(&dup) == NODE_BUS_ERR_INVALID);
    NodeBusDescriptor serial = descriptor("serial_node", orphan_tx, 1,
                                          NULL, 0, NULL, NULL);
    serial.transport = NODE_BUS_TRANSPORT_SERIAL;
    assert(node_bus_register(&serial) ==
           NODE_BUS_ERR_TRANSPORT_UNAVAILABLE);
    assert(node_bus_count() == 2);

    /* Legacy module joins ad hoc through the adapter: old
     * descriptor in, translated frames both ways, stock and
     * native nodes untouched. */
    LegacyRecorder legacy_rec = {0};
    NodeBusLegacyDescriptor legacy = {0};
    strcpy(legacy.name, "old_sensor");
    legacy.protocol_version = 0;
    legacy.tx_id = 0x050;
    legacy.rx_id = 0x060;
    legacy.transport = NODE_BUS_TRANSPORT_IN_PROCESS;
    legacy.handler = legacy_record_handler;
    legacy.context = &legacy_rec;
    assert(node_bus_register_legacy(&legacy) == NODE_BUS_OK);
    assert(node_bus_find("old_sensor", &info) == NODE_BUS_OK);
    assert(info.legacy == 1 && info.version_major == 0);
    assert((info.capabilities & NODE_BUS_CAP_LEGACY_ADAPTER) != 0);
    assert(info.tx_count == 1 && info.tx_ids[0] == 0x050);

    Recorder peer_rec = {0};
    static const uint32_t peer_tx[] = {0x060};
    static const uint32_t peer_rx[] = {0x050};
    NodeBusDescriptor peer = descriptor("legacy_peer", peer_tx, 1,
                                        peer_rx, 1, record_handler,
                                        &peer_rec);
    assert(node_bus_register(&peer) == NODE_BUS_OK);

    assert(node_bus_publish_legacy("old_sensor", 0x050, "old!", 5) ==
           NODE_BUS_OK);
    assert(node_bus_dispatch_all(10) == 1);
    assert(kernel_poll_once(0) == 0);
    assert(peer_rec.count == 1 && peer_rec.ids[0] == 0x050);
    assert(strcmp(peer_rec.payloads[0], "old!") == 0);
    assert(strcmp(peer_rec.senders[0], "old_sensor") == 0);

    assert(node_bus_publish("legacy_peer", 0x060, "new!", 5) == NODE_BUS_OK);
    assert(node_bus_dispatch_all(10) == 1);
    assert(kernel_poll_once(0) == 0);
    assert(legacy_rec.count == 1 && legacy_rec.ids[0] == 0x060);
    assert(strcmp(legacy_rec.payloads[0], "new!") == 0);

    /* Legacy limits are enforced, never truncated through: an
     * oversize frame to the legacy module is rejected at its
     * adapter, and the legacy module cannot publish oversize. */
    unknown_before = node_bus_stats()->unknown_messages;
    assert(node_bus_publish("legacy_peer", 0x060, "123456789", 10) ==
           NODE_BUS_OK);
    assert(node_bus_dispatch_all(10) == 1);
    assert(kernel_poll_once(0) == 0);
    assert(legacy_rec.count == 1);
    assert(node_bus_stats()->unknown_messages == unknown_before + 1);
    assert(node_bus_publish_legacy("old_sensor", 0x050, "123456789", 10) ==
           NODE_BUS_ERR_INVALID);
    assert(node_bus_publish_legacy("legacy_peer", 0x060, "x", 2) ==
           NODE_BUS_ERR_INVALID);

    /* Incompatible legacy versions and malformed legacy
     * descriptors reject fail-closed, recorded. */
    NodeBusLegacyDescriptor legacy_future = legacy;
    strcpy(legacy_future.name, "future_legacy");
    legacy_future.protocol_version = 99;
    legacy_future.tx_id = 0x070;
    legacy_future.rx_id = 0;
    legacy_future.handler = NULL;
    assert(node_bus_register_legacy(&legacy_future) == NODE_BUS_ERR_VERSION);
    assert(node_bus_stats()->last_reject_reason == NODE_BUS_ERR_VERSION);
    legacy_future.protocol_version = 1;
    assert(node_bus_register_legacy(&legacy_future) == NODE_BUS_ERR_VERSION);
    legacy_future.protocol_version = 0;
    legacy_future.tx_id = 0x800; /* beyond the 11-bit legacy format */
    assert(node_bus_register_legacy(&legacy_future) == NODE_BUS_ERR_INVALID);
    legacy_future.tx_id = 0x070;
    legacy_future.name[20] = 'x'; /* garbage after the terminator */
    assert(node_bus_register_legacy(&legacy_future) == NODE_BUS_ERR_INVALID);
    NodeBusLegacyDescriptor legacy_sata = legacy;
    strcpy(legacy_sata.name, "sata_legacy");
    legacy_sata.tx_id = 0x071;
    legacy_sata.rx_id = 0;
    legacy_sata.handler = NULL;
    legacy_sata.transport = NODE_BUS_TRANSPORT_SATA;
    assert(node_bus_register_legacy(&legacy_sata) ==
           NODE_BUS_ERR_TRANSPORT_UNAVAILABLE);

    /* Explicit, safe probing: only the software loopback bridge
     * can pass, only with the expected identity. Hardware
     * transports report unavailable; nothing is probed blindly. */
    unsigned long probes_before = node_bus_stats()->probes_rejected;
    assert(node_bus_transport_probe(NODE_BUS_TRANSPORT_LOOPBACK, 0x1234) ==
           NODE_BUS_ERR_INVALID);
    assert(node_bus_transport_probe(NODE_BUS_TRANSPORT_LOOPBACK,
                                    NODE_BUS_LOOPBACK_IDENTITY) ==
           NODE_BUS_OK);
    assert(node_bus_transport_probe(NODE_BUS_TRANSPORT_SERIAL,
                                    NODE_BUS_LOOPBACK_IDENTITY) ==
           NODE_BUS_ERR_TRANSPORT_UNAVAILABLE);
    assert(node_bus_transport_probe(NODE_BUS_TRANSPORT_PATA,
                                    NODE_BUS_LOOPBACK_IDENTITY) ==
           NODE_BUS_ERR_TRANSPORT_UNAVAILABLE);
    assert(node_bus_transport_probe(NODE_BUS_TRANSPORT_PS2,
                                    NODE_BUS_LOOPBACK_IDENTITY) ==
           NODE_BUS_ERR_TRANSPORT_UNAVAILABLE);
    assert(node_bus_stats()->probes_rejected == probes_before + 4);

    /* The loopback bridge is itself a bus module: its descriptor
     * declares transport and capabilities, and it translates
     * frames between its inbound and outbound IDs. */
    static const uint32_t bridge_tx[] = {0x700};
    static const uint32_t bridge_rx[] = {0x701};
    NodeBusDescriptor bridge = descriptor("loopback_bridge", bridge_tx, 1,
                                          bridge_rx, 1,
                                          loopback_bridge_handler, NULL);
    bridge.transport = NODE_BUS_TRANSPORT_LOOPBACK;
    bridge.capabilities = NODE_BUS_CAP_LOOPBACK;
    assert(node_bus_register(&bridge) == NODE_BUS_OK);
    assert(node_bus_find("loopback_bridge", &info) == NODE_BUS_OK);
    assert(info.transport == NODE_BUS_TRANSPORT_LOOPBACK);
    assert((info.capabilities & NODE_BUS_CAP_LOOPBACK) != 0);

    Recorder bridge_peer_rec = {0};
    static const uint32_t bridge_peer_tx[] = {0x701};
    static const uint32_t bridge_peer_rx[] = {0x700};
    NodeBusDescriptor bridge_peer = descriptor("bridge_peer",
                                               bridge_peer_tx, 1,
                                               bridge_peer_rx, 1,
                                               record_handler,
                                               &bridge_peer_rec);
    assert(node_bus_register(&bridge_peer) == NODE_BUS_OK);
    assert(node_bus_publish("bridge_peer", 0x701, "ping", 5) == NODE_BUS_OK);
    /* The kernel poll arbitrates the frame, the bridge translates +
     * republishes during the drain, and the republished frame is
     * arbitrated and handled in a later causal round of the same
     * poll — no manual dispatch step remains. */
    assert(kernel_poll_once(0) == 0);
    assert(node_bus_pending_count() == 0);
    assert(node_bus_dispatch_all(10) == 0);
    assert(bridge_peer_rec.count == 1);
    assert(bridge_peer_rec.ids[0] == 0x700);
    assert(strcmp(bridge_peer_rec.payloads[0], "ping") == 0);
    assert(strcmp(bridge_peer_rec.senders[0], "loopback_bridge") == 0);

    /* A full receiver mailbox blocks arbitration without losing
     * or partially delivering the frame; it dispatches on retry. */
    Recorder flood_rec = {0};
    static const uint32_t flood_tx[] = {0x800};
    static const uint32_t flood_rx[] = {0x800};
    NodeBusDescriptor flood_sender = descriptor("flood_tx", flood_tx, 1,
                                                NULL, 0, NULL, NULL);
    NodeBusDescriptor flood_receiver = descriptor("flood_rx", NULL, 0,
                                                  flood_rx, 1,
                                                  record_handler,
                                                  &flood_rec);
    assert(node_bus_register(&flood_sender) == NODE_BUS_OK);
    assert(node_bus_register(&flood_receiver) == NODE_BUS_OK);
    for (int i = 0; i < MAX_MESSAGES; i++) {
        assert(node_bus_publish("flood_tx", 0x800, "f", 2) == NODE_BUS_OK);
    }
    assert(node_bus_dispatch_all(MAX_MESSAGES) == MAX_MESSAGES);
    assert(node_bus_publish("flood_tx", 0x800, "f", 2) == NODE_BUS_OK);
    assert(node_bus_dispatch_one() == NODE_BUS_ERR_BLOCKED);
    assert(node_bus_pending_count() == 1);
    assert(node_bus_stats()->arbitration_blocked == 1);
    /* One poll drains the full mailbox, then the next causal round
     * retries the blocked frame and handles it — still no loss, no
     * partial delivery, and no manual dispatch step. */
    assert(kernel_poll_once(0) == 0);
    assert(flood_rec.count == MAX_MESSAGES + 1);
    assert(node_bus_pending_count() == 0);
    assert(node_bus_dispatch_one() == 0);

    /* Unplugging a sender with a pending frame drops the frame
     * fail-closed at dispatch; replugging reuses the freed ID. */
    Recorder temp_rec = {0};
    static const uint32_t temp_tx[] = {0x900};
    static const uint32_t temp_rx[] = {0x900};
    NodeBusDescriptor temp_sender = descriptor("temp_tx", temp_tx, 1,
                                               NULL, 0, NULL, NULL);
    NodeBusDescriptor temp_receiver = descriptor("temp_rx", NULL, 0,
                                                 temp_rx, 1,
                                                 record_handler, &temp_rec);
    assert(node_bus_register(&temp_sender) == NODE_BUS_OK);
    assert(node_bus_register(&temp_receiver) == NODE_BUS_OK);
    assert(node_bus_publish("temp_tx", 0x900, "t", 2) == NODE_BUS_OK);
    assert(node_bus_unregister("temp_tx") == NODE_BUS_OK);
    assert(node_bus_dispatch_one() == NODE_BUS_ERR_UNKNOWN_MESSAGE);
    assert(node_bus_pending_count() == 0);
    assert(kernel_poll_once(0) == 0);
    assert(temp_rec.count == 0);
    assert(node_bus_register(&temp_sender) == NODE_BUS_OK);
    assert(node_bus_publish("temp_tx", 0x900, "t", 2) == NODE_BUS_OK);
    assert(node_bus_dispatch_all(10) == 1);
    assert(kernel_poll_once(0) == 0);
    assert(temp_rec.count == 1);

    /* Stock adoption (slice 1): the simulated stock module
     * "cognition" adopts onto its existing port, receive-only.
     * Count moves live; no second port appears. */
    int count_before_adopt = node_bus_count();
    int ports_before_adopt = kernel_module_count();
    static const uint32_t stock_rx[] = {0x10000};
    NodeBusDescriptor stock_desc = descriptor("cognition", NULL, 0,
                                              stock_rx, 1, NULL, NULL);
    assert(node_bus_adopt(&stock_desc, stock_capture_handler) == NODE_BUS_OK);
    assert(node_bus_count() == count_before_adopt + 1);
    assert(node_bus_adopted_count() == 1);
    assert(kernel_module_count() == ports_before_adopt);
    assert(node_bus_find("cognition", &info) == NODE_BUS_OK);
    assert(info.adopted == 1 && info.rx_count == 1 && info.tx_count == 0);
    assert(node_bus_receiver_count(0x10000) == 1);
    /* Re-adopt and register both collide with the adopted node. */
    assert(node_bus_adopt(&stock_desc, stock_capture_handler) ==
           NODE_BUS_ERR_DUPLICATE);
    assert(node_bus_register(&squatter) == NODE_BUS_ERR_DUPLICATE);
    /* Adopting a module with no stock port fails closed. */
    NodeBusDescriptor ghost = descriptor("ghost_stock", NULL, 0,
                                         stock_rx, 1, NULL, NULL);
    assert(node_bus_adopt(&ghost, stock_capture_handler) ==
           NODE_BUS_ERR_NOT_FOUND);
    /* A joined producer publishes the stock report ID; the shim
     * validates and forwards to the stock handler. */
    static const uint32_t reporter_tx[] = {0x10000};
    NodeBusDescriptor reporter = descriptor("reporter", reporter_tx, 1,
                                            NULL, 0, NULL, NULL);
    assert(node_bus_register(&reporter) == NODE_BUS_OK);
    /* Joining learns the declared route to the adopted receiver. */
    assert(router_lookup(router_module_state(), "reporter", "cognition",
                         "MSG_NOTIFY") == 1);
    assert(node_bus_producer_of(0x10000, &info) == NODE_BUS_OK);
    assert(strcmp(info.name, "reporter") == 0);
    assert(node_bus_publish("reporter", 0x10000, "report", 7) == NODE_BUS_OK);
    assert(node_bus_dispatch_all(10) == 1);
    assert(kernel_poll_once(0) == 0);
    assert(stock_seen == 1 && strcmp(stock_payload, "report") == 0);
    /* Untagged stock traffic forwards through the shim unchanged. */
    assert(kernel_send(-1, "cognition", "direct", 7, MSG_NOTIFY) == 0);
    assert(kernel_poll_once(0) == 0);
    assert(stock_seen == 2 && strcmp(stock_payload, "direct") == 0);
    /* Detach restores the stock handler, drops the descriptor,
     * and keeps the port; count moves back down. */
    assert(node_bus_detach("reporter") == NODE_BUS_ERR_INVALID);
    assert(node_bus_detach("cognition") == NODE_BUS_OK);
    /* Detach retires the route the adoption declared. */
    assert(router_lookup(router_module_state(), "reporter", "cognition",
                         "MSG_NOTIFY") == -1);
    assert(node_bus_adopted_count() == 0);
    assert(node_bus_find("cognition", &info) == NODE_BUS_ERR_NOT_FOUND);
    assert(kernel_get_port("cognition") >= 0);
    assert(kernel_send(-1, "cognition", "after", 6, MSG_NOTIFY) == 0);
    assert(kernel_poll_once(0) == 0);
    assert(stock_seen == 3 && strcmp(stock_payload, "after") == 0);
    assert(node_bus_stats()->adopted == 1);
    assert(node_bus_stats()->detached == 1);
    /* Re-adopt, then unregister means detach for adopted nodes.
     * Adopting while the producer is present learns the route;
     * unregister-as-detach retires it again. */
    assert(node_bus_adopt(&stock_desc, stock_capture_handler) == NODE_BUS_OK);
    assert(router_lookup(router_module_state(), "reporter", "cognition",
                         "MSG_NOTIFY") == 1);
    assert(node_bus_unregister("cognition") == NODE_BUS_OK);
    assert(router_lookup(router_module_state(), "reporter", "cognition",
                         "MSG_NOTIFY") == -1);
    assert(node_bus_adopted_count() == 0);
    assert(kernel_get_port("cognition") >= 0);

    /* Generated stock descriptors: all 64 necessary adopted
     * nodes get a
     * unique typed TX ID and receive ID from the canonical order;
     * generation is pure and fail-closed. */
    {
        uint32_t seen_tx[NODE_BUS_STOCK_DESCRIPTOR_COUNT];
        uint32_t seen_rx[NODE_BUS_STOCK_DESCRIPTOR_COUNT];
        for (size_t i = 0; i < NODE_BUS_STOCK_DESCRIPTOR_COUNT; i++) {
            NodeBusDescriptor gen;
            NodeBusStockIds gen_ids;
            assert(node_bus_stock_descriptor_at(i, &gen, &gen_ids) ==
                   NODE_BUS_OK);
            assert(gen.name != NULL);
            /* Three semantic pairs declare a second TX ID
             * (sensors, reasoning, memory); two stock RX second
             * IDs (world_model, reasoning; planning joins
             * plug-and-play). Reasoning is in two pairs. */
            assert(gen.tx_count ==
                   ((strcmp(gen.name, "sensors") == 0 ||
                     strcmp(gen.name, "reasoning") == 0 ||
                     strcmp(gen.name, "memory") == 0)
                        ? 2u
                        : 1u));
            assert(gen.rx_count ==
                   ((strcmp(gen.name, "world_model") == 0 ||
                     strcmp(gen.name, "reasoning") == 0)
                        ? 2u
                        : 1u));
            if (strcmp(gen.name, "sensors") == 0) {
                assert(gen.tx_ids[1] == 0x12000u);
            }
            if (strcmp(gen.name, "reasoning") == 0) {
                assert(gen.tx_ids[1] == 0x12001u);
                assert(gen.rx_ids[1] == 0x12002u);
            }
            if (strcmp(gen.name, "memory") == 0) {
                assert(gen.tx_ids[1] == 0x12002u);
            }
            if (strcmp(gen.name, "world_model") == 0) {
                assert(gen.rx_ids[1] == 0x12000u);
            }
            assert(gen.tx_ids == gen_ids.tx_ids &&
                   gen.rx_ids == gen_ids.rx_ids);
            assert(gen_ids.tx_ids[0] == NODE_BUS_STOCK_TX_BASE + i);
            assert(gen_ids.rx_ids[0] == NODE_BUS_STOCK_RX_BASE + i);
            assert(gen.capabilities ==
                   (NODE_BUS_CAP_PRODUCE | NODE_BUS_CAP_CONSUME));
            assert(gen.handler == NULL && gen.state == NULL &&
                   gen.run == NULL);
            seen_tx[i] = gen_ids.tx_ids[0];
            seen_rx[i] = gen_ids.rx_ids[0];
            for (size_t j = 0; j < i; j++) {
                assert(seen_tx[j] != seen_tx[i]);
                assert(seen_rx[j] != seen_rx[i]);
            }
            /* By-name generation agrees with by-index. */
            NodeBusDescriptor by_name;
            NodeBusStockIds by_name_ids;
            assert(node_bus_stock_descriptor(gen.name, &by_name,
                                             &by_name_ids) ==
                   NODE_BUS_OK);
            assert(by_name_ids.tx_ids[0] == gen_ids.tx_ids[0] &&
                   by_name_ids.rx_ids[0] == gen_ids.rx_ids[0]);
        }
        /* Fail-closed generation leaves outputs untouched. */
        NodeBusDescriptor untouched;
        NodeBusStockIds untouched_ids = {{0xdeadbeefu, 0}, {0xcafebabeu, 0}};
        memset(&untouched, 0x5a, sizeof(untouched));
        assert(node_bus_stock_descriptor_at(
                   NODE_BUS_STOCK_DESCRIPTOR_COUNT, &untouched,
                   &untouched_ids) == NODE_BUS_ERR_NOT_FOUND);
        assert(untouched_ids.tx_ids[0] == 0xdeadbeefu &&
               untouched_ids.rx_ids[0] == 0xcafebabeu);
        assert(((unsigned char*)&untouched)[0] == 0x5a);
        /* Partition boundaries: last necessary module and the
         * first non-necessary name. */
        {
            NodeBusDescriptor last;
            NodeBusStockIds last_ids;
            assert(NODE_BUS_STOCK_DESCRIPTOR_COUNT == 64u);
            assert(node_bus_stock_descriptor("errors", &last,
                                             &last_ids) ==
                   NODE_BUS_OK);
            assert(last_ids.rx_ids[0] == 0x1003fu &&
                   last_ids.tx_ids[0] == 0x1103fu);
            assert(node_bus_stock_descriptor("error", &last,
                                             &last_ids) ==
                   NODE_BUS_OK);
            assert(last_ids.rx_ids[0] == 0x1003eu &&
                   last_ids.tx_ids[0] == 0x1103eu);
        }
        assert(node_bus_stock_descriptor("not_a_stock_node",
                                         &untouched, &untouched_ids) ==
               NODE_BUS_ERR_NOT_FOUND);
        assert(node_bus_stock_descriptor(NULL, &untouched,
                                         &untouched_ids) ==
               NODE_BUS_ERR_INVALID);
        assert(node_bus_stock_descriptor_at(0, NULL, &untouched_ids) ==
               NODE_BUS_ERR_INVALID);
        assert(node_bus_stock_descriptor_at(0, &untouched, NULL) ==
               NODE_BUS_ERR_INVALID);
        assert(untouched_ids.tx_ids[0] == 0xdeadbeefu);
    }

    /* Adopting through a generated descriptor claims the typed
     * TX identity fail-closed: a second producer for the same TX
     * ID rejects CONFLICT, publishing the TX ID with no declared
     * receiver (none adopted in this isolated test) rejects
     * NO_RECEIVER, an undeclared ID rejects
     * UNKNOWN_MESSAGE, and untagged stock traffic still forwards
     * unchanged (no enforcement flip). */
    {
        NodeBusDescriptor gen;
        NodeBusStockIds gen_ids;
        assert(node_bus_stock_descriptor("cognition", &gen, &gen_ids) ==
               NODE_BUS_OK);
        assert(gen_ids.tx_ids[0] == 0x11007u && gen_ids.rx_ids[0] == 0x10007u);
        assert(node_bus_adopt(&gen, stock_capture_handler) ==
               NODE_BUS_OK);
        assert(node_bus_find("cognition", &info) == NODE_BUS_OK);
        assert(info.tx_count == 1 && info.tx_ids[0] == 0x11007u);
        assert(info.rx_count == 1 && info.rx_ids[0] == 0x10007u);
        assert(node_bus_producer_of(0x11007u, &info) == NODE_BUS_OK);
        assert(strcmp(info.name, "cognition") == 0);
        static const uint32_t claim_tx[] = {0x11007u};
        NodeBusDescriptor claimer = descriptor("tx_claimer", claim_tx, 1,
                                               NULL, 0, NULL, NULL);
        assert(node_bus_register(&claimer) == NODE_BUS_ERR_CONFLICT);
        assert(node_bus_publish("cognition", 0x11007u, "typed", 6) ==
               NODE_BUS_ERR_NO_RECEIVER);
        assert(node_bus_publish("cognition", 0x11008u, "typed", 6) ==
               NODE_BUS_ERR_UNKNOWN_MESSAGE);
        int seen_before = stock_seen;
        assert(kernel_send(-1, "cognition", "direct", 7,
                           MSG_NOTIFY) == 0);
        assert(kernel_poll_once(0) == 0);
        assert(stock_seen == seen_before + 1);
        /* Detach releases the TX claim for a future producer. */
        assert(node_bus_detach("cognition") == NODE_BUS_OK);
        assert(node_bus_register(&claimer) == NODE_BUS_OK);
        assert(node_bus_unregister("tx_claimer") == NODE_BUS_OK);
    }

    /* Typed TX traffic: adopted goal announces accepted local
     * messages on its stock TX ID; adopted cognition declares
     * that ID and its shim validates/counts the report without
     * forwarding telemetry to the stock handler. No receiver yet
     * is counted, never enforced against the handled message. */
    {
        KernelModule goal_stock = {0};
        assert(kernel_register_module("goal", &goal_stock) >= 0);
        static const uint32_t goal_tx[] = {0x11012};
        static const uint32_t goal_rx[] = {0x10012};
        NodeBusDescriptor goal_desc = descriptor("goal", goal_tx, 1,
                                                 goal_rx, 1, NULL, NULL);
        assert(node_bus_adopt(&goal_desc, stock_capture_handler) ==
               NODE_BUS_OK);
        int seen_before = stock_seen;
        assert(kernel_send(-1, "goal", "cmd", 4, MSG_NOTIFY) == 0);
        assert(kernel_poll_once(0) == 0);
        assert(stock_seen == seen_before + 1); /* handled normally */
        assert(node_bus_pending_count() == 0);
        assert(node_bus_stats()->stock_tx_rejected >= 1);
        assert(node_bus_find("goal", &info) == NODE_BUS_OK);
        assert(info.stock_tx_published == 0);

        static const uint32_t cog_tx[] = {0x11007};
        static const uint32_t cog_rx[] = {0x10007, 0x11012};
        NodeBusDescriptor cog_desc = descriptor("cognition", cog_tx, 1,
                                                cog_rx, 2, NULL, NULL);
        assert(node_bus_adopt(&cog_desc, stock_capture_handler) ==
               NODE_BUS_OK);
        assert(kernel_send(-1, "goal", "cmd2", 5, MSG_NOTIFY) == 0);
        assert(kernel_poll_once(0) == 0);
        assert(stock_seen == seen_before + 2);
        /* Reactor dispatch arbitrates the announcement inside the
         * same kernel poll: nothing stays queued. */
        assert(node_bus_pending_count() == 0);
        assert(node_bus_dispatch_all(10) == 0);
        assert(stock_seen == seen_before + 2); /* telemetry not forwarded */
        assert(node_bus_find("cognition", &info) == NODE_BUS_OK);
        assert(info.stock_tx_received == 1);
        assert(info.stock_tx_last_sequence == 2); /* seq 1 had no receiver */
        assert(node_bus_find("goal", &info) == NODE_BUS_OK);
        assert(info.stock_tx_published == 1);

        /* Malformed report on the TX ID fails closed at the shim. */
        NodeBusStockTxReport bad = {0};
        bad.tx_id = 0x11012;
        bad.report_id = 0x10012;
        bad.sequence = 3;
        unsigned long unknown_tx = node_bus_stats()->unknown_messages;
        assert(node_bus_publish("goal", 0x11012, &bad, sizeof(bad)) ==
               NODE_BUS_OK);
        assert(node_bus_dispatch_all(10) == 1);
        assert(kernel_poll_once(0) == 0);
        assert(node_bus_stats()->unknown_messages == unknown_tx + 1);
        assert(node_bus_find("cognition", &info) == NODE_BUS_OK);
        assert(info.stock_tx_received == 1);

        assert(node_bus_detach("goal") == NODE_BUS_OK);
        assert(node_bus_detach("cognition") == NODE_BUS_OK);
        assert(node_bus_receiver_count(0x11012) == 0);
    }

    /* Cap is registry-wide now: more than the old 32 nodes join,
     * so adopting the full stock set cannot blow the table. */
    for (int i = 0; i < 40; i++) {
        char name[32];
        snprintf(name, sizeof(name), "bulk_node_%d", i);
        static uint32_t bulk_tx[40];
        bulk_tx[i] = 0x20000u + (uint32_t)i;
        NodeBusDescriptor bulk = descriptor(name, &bulk_tx[i], 1,
                                            NULL, 0, NULL, NULL);
        assert(node_bus_register(&bulk) == NODE_BUS_OK);
    }
    assert(node_bus_count() > 32);
    /* Route learning: joining learns descriptor-declared routes,
     * leaving retires exactly those declarations. */
    {
        unsigned long learned_before = node_bus_stats()->learned_routes;
        Recorder route_rec = {0};
        static const uint32_t route_a_tx[] = {0xA00, 0xA01};
        static const uint32_t route_a_rx[] = {0xA02};
        static const uint32_t route_b_tx[] = {0xA02};
        static const uint32_t route_b_rx[] = {0xA00, 0xA01};
        NodeBusDescriptor route_a = descriptor("route_a", route_a_tx, 2,
                                               route_a_rx, 1,
                                               record_handler, &route_rec);
        NodeBusDescriptor route_b = descriptor("route_b", route_b_tx, 1,
                                               route_b_rx, 2,
                                               record_handler, &route_rec);
        assert(node_bus_register(&route_a) == NODE_BUS_OK);
        assert(node_bus_stats()->learned_routes == learned_before);
        assert(node_bus_register(&route_b) == NODE_BUS_OK);
        /* two shared IDs one way (refcounted), one the other */
        assert(node_bus_stats()->learned_routes == learned_before + 2);
        assert(router_lookup(router_module_state(), "route_a", "route_b",
                             "MSG_NOTIFY") == 1);
        assert(router_lookup(router_module_state(), "route_b", "route_a",
                             "MSG_NOTIFY") == 1);
        assert(router_lookup(router_module_state(), "route_a", "cognition",
                             "MSG_NOTIFY") == -1);
        /* explicit deny wins over the learned route */
        assert(router_allow(router_module_state(), "route_b", "route_a",
                            "MSG_NOTIFY", 0, 0) >= 0);
        assert(router_lookup(router_module_state(), "route_b", "route_a",
                             "MSG_NOTIFY") == 0);
        assert(node_bus_unregister("route_b") == NODE_BUS_OK);
        assert(node_bus_stats()->learned_routes == learned_before);
        assert(router_lookup(router_module_state(), "route_a", "route_b",
                             "MSG_NOTIFY") == -1);
        assert(router_lookup(router_module_state(), "route_b", "route_a",
                             "MSG_NOTIFY") == 0); /* explicit deny stays */
        assert(node_bus_unregister("route_a") == NODE_BUS_OK);
    }

    /* Stock coexistence: the simulated stock module plus every
     * joined node, nothing displaced. */
    assert(kernel_module_count() ==
           2 + node_bus_count() - node_bus_adopted_count());
    assert(node_bus_stats()->registered >= 10);
    assert(node_bus_stats()->deliveries >= 70);
    assert(node_bus_stats()->rejected_registrations >= 10);

    kernel_shutdown();
    puts("test_node_bus: OK");
    return 0;
}
