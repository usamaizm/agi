#ifndef NODE_BUS_H
#define NODE_BUS_H

/*
 * node_bus.h — CAN-bus-style plug-and-play module nodes.
 *
 * Direction (Usama, 2026-12-20): modules join like CAN bus nodes in
 * a car. A new or unknown module — one that is not among the 269
 * stock modules in x_macros.h — joins by presenting a self-describing
 * runtime descriptor (name, version, the message IDs it sends and
 * receives, transport, capabilities, and its own receiver handler).
 * No pre-wired handler table, fabric route, or registry entry has to
 * be built for it first: registration allocates it a real kernel
 * port, discovery lists it, and frames are addressed by message ID,
 * not by destination module. Every node that declared the ID in its
 * receive list gets the frame (the sender never receives its own).
 * Pending frames arbitrate like CAN: the lowest message ID wins,
 * deterministically; equal IDs keep publish order.
 *
 * Legacy compatibility (same direction): a legacy module joins ad
 * hoc through an adapter that translates its old descriptor format
 * (fixed-size name, one 11-bit transmit ID, one 11-bit receive ID,
 * 8-byte payloads, protocol version 0) into a native descriptor.
 * Legacy transports (ISA, SCSI, serial, PS/2, parallel ATA/PATA,
 * SATA) are handled by one bridge module: per-transport backends
 * live inside that bridge, never inside the modules it serves.
 * The bridge owns each wire protocol and its probing and
 * translates to common bus frames. Flux at the edges, stable
 * invariants at the core: transports and legacy formats churn
 * behind the bridge/adapter, while descriptor, arbitration, and
 * fail-closed admission stay fixed. This slice ships no hardware
 * driver and claims none: registering a node that declares a
 * hardware transport fails closed as unavailable, and probing never
 * touches hardware blindly — the only bridge that can register
 * today is the clearly labelled software loopback bridge, and only
 * after an explicit probe with the expected identity.
 *
 * Honest limits of this slice:
 * - The node's code must already be linked into the process; the
 *   descriptor carries a handler function pointer. This is
 *   plug-and-play at the bus/registration layer, not dynamic
 *   loading of unknown binaries.
 * - Stock modules join the same contract by adoption
 *   (node_bus_adopt): the descriptor attaches to the module's
 *   existing kernel port, its harness-installed handler stays
 *   behind a shim, and detach restores that handler without
 *   releasing the port. Startup adopts the 64 necessary modules
 *   (kernel-adjacent and mind keystone tiers, the remaining
 *   Tier-1 keystone tier, and the Tier-2 supporting tier; the
 *   canonical order lives in node_bus.c) with generated
 *   descriptors (node_bus_stock_descriptor): each declares its
 *   stock-partition receive ID and one typed transmit ID. After
 *   its stock handler accepts a local message, the shim
 *   publishes a NodeBusStockTxReport announcing that handled
 *   message on the TX ID. Six partition observers (router,
 *   cognition, event_bus, accumulators, registry, errors)
 *   declare the TX IDs in ranges that fit NODE_BUS_MAX_IDS and
 *   cross-observe each other in a ring, so every announcement
 *   has a receiver other than its sender; their shims validate
 *   and count the reports. This is observed typed traffic, not
 *   enforcement: untagged stock traffic still forwards
 *   unchanged and a failed announcement never changes the
 *   handled message's result. The remaining stock modules keep
 *   their existing harness wiring until their tier migrates.
 *   The node count is measured live (node_bus_count /
 *   node_bus_adopted_count), never a constant: adoption, joining,
 *   detach, and unplugging all move it.
 *   Router route learning is descriptor-driven: joining or
 *   adopting learns a refcounted MSG_NOTIFY route for every
 *   producer->receiver pair sharing a declared ID, leaving or
 *   detaching retires exactly those declarations, and explicit
 *   router policy always wins over a learned route. No traffic
 *   is sniffed and no route is learned for an undeclared pair.
 *   Fabric's explicit link table is not rewritten by learning.
 * - Descriptors are declarations inside one trusted process, not
 *   authentication. The frame tag rejects accidental bypass sends;
 *   it is not a security boundary against in-process code.
 * - Registration, unregistration, publish, and dispatch run on the
 *   reactor thread (or while it is quiescent), like the kernel
 *   registry they build on. This layer adds no threads or locks.
 *
 * Fail-closed rules: an unknown message (an ID the sender did not
 * declare, an ID no current node receives, or an untagged direct
 * send to a node) is rejected and recorded in NodeBusStats, never
 * delivered. Duplicate names, a transmit ID already claimed by
 * another node, incompatible versions, unknown capability bits,
 * and unavailable transports likewise reject registration with the
 * reason recorded. See docs/PROTOCOLS.md.
 */

