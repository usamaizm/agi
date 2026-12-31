/*
 * node_bus.c — CAN-bus-style plug-and-play module nodes.
 *
 * See node_bus.h for the contract. Implementation notes: the node
 * table and the arbitration queue live here; transport is the
 * existing kernel port fabric (one real mailbox per node), so a
 * joined node is dispatched and supervised exactly like a stock
 * module. Nothing in the 269-module registry, the harness handler
 * tables, or the fabric route declarations is touched. Router
 * routes are learned from descriptors on join and retired on
 * leave (see node_bus.h); explicit policy still wins.
 */

#include "node_bus.h"
#include "semantic_tx_conclusion.h"
#include "semantic_tx_observation.h"
#include "semantic_tx_recall.h"

#include "kernel.h"
#include "memory_safety.h"
#include "router.h"

#include <string.h>

/* Tag in Message.user_data marking a frame that passed arbitration.
 * The low 29 bits carry the message ID. This rejects accidental
 * bypass sends (untagged direct kernel sends to a node); inside
 * one trusted process it is not a security boundary. */
#define NODE_BUS_FRAME_TAG ((uintptr_t)1u << 31)
#define NODE_BUS_FRAME_ID_MASK ((uintptr_t)NODE_BUS_ID_MAX)

typedef struct {
    char name[NODE_BUS_NAME_MAX];
    uint16_t version_major;
    uint16_t negotiated_minor;
    int legacy;
    int adopted;
    NodeBusStockHandler stock_handler;
    NodeBusTransport transport;
    uint32_t capabilities;
    int port;
    uint32_t tx_ids[NODE_BUS_MAX_IDS];
    size_t tx_count;
    uint32_t rx_ids[NODE_BUS_MAX_IDS];
    size_t rx_count;
    NodeBusHandler handler;
    NodeBusLegacyHandler legacy_handler;
    void* state; /* native state, or legacy context */
    unsigned long received;
    unsigned long handler_rejections;
    unsigned long stock_tx_published;
    unsigned long stock_tx_received;
    uint64_t stock_tx_sequence;      /* next announcement sequence-1 */
    uint64_t stock_tx_last_sequence; /* last report observed */
} NodeEntry;

typedef struct {
    uint32_t id;
    char sender[NODE_BUS_NAME_MAX];
    unsigned char data[NODE_BUS_MAX_PAYLOAD];
    size_t size;
    uint64_t sequence; /* publish order; arbitration tie-break */
} PendingFrame;

/* Kernel dispatch hook: kernel_poll_once arbitrates queued frames
 * into receiver mailboxes at the start of every causal round, so
 * the reactor/kernel loop (and the harness pump, which polls)
 * delivers bus traffic without a separate dispatch call. Installed
 * idempotently from init/register/adopt/publish because
 * kernel_init() clears hooks and production adoption may be the
 * first bus entry point. */
static int bus_dispatch_hook(int max_frames);
static void ensure_dispatch_hook(void) {
    kernel_set_bus_dispatch_hook(bus_dispatch_hook);
}

static NodeEntry nodes[NODE_BUS_MAX_NODES];
static int node_count;
static PendingFrame pending[NODE_BUS_MAX_PENDING];
static int pending_count;
static uint64_t next_sequence = 1;
static NodeBusStats stats;

static int record_reject(int reason, const char* name, uint32_t id) {
    stats.last_reject_reason = reason;
    stats.last_rejected_id = id;
    if (name) {
        strncpy(stats.last_rejected_name, name,
                sizeof(stats.last_rejected_name) - 1);
        stats.last_rejected_name[sizeof(stats.last_rejected_name) - 1] = '\0';
    } else {
        stats.last_rejected_name[0] = '\0';
    }
    return reason;
}

static int reject_registration(int reason, const char* name, uint32_t id) {
    stats.rejected_registrations++;
    return record_reject(reason, name, id);
}