#include "port.h"

#include <stddef.h>
#include <stdint.h>

#define NODE_BUS_MAX_NODES MAX_PORTS
#define NODE_BUS_MAX_IDS 16
#define NODE_BUS_MAX_PENDING 64
#define NODE_BUS_NAME_MAX 32
#define NODE_BUS_MAX_PAYLOAD MAX_MESSAGE_SIZE
/* Classic-CAN-sized legacy payload limit, enforced by the adapter. */
#define NODE_BUS_LEGACY_MAX_PAYLOAD 8
/* 29-bit extended-ID space; ID 0 is reserved as "no message". */
#define NODE_BUS_ID_MAX 0x1FFFFFFFu
/* Legacy descriptors carry 11-bit standard IDs only. */
#define NODE_BUS_LEGACY_ID_MAX 0x7FFu
/* Stock-partition IDs for adopted nodes: receive IDs
 * 0x10000..0x1003f and typed transmit IDs 0x11000..0x1103f,
 * assigned by generated-descriptor index (64 necessary modules,
 * slices 1-4). Adopted nodes receive reports on RX_BASE+index
 * and announce handled local messages on TX_BASE+index. */
#define NODE_BUS_STOCK_RX_BASE 0x10000u
#define NODE_BUS_STOCK_TX_BASE 0x11000u
#define NODE_BUS_STOCK_DESCRIPTOR_COUNT 64u
#define NODE_BUS_STOCK_TX_MAGIC 0x53545852u /* "STXR" */
#define NODE_BUS_PROTOCOL_MAJOR 1
#define NODE_BUS_PROTOCOL_MINOR 1
/* Identity a software loopback bridge must report when probed. */
#define NODE_BUS_LOOPBACK_IDENTITY 0x4C4F4F50u /* "LOOP" */

/* Typed stock TX payload: bus telemetry announcing one local
 * message the sender's stock handler accepted. It carries no
 * payload content, only its type and size, so consumers observe
 * that an exchange happened without a second copy of the data.
 * sequence is per-sender, starting at 1, and advances on every
 * announcement attempt. */
typedef struct {
    uint32_t magic;        /* NODE_BUS_STOCK_TX_MAGIC */
    uint32_t tx_id;        /* sender's stock TX ID */
    uint32_t report_id;    /* sender's stock RX/report ID */
    uint32_t message_type; /* MessageType of the handled message */
    uint32_t payload_size; /* handled payload size in bytes */
    uint32_t reserved;     /* must be 0 */
    uint64_t sequence;     /* per-sender, nonzero */
} NodeBusStockTxReport;

/* Capability bits a descriptor may declare. PRODUCE/CONSUME are
 * derived from the ID lists and normalized by registration; the
 * caller declares LEGACY_ADAPTER / LOOPBACK. Unknown bits reject:
 * the bus does not guess at semantics it does not implement. */
#define NODE_BUS_CAP_PRODUCE (1u << 0)
#define NODE_BUS_CAP_CONSUME (1u << 1)
#define NODE_BUS_CAP_LEGACY_ADAPTER (1u << 2)
#define NODE_BUS_CAP_LOOPBACK (1u << 3)
#define NODE_BUS_CAP_KNOWN_MASK 0xFu

typedef enum {
    NODE_BUS_OK = 0,
    NODE_BUS_ERR_INVALID = -1,    /* malformed descriptor/frame */
    NODE_BUS_ERR_DUPLICATE = -2,  /* name already taken (incl. stock) */
    NODE_BUS_ERR_CONFLICT = -3,   /* transmit ID claimed by another node */
    NODE_BUS_ERR_VERSION = -4,    /* incompatible protocol version */
    NODE_BUS_ERR_UNKNOWN_MESSAGE = -5, /* undeclared/untagged message ID */
    NODE_BUS_ERR_NO_RECEIVER = -6,     /* no current node receives the ID */
    NODE_BUS_ERR_FULL = -7,       /* node table / pending queue / ports full */
    NODE_BUS_ERR_TRANSPORT_UNAVAILABLE = -8, /* no driver for that transport */
    NODE_BUS_ERR_NOT_FOUND = -9,  /* no such node */
    NODE_BUS_ERR_BLOCKED = -10    /* a receiver mailbox is full; frame kept */
} NodeBusResult;

/* Transport a node fronts, through the one legacy bridge module
 * for hardware transports. Only IN_PROCESS and the software
 * LOOPBACK bridge can register in this slice; the hardware
 * transports name the bridge backends the design calls for and
 * fail closed until a real driver exists inside the bridge. */
typedef enum {
    NODE_BUS_TRANSPORT_IN_PROCESS = 0,
    NODE_BUS_TRANSPORT_LOOPBACK,
    NODE_BUS_TRANSPORT_ISA,
    NODE_BUS_TRANSPORT_SCSI,
    NODE_BUS_TRANSPORT_SERIAL,
    NODE_BUS_TRANSPORT_PS2,
    NODE_BUS_TRANSPORT_PATA,
    NODE_BUS_TRANSPORT_SATA
} NodeBusTransport;

/* One delivered frame. data is valid only during the handler call. */
typedef struct {
    uint32_t id;
    char sender[NODE_BUS_NAME_MAX];
    const unsigned char* data;
    size_t size;
} NodeBusFrame;

/* The node's own receiver logic. Return 0 to accept the frame;
 * any other value is recorded as a handler rejection and reported
 * to kernel supervision like any other module handler result. */
typedef int (*NodeBusHandler)(const NodeBusFrame* frame, void* state);

/* Self-describing runtime descriptor: everything the bus needs to
 * admit, discover, and route to the node, supplied by the node
 * itself at join time. version_minor newer than the bus negotiates
 * down to the bus minor (minor revisions are additive-optional);
 * a different major rejects. run/state are the optional autonomous
 * callback, activated by the kernel exactly like a stock module's. */
typedef struct {
    const char* name; /* [a-z0-9_], 1..31 chars, not "system" */
    uint16_t version_major;
    uint16_t version_minor;
    const uint32_t* tx_ids; /* message IDs this node sends */
    size_t tx_count;
    const uint32_t* rx_ids; /* message IDs this node receives */
    size_t rx_count;
    uint32_t capabilities;
    NodeBusTransport transport;
    NodeBusHandler handler; /* required when rx_count > 0 */
    void* state;
    void (*run)(void* state);
} NodeBusDescriptor;

/* Caller-owned ID storage a generated stock descriptor points
 * into; it must outlive the node_bus_adopt call (adoption copies
 * the IDs, so stack storage is fine). */
typedef struct {
    uint32_t tx_ids[2];
    uint32_t rx_ids[2];
} NodeBusStockIds;

/* Generate the descriptor for one adopted stock node by index
 * (0..NODE_BUS_STOCK_DESCRIPTOR_COUNT-1, canonical adoption
 * order) or by name. The descriptor declares exactly one typed
 * transmit ID (NODE_BUS_STOCK_TX_BASE + index) and one receive
 * ID (NODE_BUS_STOCK_RX_BASE + index), in-process transport, and
 * PRODUCE|CONSUME capabilities; handler/state/run are NULL
 * because adoption keeps the stock handler. Fail-closed: NULL
 * outputs reject INVALID, an out-of-range index or unknown name
 * rejects NOT_FOUND, and outputs are untouched on rejection.
 * Generation is pure: it registers nothing and claims no ID
 * until node_bus_adopt admits the descriptor, where a transmit
 * ID already claimed by another node rejects CONFLICT. */
int node_bus_stock_descriptor_at(size_t index,
                                 NodeBusDescriptor* out,
                                 NodeBusStockIds* ids);
int node_bus_stock_descriptor(const char* name,
                              NodeBusDescriptor* out,
                              NodeBusStockIds* ids);