static int valid_name(const char* name) {
    if (!name || !name[0] || strlen(name) >= NODE_BUS_NAME_MAX) return 0;
    if (strcmp(name, "system") == 0) return 0;
    for (const char* p = name; *p; p++) {
        int ok = (*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9') ||
                 *p == '_';
        if (!ok) return 0;
    }
    return 1;
}

static NodeEntry* find_node(const char* name) {
    if (!name) return NULL;
    for (int i = 0; i < node_count; i++) {
        if (strcmp(nodes[i].name, name) == 0) return &nodes[i];
    }
    return NULL;
}

static int id_in(const uint32_t* ids, size_t count, uint32_t id) {
    for (size_t i = 0; i < count; i++) {
        if (ids[i] == id) return 1;
    }
    return 0;
}

static int receiver_count_excluding(uint32_t id, const char* sender) {
    int count = 0;
    for (int i = 0; i < node_count; i++) {
        if (sender && strcmp(nodes[i].name, sender) == 0) continue;
        if (id_in(nodes[i].rx_ids, nodes[i].rx_count, id)) count++;
    }
    return count;
}

/* Kernel mailbox handler installed for every node. The node's own
 * receiver logic runs only for a tagged frame whose ID the node
 * declared and whose sender declared it as a transmit ID; anything
 * else fails closed and is recorded, never delivered. */
static int node_trampoline(const Message* msg) {
    if (!msg) return -1;
    NodeEntry* node = NULL;
    for (int i = 0; i < node_count; i++) {
        if (nodes[i].port == msg->to_port) node = &nodes[i];
    }
    if (!node) return -1;

    uintptr_t tag = msg->user_data & ~NODE_BUS_FRAME_ID_MASK;
    uint32_t id = (uint32_t)(msg->user_data & NODE_BUS_FRAME_ID_MASK);
    PortManager* pm = get_port_manager();
    const char* sender = NULL;
    if (pm && msg->from_port >= 0 && msg->from_port < MAX_PORTS &&
        pm->ports[msg->from_port].name[0] != '\0') {
        sender = pm->ports[msg->from_port].name;
    }
    NodeEntry* sender_node = sender ? find_node(sender) : NULL;
    if (msg->type != MSG_NOTIFY || tag != NODE_BUS_FRAME_TAG || id == 0 ||
        !id_in(node->rx_ids, node->rx_count, id) || !sender_node ||
        !id_in(sender_node->tx_ids, sender_node->tx_count, id)) {
        stats.unknown_messages++;
        record_reject(NODE_BUS_ERR_UNKNOWN_MESSAGE, node->name, id);
        return -1;
    }

    int result;
    if (node->legacy) {
        /* The adapter enforces the old format's limits on the way
         * in too: an oversize native frame is not truncated into
         * a legacy module, it is rejected and recorded. */
        if (msg->size > NODE_BUS_LEGACY_MAX_PAYLOAD || id > NODE_BUS_LEGACY_ID_MAX) {
            stats.unknown_messages++;
            record_reject(NODE_BUS_ERR_UNKNOWN_MESSAGE, node->name, id);
            return -1;
        }
        result = node->legacy_handler((uint16_t)id,
                                      (const unsigned char*)msg->data,
                                      msg->size, node->state);
    } else {
        NodeBusFrame frame;
        frame.id = id;
        strncpy(frame.sender, sender_node->name, sizeof(frame.sender) - 1);
        frame.sender[sizeof(frame.sender) - 1] = '\0';
        frame.data = (const unsigned char*)msg->data;
        frame.size = msg->size;
        result = node->handler(&frame, node->state);
    }
    if (result == 0) {
        node->received++;
    } else {
        node->handler_rejections++;
        stats.handler_rejections++;
    }
    return result;
}

static int publish_common(const char* sender, uint32_t id,
                          const void* data, size_t size, int legacy_api);

static int is_stock_tx_id(uint32_t id) {
    return id >= NODE_BUS_STOCK_TX_BASE &&
           id < NODE_BUS_STOCK_TX_BASE + NODE_BUS_STOCK_DESCRIPTOR_COUNT;
}

/* Announce one accepted local message on the node's stock TX ID.
 * Best-effort telemetry: failure is counted and never changes the
 * handled message's result (no enforcement flip). */
static void announce_stock_tx(NodeEntry* node, const Message* msg) {
    uint32_t stock_tx_id = 0;
    for (size_t i = 0; i < node->tx_count; i++) {
        if (is_stock_tx_id(node->tx_ids[i])) stock_tx_id = node->tx_ids[i];
    }
    if (stock_tx_id == 0 || node->rx_count == 0 || msg->is_remote) {
        return;
    }
    NodeBusStockTxReport report;
    memset(&report, 0, sizeof(report));
    report.magic = NODE_BUS_STOCK_TX_MAGIC;
    report.tx_id = stock_tx_id;
    report.report_id = node->rx_ids[0];
    report.message_type = (uint32_t)msg->type;
    report.payload_size = (uint32_t)msg->size;
    report.sequence = ++node->stock_tx_sequence;
    if (publish_common(node->name, report.tx_id, &report,
                       sizeof(report), 0) == NODE_BUS_OK) {
        node->stock_tx_published++;
        stats.stock_tx_published++;
    } else {
        stats.stock_tx_rejected++;
    }
}

/* Kernel mailbox handler installed for an adopted stock module.
 * Tagged bus frames must validate exactly as in node_trampoline,
 * then forward to the stock handler as the original Message (its
 * payload contract is unchanged). Untagged traffic is existing
 * stock sends and forwards unchanged: adoption must not break
 * the migration-era direct paths it has not replaced yet. */
static int adopted_shim(const Message* msg) {
    if (!msg) return -1;
    NodeEntry* node = NULL;
    for (int i = 0; i < node_count; i++) {
        if (nodes[i].port == msg->to_port) node = &nodes[i];
    }
    if (!node || !node->stock_handler) return -1;
    uintptr_t tag = msg->user_data & ~NODE_BUS_FRAME_ID_MASK;
    if (tag != NODE_BUS_FRAME_TAG) {
        int result = node->stock_handler(msg);
        if (result == 0) announce_stock_tx(node, msg);
        return result;
    }
    uint32_t id = (uint32_t)(msg->user_data & NODE_BUS_FRAME_ID_MASK);
    PortManager* pm = get_port_manager();
    const char* sender = NULL;
    if (pm && msg->from_port >= 0 && msg->from_port < MAX_PORTS &&
        pm->ports[msg->from_port].name[0] != '\0') {
        sender = pm->ports[msg->from_port].name;
    }
    NodeEntry* sender_node = sender ? find_node(sender) : NULL;
    if (msg->type != MSG_NOTIFY || id == 0 ||
        !id_in(node->rx_ids, node->rx_count, id) || !sender_node ||
        !id_in(sender_node->tx_ids, sender_node->tx_count, id)) {
        stats.unknown_messages++;
        record_reject(NODE_BUS_ERR_UNKNOWN_MESSAGE, node->name, id);
        return -1;
    }
    if (is_stock_tx_id(id)) {
        /* Bus telemetry, consumed here: validate the exact report
         * contract against the sender's declared partitions and
         * count the observed exchange. Malformed reports fail
         * closed and never reach the stock handler. */
        NodeBusStockTxReport report;
        if (msg->size != sizeof(report)) {
            stats.unknown_messages++;
            record_reject(NODE_BUS_ERR_UNKNOWN_MESSAGE, node->name, id);
            return -1;
        }
        memcpy(&report, msg->data, sizeof(report));
        if (report.magic != NODE_BUS_STOCK_TX_MAGIC ||
            report.tx_id != id || sender_node->rx_count == 0 ||
            report.report_id != sender_node->rx_ids[0] ||
            report.reserved != 0 || report.sequence == 0 ||
            report.payload_size > NODE_BUS_MAX_PAYLOAD) {
            stats.unknown_messages++;
            record_reject(NODE_BUS_ERR_UNKNOWN_MESSAGE, node->name, id);
            return -1;
        }
        node->received++;
        node->stock_tx_received++;
        node->stock_tx_last_sequence = report.sequence;
        stats.stock_tx_received++;
        return 0;
    }
    int result = node->stock_handler(msg);
    if (result == 0) {
        node->received++;
        announce_stock_tx(node, msg);
    } else {
        node->handler_rejections++;
        stats.handler_rejections++;
    }
    return result;
}

/* Canonical adopted-stock order: kernel-adjacent keystone tier,
 * mind keystone tier, remaining Tier-1 keystone tier, then the
 * Tier-2 necessary supporting tier -- the 64 necessary modules
 * (necessary-module program). Generated descriptors derive both
 * IDs from this index, so the table is the single source for
 * stock-partition assignment; harness handlers must match by
 * name or adoption fails closed. */
static const char* const stock_descriptor_names[
    NODE_BUS_STOCK_DESCRIPTOR_COUNT] = {
    "router", "scheduler", "reactor", "timer", "modules",
    "x_macros", "tests",
    "cognition", "reasoning", "knowledge", "knowledge_graph",
    "learning", "memory", "episodic_memory", "semantic_memory",
    "working_memory", "consolidation", "metacognition", "goal",
    "evaluator", "calibration",
    "event_bus", "sensors", "vision", "hearing", "motor", "io",
    "language", "identity", "ethics", "morals", "safety",
    "accumulators", "ai", "attention", "autonomous",
    "capabilities", "clock", "code_generation", "counter_factual",
    "date", "evolve", "id", "identification", "ip", "link",
    "localization", "macro", "migration", "pipes", "programming",
    "registry", "self_improvement_proposal", "sense", "socket",
    "spatial", "speech", "test", "theory_of_mind", "vocabulary",
    "messaging", "world_model", "error", "errors"
};

int node_bus_stock_descriptor_at(size_t index,
                                 NodeBusDescriptor* out,
                                 NodeBusStockIds* ids) {
    if (!out || !ids) return NODE_BUS_ERR_INVALID;
    if (index >= NODE_BUS_STOCK_DESCRIPTOR_COUNT) {
        return NODE_BUS_ERR_NOT_FOUND;
    }
    memset(ids, 0, sizeof(*ids));
    ids->tx_ids[0] = NODE_BUS_STOCK_TX_BASE + (uint32_t)index;
    ids->rx_ids[0] = NODE_BUS_STOCK_RX_BASE + (uint32_t)index;
    memset(out, 0, sizeof(*out));
    out->name = stock_descriptor_names[index];
    out->version_major = NODE_BUS_PROTOCOL_MAJOR;
    out->version_minor = NODE_BUS_PROTOCOL_MINOR;
    out->tx_ids = ids->tx_ids;
    out->tx_count = 1;
    out->rx_ids = ids->rx_ids;
    out->rx_count = 1;
    /* Three semantic typed-TX pairs: sensors produces
     * observation frames, world_model consumes them; reasoning
     * produces conclusion frames, planning consumes them
     * (planning joins plug-and-play, not a stock descriptor);
     * memory produces recall frames, reasoning consumes them.
     * Reasoning is in two pairs (conclusion TX, recall RX), so
     * the checks are independent, not else-if. Every other
     * descriptor is unchanged. */
    if (strcmp(out->name, SEMANTIC_TX_PRODUCER_NAME) == 0) {
        ids->tx_ids[1] = SEMANTIC_TX_OBSERVATION_ID;
        out->tx_count = 2;
    }
    if (strcmp(out->name, SEMANTIC_TX_CONSUMER_NAME) == 0) {
        ids->rx_ids[1] = SEMANTIC_TX_OBSERVATION_ID;
        out->rx_count = 2;
    }
    if (strcmp(out->name,
               SEMANTIC_TX_CONCLUSION_PRODUCER_NAME) == 0) {
        ids->tx_ids[1] = SEMANTIC_TX_CONCLUSION_ID;
        out->tx_count = 2;
    }
    if (strcmp(out->name, SEMANTIC_TX_RECALL_PRODUCER_NAME) == 0) {
        ids->tx_ids[1] = SEMANTIC_TX_RECALL_ID;
        out->tx_count = 2;
    }
    if (strcmp(out->name, SEMANTIC_TX_RECALL_CONSUMER_NAME) == 0) {
        ids->rx_ids[1] = SEMANTIC_TX_RECALL_ID;
        out->rx_count = 2;
    }
    out->capabilities = NODE_BUS_CAP_PRODUCE | NODE_BUS_CAP_CONSUME;
    out->transport = NODE_BUS_TRANSPORT_IN_PROCESS;
    return NODE_BUS_OK;
}

int node_bus_stock_descriptor(const char* name,
                              NodeBusDescriptor* out,
                              NodeBusStockIds* ids) {
    if (!name || !out || !ids) return NODE_BUS_ERR_INVALID;
    for (size_t i = 0; i < NODE_BUS_STOCK_DESCRIPTOR_COUNT; i++) {
        if (strcmp(stock_descriptor_names[i], name) == 0) {
            return node_bus_stock_descriptor_at(i, out, ids);
        }
    }
    return NODE_BUS_ERR_NOT_FOUND;
}

void node_bus_init(void) {
    memset(nodes, 0, sizeof(nodes));
    memset(pending, 0, sizeof(pending));
    memset(&stats, 0, sizeof(stats));
    node_count = 0;
    pending_count = 0;
    next_sequence = 1;
    ensure_dispatch_hook();
}

static int valid_id_list(const uint32_t* ids, size_t count) {
    if (count > NODE_BUS_MAX_IDS) return 0;
    if (count > 0 && !ids) return 0;
    for (size_t i = 0; i < count; i++) {
        if (ids[i] == 0 || ids[i] > NODE_BUS_ID_MAX) return 0;
        for (size_t j = i + 1; j < count; j++) {
            if (ids[i] == ids[j]) return 0;
        }
    }
    return 1;
}


static int learned_rule_exists(RouterState* router, const char* source,
                               const char* target) {
    for (int i = 0; i < router->rule_count; i++) {
        RouterRule* rule = &router->rules[i];
        if (rule->learned && strcmp(rule->source, source) == 0 &&
            strcmp(rule->target, target) == 0 &&
            strcmp(rule->signal_type, "MSG_NOTIFY") == 0) {
            return 1;
        }
    }
    return 0;
}

static int shares_declared_id(const uint32_t* tx_ids, size_t tx_count,
                              const uint32_t* rx_ids, size_t rx_count) {
    for (size_t i = 0; i < tx_count; i++) {
        if (id_in(rx_ids, rx_count, tx_ids[i])) return 1;
    }
    return 0;
}

/* Descriptor-driven route learning: for every other node, each
 * shared declared ID declares one producer->receiver route.
 * Learning is refcounted per ID pair, so forgetting on leave
 * retires exactly what joining declared — a route backed by two
 * shared IDs survives losing one declaration. Returns 0, or -1
 * when the router table cannot hold every new learned rule; the
 * capacity check runs before any rule is touched, so a failed
 * learn changes nothing (no partial declarations to roll back,
 * and refcounts backing other joins are never decremented). */
static int learn_routes_for(NodeEntry* node, int forget) {
    RouterState* router = router_module_state();
    if (!forget) {
        int needed = 0;
        for (int n = 0; n < node_count; n++) {
            NodeEntry* other = &nodes[n];
            if (other == node) continue;
            if (shares_declared_id(node->tx_ids, node->tx_count,
                                   other->rx_ids, other->rx_count) &&
                !learned_rule_exists(router, node->name, other->name)) {
                needed++;
            }
            if (shares_declared_id(other->tx_ids, other->tx_count,
                                   node->rx_ids, node->rx_count) &&
                !learned_rule_exists(router, other->name, node->name)) {
                needed++;
            }
        }
        if (router->rule_count + needed > ROUTER_MAX_RULES) return -1;
    }
    for (int n = 0; n < node_count; n++) {
        NodeEntry* other = &nodes[n];
        if (other == node) continue;
        for (size_t i = 0; i < node->tx_count; i++) {
            if (!id_in(other->rx_ids, other->rx_count, node->tx_ids[i])) {
                continue;
            }
            int rc = forget
                ? router_forget(router, node->name, other->name, "MSG_NOTIFY")
                : router_learn(router, node->name, other->name, "MSG_NOTIFY");
            if (rc < 0 && !forget) return -1;
            if (rc == 1 && forget) stats.learned_routes--;
            if (rc == 1 && !forget) stats.learned_routes++;
        }
        for (size_t i = 0; i < other->tx_count; i++) {
            if (!id_in(node->rx_ids, node->rx_count, other->tx_ids[i])) {
                continue;
            }
            int rc = forget
                ? router_forget(router, other->name, node->name, "MSG_NOTIFY")
                : router_learn(router, other->name, node->name, "MSG_NOTIFY");
            if (rc < 0 && !forget) return -1;
            if (rc == 1 && forget) stats.learned_routes--;
            if (rc == 1 && !forget) stats.learned_routes++;
        }
    }
    return 0;
}

/* Shared admission path for native and legacy-translated nodes.
 * Every check runs before the kernel port is allocated, so a
 * rejected descriptor leaves no partial registration behind. */
static int register_common(const char* name, uint16_t version_major,
                           uint16_t negotiated_minor, int legacy,
                           NodeBusTransport transport,
                           uint32_t capabilities,
                           const uint32_t* tx_ids, size_t tx_count,
                           const uint32_t* rx_ids, size_t rx_count,
                           NodeBusHandler handler,
                           NodeBusLegacyHandler legacy_handler,
                           void* state, void (*run)(void*)) {
    if (!valid_name(name) || !valid_id_list(tx_ids, tx_count) ||
        !valid_id_list(rx_ids, rx_count) ||
        (tx_count == 0 && rx_count == 0) ||
        (rx_count > 0 && !handler && !legacy_handler) ||
        (capabilities & ~NODE_BUS_CAP_KNOWN_MASK) != 0) {
        return reject_registration(NODE_BUS_ERR_INVALID, name, 0);
    }
    switch (transport) {
        case NODE_BUS_TRANSPORT_IN_PROCESS:
            break;
        case NODE_BUS_TRANSPORT_LOOPBACK:
            if ((capabilities & NODE_BUS_CAP_LOOPBACK) == 0) {
                return reject_registration(NODE_BUS_ERR_INVALID, name, 0);
            }
            break;
        case NODE_BUS_TRANSPORT_ISA:
        case NODE_BUS_TRANSPORT_SCSI:
        case NODE_BUS_TRANSPORT_SERIAL:
        case NODE_BUS_TRANSPORT_PS2:
        case NODE_BUS_TRANSPORT_PATA:
        case NODE_BUS_TRANSPORT_SATA:
            /* No bridge driver exists yet. Fail closed rather than
             * pretend the transport is spoken; see node_bus.h. */
            return reject_registration(NODE_BUS_ERR_TRANSPORT_UNAVAILABLE,
                                       name, 0);
        default:
            return reject_registration(NODE_BUS_ERR_INVALID, name, 0);
    }
    if (find_node(name) || kernel_get_port(name) >= 0) {
        /* Covers duplicates among nodes and collisions with the
         * 269 stock module ports alike. */
        return reject_registration(NODE_BUS_ERR_DUPLICATE, name, 0);
    }
    for (size_t i = 0; i < tx_count; i++) {
        for (int n = 0; n < node_count; n++) {
            if (id_in(nodes[n].tx_ids, nodes[n].tx_count, tx_ids[i])) {
                /* Two producers for one ID is a bus conflict, as
                 * on CAN: reject the newcomer, keep the incumbent. */
                return reject_registration(NODE_BUS_ERR_CONFLICT, name,
                                           tx_ids[i]);
            }
        }
    }
    if (node_count >= NODE_BUS_MAX_NODES) {
        return reject_registration(NODE_BUS_ERR_FULL, name, 0);
    }

    KernelModule mod = {0};
    mod.handle_message = node_trampoline;
    mod.run_autonomous = run;
    mod.state = state;
    mod.priority = 0;
    int port = kernel_register_module(name, &mod);
    if (port < 0) {
        return reject_registration(NODE_BUS_ERR_FULL, name, 0);
    }

    NodeEntry* node = &nodes[node_count++];
    memset(node, 0, sizeof(*node));
    safe_strcpy(node->name, name, sizeof(node->name));
    node->version_major = version_major;
    node->negotiated_minor = negotiated_minor;
    node->legacy = legacy;
    node->transport = transport;
    node->capabilities = capabilities |
                         (tx_count > 0 ? NODE_BUS_CAP_PRODUCE : 0u) |
                         (rx_count > 0 ? NODE_BUS_CAP_CONSUME : 0u);
    node->port = port;
    if (tx_count > 0) memcpy(node->tx_ids, tx_ids, tx_count * sizeof(uint32_t));
    node->tx_count = tx_count;
    if (rx_count > 0) memcpy(node->rx_ids, rx_ids, rx_count * sizeof(uint32_t));
    node->rx_count = rx_count;
    node->handler = handler;
    node->legacy_handler = legacy_handler;
    node->state = state;
    if (learn_routes_for(node, 0) != 0) {
        /* Router table full: learning changed nothing; roll back
         * the registration itself — no partial join. */
        kernel_unregister_module(name);
        node_count--;
        memset(node, 0, sizeof(*node));
        return reject_registration(NODE_BUS_ERR_FULL, name, 0);
    }
    stats.registered++;
    ensure_dispatch_hook();
    return NODE_BUS_OK;
}

int node_bus_register(const NodeBusDescriptor* descriptor) {
    if (!descriptor) {
        return reject_registration(NODE_BUS_ERR_INVALID, NULL, 0);
    }
    if (descriptor->version_major != NODE_BUS_PROTOCOL_MAJOR) {
        return reject_registration(NODE_BUS_ERR_VERSION, descriptor->name, 0);
    }
    /* Minor revisions are additive-optional, so a newer minor
     * negotiates down to what the bus implements; discovery
     * reports the negotiated value, never the claimed one. */
    uint16_t negotiated = descriptor->version_minor > NODE_BUS_PROTOCOL_MINOR
                              ? NODE_BUS_PROTOCOL_MINOR
                              : descriptor->version_minor;
    return register_common(descriptor->name, descriptor->version_major,
                           negotiated, 0, descriptor->transport,
                           descriptor->capabilities,
                           descriptor->tx_ids, descriptor->tx_count,
                           descriptor->rx_ids, descriptor->rx_count,
                           descriptor->handler, NULL, descriptor->state,
                           descriptor->run);
}

int node_bus_register_legacy(const NodeBusLegacyDescriptor* descriptor) {
    if (!descriptor) {
        return reject_registration(NODE_BUS_ERR_INVALID, NULL, 0);
    }
    /* The fixed-size legacy name must be nonempty and zero-padded,
     * like the other binary report formats in this codebase; a
     * name that fills the field without a terminator rejects
     * instead of truncating into a possible collision. */
    size_t name_len = 0;
    while (name_len < sizeof(descriptor->name) &&
           descriptor->name[name_len] != '\0') {
        name_len++;
    }
    int padded = name_len > 0 && name_len < sizeof(descriptor->name);
    for (size_t i = name_len + 1; padded && i < sizeof(descriptor->name); i++) {
        if (descriptor->name[i] != '\0') padded = 0;
    }
    if (!padded) {
        return reject_registration(NODE_BUS_ERR_INVALID, NULL, 0);
    }
    if (descriptor->protocol_version != 0) {
        return reject_registration(NODE_BUS_ERR_VERSION, descriptor->name, 0);
    }
    if (descriptor->tx_id > NODE_BUS_LEGACY_ID_MAX ||
        descriptor->rx_id > NODE_BUS_LEGACY_ID_MAX ||
        (descriptor->tx_id == 0 && descriptor->rx_id == 0) ||
        (descriptor->rx_id != 0 && !descriptor->handler)) {
        return reject_registration(NODE_BUS_ERR_INVALID, descriptor->name, 0);
    }
    /* Translate: single 11-bit IDs become one-element ID lists in
     * the common 29-bit space, unchanged in value. */
    uint32_t tx_ids[1] = {descriptor->tx_id};
    uint32_t rx_ids[1] = {descriptor->rx_id};
    uint32_t capabilities = NODE_BUS_CAP_LEGACY_ADAPTER |
                            (descriptor->transport == NODE_BUS_TRANSPORT_LOOPBACK
                                 ? NODE_BUS_CAP_LOOPBACK
                                 : 0u);
    return register_common(descriptor->name, 0, 0, 1, descriptor->transport,
                           capabilities,
                           descriptor->tx_id ? tx_ids : NULL,
                           descriptor->tx_id ? 1 : 0,
                           descriptor->rx_id ? rx_ids : NULL,
                           descriptor->rx_id ? 1 : 0,
                           NULL, descriptor->handler, descriptor->context,
                           NULL);
}

int node_bus_adopt(const NodeBusDescriptor* descriptor,
                   NodeBusStockHandler stock_handler) {
    if (!descriptor || !stock_handler) {
        return reject_registration(NODE_BUS_ERR_INVALID,
                                   descriptor ? descriptor->name : NULL, 0);
    }
    if (descriptor->version_major != NODE_BUS_PROTOCOL_MAJOR) {
        return reject_registration(NODE_BUS_ERR_VERSION, descriptor->name, 0);
    }
    if (!valid_name(descriptor->name) ||
        !valid_id_list(descriptor->tx_ids, descriptor->tx_count) ||
        !valid_id_list(descriptor->rx_ids, descriptor->rx_count) ||
        (descriptor->tx_count == 0 && descriptor->rx_count == 0) ||
        (descriptor->capabilities & ~NODE_BUS_CAP_KNOWN_MASK) != 0 ||
        descriptor->transport != NODE_BUS_TRANSPORT_IN_PROCESS) {
        return reject_registration(NODE_BUS_ERR_INVALID, descriptor->name, 0);
    }
    if (find_node(descriptor->name)) {
        return reject_registration(NODE_BUS_ERR_DUPLICATE, descriptor->name, 0);
    }
    int port = kernel_get_port(descriptor->name);
    if (port < 0) {
        return reject_registration(NODE_BUS_ERR_NOT_FOUND, descriptor->name, 0);
    }
    for (size_t i = 0; i < descriptor->tx_count; i++) {
        for (int n = 0; n < node_count; n++) {
            if (id_in(nodes[n].tx_ids, nodes[n].tx_count,
                      descriptor->tx_ids[i])) {
                return reject_registration(NODE_BUS_ERR_CONFLICT,
                                           descriptor->name,
                                           descriptor->tx_ids[i]);
            }
        }
    }
    if (node_count >= NODE_BUS_MAX_NODES) {
        return reject_registration(NODE_BUS_ERR_FULL, descriptor->name, 0);
    }
    uint16_t negotiated = descriptor->version_minor > NODE_BUS_PROTOCOL_MINOR
                              ? NODE_BUS_PROTOCOL_MINOR
                              : descriptor->version_minor;
    NodeEntry* node = &nodes[node_count];
    memset(node, 0, sizeof(*node));
    safe_strcpy(node->name, descriptor->name, sizeof(node->name));
    node->version_major = descriptor->version_major;
    node->negotiated_minor = negotiated;
    node->adopted = 1;
    node->stock_handler = stock_handler;
    node->transport = descriptor->transport;
    node->capabilities = descriptor->capabilities |
                         (descriptor->tx_count > 0 ? NODE_BUS_CAP_PRODUCE : 0u) |
                         (descriptor->rx_count > 0 ? NODE_BUS_CAP_CONSUME : 0u);
    node->port = port;
    if (descriptor->tx_count > 0) {
        memcpy(node->tx_ids, descriptor->tx_ids,
               descriptor->tx_count * sizeof(uint32_t));
    }
    node->tx_count = descriptor->tx_count;
    if (descriptor->rx_count > 0) {
        memcpy(node->rx_ids, descriptor->rx_ids,
               descriptor->rx_count * sizeof(uint32_t));
    }
    node->rx_count = descriptor->rx_count;
    node_count++;
    if (learn_routes_for(node, 0) != 0) {
        /* Router table full: learning changed nothing and the
         * stock handler was never replaced — no partial adoption. */
        node_count--;
        memset(node, 0, sizeof(*node));
        return reject_registration(NODE_BUS_ERR_FULL, descriptor->name, 0);
    }
    if (kernel_set_module_handler(descriptor->name, adopted_shim) != 0) {
        learn_routes_for(node, 1);
        node_count--;
        memset(node, 0, sizeof(*node));
        return reject_registration(NODE_BUS_ERR_INVALID, descriptor->name, 0);
    }
    stats.adopted++;
    ensure_dispatch_hook();
    return NODE_BUS_OK;
}

int node_bus_detach(const char* name) {
    NodeEntry* node = find_node(name);
    if (!node) return record_reject(NODE_BUS_ERR_NOT_FOUND, name, 0);
    if (!node->adopted) return record_reject(NODE_BUS_ERR_INVALID, name, 0);
    if (kernel_set_module_handler(name, node->stock_handler) != 0) {
        return record_reject(NODE_BUS_ERR_INVALID, name, 0);
    }
    /* Retire exactly the routes this adoption declared. */
    learn_routes_for(node, 1);
    int index = (int)(node - nodes);
    for (int i = index; i + 1 < node_count; i++) nodes[i] = nodes[i + 1];
    node_count--;
    memset(&nodes[node_count], 0, sizeof(nodes[node_count]));
    stats.detached++;
    return NODE_BUS_OK;
}

int node_bus_unregister(const char* name) {
    NodeEntry* node = find_node(name);
    if (!node) return record_reject(NODE_BUS_ERR_NOT_FOUND, name, 0);
    if (node->adopted) return node_bus_detach(name);
    if (kernel_unregister_module(name) != 0) {
        return record_reject(NODE_BUS_ERR_INVALID, name, 0);
    }
    /* Retire exactly the routes this node's declarations backed;
     * routes other nodes still declare stay learned. */
    learn_routes_for(node, 1);
    int index = (int)(node - nodes);
    for (int i = index; i + 1 < node_count; i++) nodes[i] = nodes[i + 1];
    node_count--;
    memset(&nodes[node_count], 0, sizeof(nodes[node_count]));
    stats.unregistered++;
    return NODE_BUS_OK;
}

static int publish_common(const char* sender, uint32_t id,
                          const void* data, size_t size, int legacy_api) {
    NodeEntry* node = find_node(sender);
    if (!node || (size > 0 && !data) || size > NODE_BUS_MAX_PAYLOAD ||
        (legacy_api && !node->legacy) ||
        (node->legacy && size > NODE_BUS_LEGACY_MAX_PAYLOAD)) {
        stats.rejected_publishes++;
        return record_reject(NODE_BUS_ERR_INVALID, sender, id);
    }
    if (!id_in(node->tx_ids, node->tx_count, id)) {
        /* Unknown message: the sender never declared this ID.
         * Fail closed and record; nothing is queued. */
        stats.rejected_publishes++;
        stats.unknown_messages++;
        return record_reject(NODE_BUS_ERR_UNKNOWN_MESSAGE, sender, id);
    }
    if (receiver_count_excluding(id, sender) == 0) {
        stats.rejected_publishes++;
        stats.unknown_messages++;
        return record_reject(NODE_BUS_ERR_NO_RECEIVER, sender, id);
    }
    if (pending_count >= NODE_BUS_MAX_PENDING) {
        stats.rejected_publishes++;
        return record_reject(NODE_BUS_ERR_FULL, sender, id);
    }
    PendingFrame* frame = &pending[pending_count++];
    memset(frame, 0, sizeof(*frame));
    frame->id = id;
    safe_strcpy(frame->sender, node->name, sizeof(frame->sender));
    if (size > 0) memcpy(frame->data, data, size);
    frame->size = size;
    frame->sequence = next_sequence++;
    stats.published++;
    ensure_dispatch_hook();
    /* Wake a reactor blocked in kernel_poll_once's wait: the queued
     * frame is work, arbitrated on its next causal round. Signalling
     * the global wait handle enqueues nothing and runs no handler. */
    port_notify(get_port_manager(), -1);
    return NODE_BUS_OK;
}

int node_bus_publish(const char* sender, uint32_t id,
                     const void* data, size_t size) {
    return publish_common(sender, id, data, size, 0);
}

int node_bus_publish_legacy(const char* sender, uint16_t id,
                            const void* data, size_t size) {
    return publish_common(sender, id, data, size, 1);
}

int node_bus_dispatch_one(void) {
    if (pending_count == 0) return 0;
    /* Arbitration: lowest message ID wins; publish order breaks
     * ties, so the outcome is deterministic for any pending set. */
    int best = 0;
    for (int i = 1; i < pending_count; i++) {
        if (pending[i].id < pending[best].id ||
            (pending[i].id == pending[best].id &&
             pending[i].sequence < pending[best].sequence)) {
            best = i;
        }
    }
    PendingFrame frame = pending[best];

    NodeEntry* sender = find_node(frame.sender);
    int receivers = receiver_count_excluding(frame.id, frame.sender);
    if (!sender || !id_in(sender->tx_ids, sender->tx_count, frame.id) ||
        receivers == 0) {
        /* The world changed while the frame waited (unregister).
         * Drop it fail-closed instead of delivering a frame whose
         * declaration no longer stands, and record the drop. */
        for (int i = best; i + 1 < pending_count; i++) pending[i] = pending[i + 1];
        pending_count--;
        stats.unknown_messages++;
        return record_reject(NODE_BUS_ERR_UNKNOWN_MESSAGE, frame.sender,
                             frame.id);
    }
    for (int i = 0; i < node_count; i++) {
        if (strcmp(nodes[i].name, frame.sender) == 0) continue;
        if (!id_in(nodes[i].rx_ids, nodes[i].rx_count, frame.id)) continue;
        if (port_available(get_port_manager(), nodes[i].port) >= MAX_MESSAGES) {
            /* Keep the frame pending; partial delivery to the
             * other receivers would split one bus frame. */
            stats.arbitration_blocked++;
            return record_reject(NODE_BUS_ERR_BLOCKED, frame.sender, frame.id);
        }
    }
    for (int i = best; i + 1 < pending_count; i++) pending[i] = pending[i + 1];
    pending_count--;
    for (int i = 0; i < node_count; i++) {
        if (strcmp(nodes[i].name, frame.sender) == 0) continue;
        if (!id_in(nodes[i].rx_ids, nodes[i].rx_count, frame.id)) continue;
        int sent = kernel_send_typed(sender->port, nodes[i].name, frame.data,
                                     frame.size, MSG_NOTIFY,
                                     NODE_BUS_FRAME_TAG | (uintptr_t)frame.id);
        if (sent == 0) stats.deliveries++;
    }
    stats.dispatched++;
    return 1;
}

int node_bus_dispatch_all(int max_frames) {
    int dispatched = 0;
    while (dispatched < max_frames) {
        int result = node_bus_dispatch_one();
        if (result == 1) {
            dispatched++;
        } else if (result == NODE_BUS_ERR_UNKNOWN_MESSAGE) {
            continue; /* dropped fail-closed; arbitrate the next */
        } else {
            break; /* empty or blocked */
        }
    }
    return dispatched;
}

static int bus_dispatch_hook(int max_frames) {
    return node_bus_dispatch_all(max_frames);
}

int node_bus_pending_count(void) {
    return pending_count;
}

int node_bus_count(void) {
    return node_count;
}

int node_bus_adopted_count(void) {
    int count = 0;
    for (int i = 0; i < node_count; i++) {
        if (nodes[i].adopted) count++;
    }
    return count;
}

static void fill_info(const NodeEntry* node, NodeBusNodeInfo* info) {
    memset(info, 0, sizeof(*info));
    safe_strcpy(info->name, node->name, sizeof(info->name));
    info->version_major = node->version_major;
    info->negotiated_minor = node->negotiated_minor;
    info->legacy = node->legacy;
    info->adopted = node->adopted;
    info->transport = node->transport;
    info->capabilities = node->capabilities;
    info->port = node->port;
    memcpy(info->tx_ids, node->tx_ids, sizeof(info->tx_ids));
    info->tx_count = node->tx_count;
    memcpy(info->rx_ids, node->rx_ids, sizeof(info->rx_ids));
    info->rx_count = node->rx_count;
    info->received = node->received;
    info->handler_rejections = node->handler_rejections;
    info->stock_tx_published = node->stock_tx_published;
    info->stock_tx_received = node->stock_tx_received;
    info->stock_tx_last_sequence = node->stock_tx_last_sequence;
}

int node_bus_discover(int index, NodeBusNodeInfo* info) {
    if (!info || index < 0 || index >= node_count) {
        return NODE_BUS_ERR_NOT_FOUND;
    }
    fill_info(&nodes[index], info);
    return NODE_BUS_OK;
}

int node_bus_find(const char* name, NodeBusNodeInfo* info) {
    NodeEntry* node = find_node(name);
    if (!node || !info) return NODE_BUS_ERR_NOT_FOUND;
    fill_info(node, info);
    return NODE_BUS_OK;
}

int node_bus_producer_of(uint32_t id, NodeBusNodeInfo* info) {
    if (!info) return NODE_BUS_ERR_NOT_FOUND;
    for (int i = 0; i < node_count; i++) {
        if (id_in(nodes[i].tx_ids, nodes[i].tx_count, id)) {
            fill_info(&nodes[i], info);
            return NODE_BUS_OK;
        }
    }
    return NODE_BUS_ERR_NOT_FOUND;
}

int node_bus_receiver_count(uint32_t id) {
    return receiver_count_excluding(id, NULL);
}

int node_bus_transport_probe(NodeBusTransport transport,
                             uint32_t reported_identity) {
    switch (transport) {
        case NODE_BUS_TRANSPORT_IN_PROCESS:
            return NODE_BUS_OK;
        case NODE_BUS_TRANSPORT_LOOPBACK:
            if (reported_identity == NODE_BUS_LOOPBACK_IDENTITY) {
                return NODE_BUS_OK;
            }
            stats.probes_rejected++;
            return record_reject(NODE_BUS_ERR_INVALID, NULL, 0);
        case NODE_BUS_TRANSPORT_ISA:
        case NODE_BUS_TRANSPORT_SCSI:
        case NODE_BUS_TRANSPORT_SERIAL:
        case NODE_BUS_TRANSPORT_PS2:
        case NODE_BUS_TRANSPORT_PATA:
        case NODE_BUS_TRANSPORT_SATA:
            /* Explicit probing only, and no driver to probe with:
             * report unavailable without touching any hardware or
             * guessing electrical/protocol semantics. */
            stats.probes_rejected++;
            return record_reject(NODE_BUS_ERR_TRANSPORT_UNAVAILABLE, NULL, 0);
        default:
            stats.probes_rejected++;
            return record_reject(NODE_BUS_ERR_INVALID, NULL, 0);
    }
}

const NodeBusStats* node_bus_stats(void) {
    return &stats;
}