/* Legacy (protocol version 0) descriptor, as an old module found
 * in the wild would present it: fixed-size zero-padded name, a
 * single transmit and/or receive ID (0 = none), and a handler with
 * the old signature. The adapter translates it; nothing about the
 * legacy module has to change, and the 269 stock modules are
 * untouched by its joining. */
typedef int (*NodeBusLegacyHandler)(uint16_t id,
                                    const unsigned char* data,
                                    size_t size, void* context);
typedef struct {
    char name[NODE_BUS_NAME_MAX]; /* nonempty, zero-padded */
    uint16_t protocol_version;    /* 0 = legacy format */
    uint16_t tx_id;               /* 11-bit, 0 = sends nothing */
    uint16_t rx_id;               /* 11-bit, 0 = receives nothing */
    NodeBusTransport transport;
    NodeBusLegacyHandler handler; /* required when rx_id != 0 */
    void* context;
} NodeBusLegacyDescriptor;

/* Discovery snapshot: a copy of what a registered node declared,
 * plus its kernel port and delivery counters. */
typedef struct {
    char name[NODE_BUS_NAME_MAX];
    uint16_t version_major;
    uint16_t negotiated_minor;
    int legacy; /* 1 when joined through the legacy adapter */
    int adopted; /* 1 when a stock port adopted via node_bus_adopt */
    NodeBusTransport transport;
    uint32_t capabilities;
    int port;
    uint32_t tx_ids[NODE_BUS_MAX_IDS];
    size_t tx_count;
    uint32_t rx_ids[NODE_BUS_MAX_IDS];
    size_t rx_count;
    unsigned long received;
    unsigned long handler_rejections;
    unsigned long stock_tx_published; /* announcements queued */
    unsigned long stock_tx_received;  /* reports validated here */
    uint64_t stock_tx_last_sequence;  /* last report observed */
} NodeBusNodeInfo;

typedef struct {
    unsigned long registered;
    unsigned long unregistered;
    unsigned long adopted;
    unsigned long detached;
    unsigned long published;
    unsigned long dispatched;   /* frames that won arbitration */
    unsigned long deliveries;   /* per-receiver mailbox deliveries */
    unsigned long rejected_registrations;
    unsigned long rejected_publishes;
    unsigned long unknown_messages; /* fail-closed, never delivered */
    unsigned long handler_rejections;
    unsigned long arbitration_blocked;
    unsigned long probes_rejected;
    unsigned long learned_routes; /* learned router rules currently held */
    unsigned long stock_tx_published;
    unsigned long stock_tx_received;
    unsigned long stock_tx_rejected; /* announcement publish failures */
    /* Most recent rejection, for diagnosis. */
    char last_rejected_name[NODE_BUS_NAME_MAX];
    uint32_t last_rejected_id;
    int last_reject_reason; /* NodeBusResult */
} NodeBusStats;

/* Clear the node table, pending frames, and stats. Call after
 * kernel_init() and before registering nodes; call again only
 * while quiescent, after the kernel ports have been reset. */
void node_bus_init(void);

/* Register a self-describing node. On success the node owns a
 * kernel port and is discoverable; no table elsewhere is edited.
 * Returns NODE_BUS_OK or a negative NodeBusResult (recorded). */
int node_bus_register(const NodeBusDescriptor* descriptor);

/* Register a legacy module through the adapter. Version 0 is
 * translated; any other version rejects fail-closed (recorded):
 * version 1 modules use node_bus_register, and a future version
 * the adapter does not understand is never guessed at. */
int node_bus_register_legacy(const NodeBusLegacyDescriptor* descriptor);

/* Unregister a node (quiescent only, like kernel_unregister_module):
 * its port is released and its transmit IDs are freed for a future
 * node. Pending frames it published are dropped at dispatch. */
int node_bus_unregister(const char* name);

/* Stock handler signature, as installed by the harness. */
typedef int (*NodeBusStockHandler)(const Message* msg);

/* Adopt an existing stock module onto the bus: descriptor->name
 * must already own a kernel port, and stock_handler must be the
 * handler currently installed for it. No new port is allocated.
 * A shim replaces the kernel handler: tagged bus frames are
 * validated (declared receive ID, sender declared the transmit
 * ID) and forwarded to stock_handler as the original Message;
 * untagged stock traffic forwards unchanged, so existing direct
 * sends keep working during migration. descriptor->handler/run/
 * state are ignored for adopted nodes (the stock module keeps
 * its own). Generated stock descriptors declare a typed
 * transmit ID; the claim reserves the producer identity
 * fail-closed (another node claiming it rejects CONFLICT)
 * without flipping enforcement on untagged stock traffic. An
 * adopted node claiming a stock TX-partition ID announces each
 * accepted local message as a typed NodeBusStockTxReport (see
 * above); a node declaring stock TX IDs consumes those reports
 * in the shim, validated and counted in NodeBusNodeInfo,
 * without forwarding bus telemetry to its stock handler.
 * Returns NODE_BUS_OK
 * or a negative NodeBusResult (recorded): NOT_FOUND when no such
 * stock port exists, DUPLICATE when already a node, CONFLICT on
 * a claimed transmit ID. */
int node_bus_adopt(const NodeBusDescriptor* descriptor,
                   NodeBusStockHandler stock_handler);

/* Detach an adopted node: restore its stock handler and drop the
 * descriptor; the kernel port and module stay registered.
 * node_bus_unregister on an adopted node means exactly this.
 * Detaching a joined (non-adopted) node rejects INVALID. */
int node_bus_detach(const char* name);

/* Publish a frame by message ID. The sender must be registered and
 * must have declared the ID; at least one other current node must
 * receive it. The frame queues for arbitration and wakes a blocked
 * reactor; delivery happens when the kernel poll arbitrates it
 * (node_bus installs its dispatcher as the kernel bus dispatch
 * hook on init/register/adopt/publish, so reactor_loop(),
 * kernel_run(), and the harness pump all dispatch), or when
 * node_bus_dispatch_* is called directly. */
int node_bus_publish(const char* sender, uint32_t id,
                     const void* data, size_t size);

/* Publish through the legacy format: the sender must be a legacy
 * node, the ID 11-bit, the payload at most 8 bytes. The translated
 * frame then arbitrates and delivers exactly like a native one. */
int node_bus_publish_legacy(const char* sender, uint16_t id,
                            const void* data, size_t size);

/* Arbitrate and deliver one pending frame: lowest ID wins, equal
 * IDs in publish order (the kernel poll runs this via the dispatch
 * hook each causal round; direct calls remain valid for tests and
 * quiescent use). Delivery enqueues the frame on each
 * receiver's kernel mailbox; handlers run when the kernel polls,
 * like every other module. Returns 1 when a frame dispatched, 0
 * when none is pending, or a negative NodeBusResult. A frame whose
 * sender/receivers vanished is dropped fail-closed (recorded); a
 * frame blocked by a full receiver mailbox is kept for retry. */
int node_bus_dispatch_one(void);

/* Dispatch up to max_frames pending frames in arbitration order.
 * Returns how many dispatched; stops early only when blocked. */
int node_bus_dispatch_all(int max_frames);

int node_bus_pending_count(void);
/* Live, measured counts: all nodes, and the adopted-stock subset.
 * Both move as modules join, adopt, detach, and unplug. */
int node_bus_count(void);
int node_bus_adopted_count(void);

/* Discovery: enumerate registered nodes, look one up by name, find
 * the (unique) producer of a message ID, or count its receivers. */
int node_bus_discover(int index, NodeBusNodeInfo* info);
int node_bus_find(const char* name, NodeBusNodeInfo* info);
int node_bus_producer_of(uint32_t id, NodeBusNodeInfo* info);
int node_bus_receiver_count(uint32_t id);

/* Explicit, safe probing: the caller reports an identity it read
 * through a known-safe path; this never probes hardware itself.
 * Only the software loopback bridge can pass today, and only with
 * NODE_BUS_LOOPBACK_IDENTITY. Hardware transports report
 * unavailable until their bridge driver exists. */
int node_bus_transport_probe(NodeBusTransport transport,
                             uint32_t reported_identity);

const NodeBusStats* node_bus_stats(void);

#endif
