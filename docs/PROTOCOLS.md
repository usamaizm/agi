# Protocols — how information flows between modules

This document describes the communication protocols that exist in
the code today. It is kept honest: if a behavior is not listed
here as implemented, it is not implemented. The design intent
behind these protocols is in `NERVOUS_SYSTEM.md`; this document is
the ground truth for what actually runs.

## 1. Transport

The application runtime's default and only automatically wired transport remains the in-process port queues (`port.c`). Every module owns one bounded queue; sends copy payloads into that queue and wake the reactor.

An isolated raw Ethernet UDP prototype exists in `ethernet_udp.c/.h`, backed by `interconnect_wire.c/.h`. It sends test datagrams between independent processes, but it is not encrypted, is not registered with the runtime provider registry, and cannot inject messages into kernel mailboxes: `agi_udp_transport_register_provider()` and `agi_udp_transport_poll_kernel()` always fail closed. The callback-based authentication seam has been removed. A strict OpenSSL 3.5+ QUIC/TLS policy layer exists in `security/pqc_quic_tls.c/.h` (hybrid key exchange, ML-DSA-65 peer authentication), and a POSIX live QUIC transport is merged in `security/pqc_quic_transport.c/.h` with bounded handshake deadlines, per-tenant byte backpressure, replay detection, and stalled-peer timeout tests. It is not registered as a runtime provider and remote kernel ingress remains disabled, so production inter-node communication remains disabled. See [Post-quantum security](POST_QUANTUM_SECURITY.md) and [Ethernet UDP provider](ETHERNET_UDP_PROVIDER.md).

Message envelope (`Message`, `port.h`): `from_port`, `to_port`,
`type`, `size`, `data[MAX_MESSAGE_SIZE]`, `timestamp` (seconds),
`ts_ns` (monotonic nanoseconds, for latency measurement),
`user_data` (correlation word, see §3), and remote-ingress metadata (`is_remote`, `remote_source`, `remote_principal`). The current test-seam remote messages use `from_port == -2`; that value is not a local module port. This metadata does not itself prove cryptographic authentication. A send to a full queue is
refused and counted (`port_dropped`).

An optional capability-driven provider registry now exists in `interconnect.c/.h`, alongside the original path adapter API. Providers advertise transport class, capabilities, protocol revision, payload limits, and priority. Callers can explicitly permit legacy/software paths; `interconnect_send_auto` falls back to lower-priority providers only on unavailable/not-ready results. No physical hardware provider is shipped. Startup registers the existing in-process bus as a low-priority software fallback. The UDP prototype cannot be registered: `agi_udp_transport_register_provider()` and `agi_udp_transport_poll_kernel()` fail closed (see above), so no configuration enables it as a runtime provider today. See [Hardware fabric](HARDWARE_FABRIC.md) for architecture, compatibility policy, and implementation limits.

### Event-driven activation

Every module is event-driven by default. A module's message handler and
autonomous callback are activated only when its mailbox receives a message
or an explicit `kernel_wake_module(name)` control token. Idle modules are
not swept, polled, or periodically invoked. The reactor blocks on the
shared port fabric until a message, shutdown request, or explicitly
scheduled timer deadline arrives. A 250 ms wait fallback exists only to observe
signal-handler shutdown flags; timeout expiry never activates application work.

The kernel has no tick counter, periodic activation flag, or compatibility
sweep. Uptime is elapsed monotonic time used only for diagnostics. Timers
are explicit one-shot or periodic deadline events; the reactor does not
create a heartbeat timer.

Within one mailbox drain, handler results are supervised per message. A
rejected message remains a failure, but does not suppress an autonomous
callback when another message in that same drain was successfully accepted.
The callback runs at most once per drain; an invalid-only drain does not
activate it. A signal-driven shutdown completes the current mailbox drain,
then stops dispatching other queued work so shutdown cleanup can drop it.

This version removes the old periodic callback behavior. Modules that
previously relied on being called without receiving events must be changed
to schedule a meaningful timer, subscribe to the event that makes them
runnable, or be invoked explicitly by a producer.

While the reactor is quiescent, `kernel_replace_module()` can swap a
registered module's state and callbacks without changing its name, port,
priority, or queued messages. A replacement must honor that module's existing
message contract; its caller owns initialization and cleanup of replacement
state. This is an implementation seam, not a dynamic-library loader or
permission to change routing and state contracts at runtime. The contract
constrains how modules communicate, not their internal strategies or the
behavior of their combinations. New compositions remain possible; emergent
behavior is an empirical question, not a property this mechanism guarantees.

The kernel dispatches callbacks serially on the reactor thread in this
stage. Event-driven activation is implemented; concurrent worker execution
and per-module state ownership are still required before callbacks execute
asynchronously in parallel.

## 2. Adaptive work arbitration

The scheduler is a capability-oriented event queue, not a tick/interval
selector. Producers submit work when an event occurs; execution capacity
requests the next item with `scheduler_next_work`. Work carries a stable
ID, target capability, priority, urgency, importance, novelty, estimated
cost, enqueue time, and optional monotonic deadline. Selection also accounts
for waiting-time aging and observed runtime estimates.

Capabilities are explicitly registered and can be enabled, disabled, or
unregistered. The queue is bounded; unknown/disabled capabilities,
duplicate IDs, invalid work, and full queues are rejected. Pending work can
be cancelled. Completion feedback updates per-capability runtime and
reliability estimates; reliability remains telemetry and does not silently
disable a capability. Scoring weights and the scoring function are
replaceable without changing queue mechanics.

There are no tick, interval, or periodic selection APIs. The kernel submits
one work item for each ready mailbox and uses the scheduler's selected order
to decide which module is dispatched next. Causal messages emitted by a
handler are discovered in subsequent arbitration rounds, with a bounded
64-round budget per reactor pass to prevent unbounded monopolization. If the
budget is exhausted, the reactor immediately yields and resumes with queued
work. Scheduler state is owned by the reactor thread. Dispatch remains serial
until the bounded worker runtime is introduced; adaptive priority now affects
real message handling, not just a standalone queue test.

Queued node-bus frames arbitrate inside the same poll: `node_bus` installs
its dispatcher as the kernel bus dispatch hook
(`kernel_set_bus_dispatch_hook`), and `kernel_poll_once` calls it at the
start of every causal round (at most 64 frames per round), moving frames
into receiver mailboxes before scanning for ready work. A frame published
before the poll, or by a handler during a drain (typed TX announcements
included), is therefore delivered and handled in that same poll within the
64-round budget; a frame blocked by a full receiver mailbox stays queued
and retries in the next round after the drain. Publishing wakes a blocked
reactor. The hook is an inversion seam — the kernel has no link dependency
on the bus layer, `kernel_init` clears it, and manual
`node_bus_dispatch_*` calls remain valid for tests and quiescent use. This
covers `reactor_loop`, `kernel_run`, and the harness pump alike, since all
three poll the kernel.

## 3. System bus and fabric

The system-wide communication facade is `bus.c` / `bus.h`. New
integrations can use `bus_send`, `bus_send_typed`,
`bus_broadcast`, and the receive helpers instead of depending
directly on kernel internals. The bus resolves module names to
kernel-owned ports and delegates delivery to `kernel_send` /
`kernel_broadcast`; it owns no second queue. Existing producers
are being migrated incrementally.

The topology layer is `fabric.c` / `fabric.h`. A fabric connection
declares a source, destination, and message type, and installs the
corresponding rule in `router.c`. `fabric_send` only sends over a
declared connection. Actual delivery still follows the existing
kernel → port transport path, including bounded queues and router
accounting. Explicit denials are recorded but are not yet a global
delivery block.

These layers have distinct responsibilities:

- `fabric`: logical topology and connection declarations
- `bus`: stable system-wide messaging API
- `kernel` / `router`: module dispatch and connection policy
- `port`: bounded in-process transport
- `event_bus`: typed event log and event subscriptions
- `node_bus`: CAN-bus-style plug-and-play node registration, discovery, and message-ID arbitration (below)

### Runtime composition harness

`harness.c` / `harness.h` are the startup wiring point for the currently
implemented integration paths. After module registration and initialization,
`init.c` calls `harness_init()` and `harness_connect()`. The harness installs the real handlers for `working_memory`, `event_bus`,
`episodic_memory`, and `sensors`; installs cognition's typed observation
handler as a separate fifth handler whose readiness does not affect the
Milestone A connected predicate; subscribes working memory to the three
built-in queue/RSS/drop sensors; subscribes episodic memory to event-bus
notifications; and declares the thirteen current fabric routes (four
intended nervous-system channels plus the nine implemented message
paths, including `system -> io` `MSG_NOTIFY` for stdin sensory
ingress and `io -> cognition` `MSG_OBSERVATION` for typed text
utterances from one-shot input). Its status snapshot reports successful wiring and
failures. Calls are idempotent within one process startup.

The harness composes existing services; it is not another message queue or
scheduler. All 269 registered modules have dedicated fail-closed handlers (#245),
but most are state/validate-only, and fabric declarations do not mean
every producer has migrated to `fabric_send`.
The router's current migration behavior still records undeclared/denied sends
without globally blocking delivery. See the module-maturity and protocol
limits above.

### Plug-and-play nodes, legacy adapters, and transport bridges

`node_bus.c` / `node_bus.h` implement the CAN-bus direction
(2026-12-20): a module that is not in the stock registry joins at
runtime by presenting a self-describing descriptor — name, protocol
version, the message IDs it sends and receives, transport,
capabilities, and its own receiver handler. Registration allocates
it a real kernel port and makes it discoverable
(`node_bus_discover` / `node_bus_find` / `node_bus_producer_of`);
no harness handler table, fabric route, or registry entry is built
for it first, and the handler is the node's own receiver logic, not
a gate the system pre-builds. Frames are addressed by message ID
(29-bit space, ID 0 reserved), not by destination: every node that
declared the ID receives the frame, except the sender. Pending
frames arbitrate like CAN — lowest ID wins deterministically, equal
IDs in publish order — then deliver onto the receivers' kernel
mailboxes, where handlers run and are supervised exactly like stock
modules. The stock registry count (269 at this writing) is not a
constant of the design: joined nodes raise the live module count
and unplugging lowers it, and stock placeholders may retire or
migrate to nodes over time without changing this contract.

Fail-closed rules, all recorded in `NodeBusStats` with the most
recent rejection named: a duplicate name (including collision with
a stock module port), a transmit ID already claimed by another node
(two producers for one ID is a bus conflict, as on CAN), an
incompatible protocol major version, unknown capability bits, and
malformed descriptors reject registration; a newer minor version
negotiates down and discovery reports the negotiated value. An
unknown message — an ID the sender never declared, an ID no current
node receives, or an untagged direct send that bypasses arbitration
— is rejected and never delivered. A frame blocked by a full
receiver mailbox stays pending for retry instead of delivering
partially.

Legacy compatibility is retained: a legacy module found in the wild
joins ad hoc through an adapter (`node_bus_register_legacy`) that
translates its old descriptor format — fixed-size zero-padded name,
one 11-bit transmit ID and/or one 11-bit receive ID, 8-byte payload
limit, protocol version 0 — into a native descriptor, with
translated frames delivered in both directions. Any other legacy
protocol version rejects fail-closed; the adapter never guesses at
a format it does not understand, and oversize frames are rejected
rather than truncated into a legacy module.

Legacy transports — ISA, SCSI, serial, PS/2, parallel ATA/PATA,
SATA — are handled by one bridge module, never by legacy code
inside the modules themselves: per-transport backends live inside
that bridge, which joins the bus as a node whose descriptor
declares the transport and capabilities it fronts, owns each wire
protocol and its identification, and translates between wire
frames and common bus frames. Flux at the edges, stable invariants
at the core: transports and legacy formats churn behind the
bridge/adapter while descriptor, arbitration, and fail-closed
admission stay fixed. Probing is explicit and safe: a caller reports an
identity read through a known-safe path, and nothing probes
hardware blindly or guesses electrical/protocol semantics. This
slice ships no hardware driver and claims none: registering or
probing a hardware transport fails closed as unavailable until its
bridge driver exists. The only bridge that can register today is
the clearly labelled software loopback bridge
(`NODE_BUS_TRANSPORT_LOOPBACK`, exercised in `tests/test_node_bus.c`
as a mock), which requires the expected probe identity and the
loopback capability bit.

Stock modules join the same contract by adoption
(`node_bus_adopt` / `node_bus_detach`, stock-registration slices 1–4):
the descriptor attaches to the module's existing kernel port — no
second port — and its harness-installed handler stays behind a
shim that validates tagged bus frames and forwards untagged stock
traffic unchanged, so direct sends keep working during migration.
Detach restores the stock handler and keeps the port; unregister
on an adopted node means detach. The node table cap is the kernel
port cap (`MAX_PORTS`), not a fixed node quota, and the counts are
measured live (`node_bus_count` / `node_bus_adopted_count`):
adoption, joining, detach, and unplugging all move them. Startup
adopts the 64 necessary modules — the kernel-adjacent and mind
keystone tiers, the remaining Tier-1 keystone tier (event_bus,
sensors, vision, hearing, motor, io, language, identity, ethics,
morals, safety), and the Tier-2 supporting tier — with generated
descriptors (`node_bus_stock_descriptor` /
`node_bus_stock_descriptor_at`, canonical adoption order in
`node_bus.c` as the single source): each declares a
stock-partition receive ID (`0x10000`–`0x1003f`) and one typed
transmit ID (`0x11000`–`0x1103f`). Placeholder/unavailable
interfaces (vision/hearing/motor, ip/socket/speech) adopt without
claiming a device or network backend, and `error`/`errors` are
distinct nodes. Generation is pure and fail-closed (unknown name /
out-of-range index reject with outputs untouched); the TX claim is
admitted only by `node_bus_adopt`, where a second producer for the
same TX ID rejects `CONFLICT`. After an adopted stock handler
accepts a local message, the shim publishes a
`NodeBusStockTxReport` (magic, TX/report IDs, handled message type
and payload size, per-sender sequence; no payload content) on its
TX ID. Six partition observers declare the TX IDs in ranges that
fit `NODE_BUS_MAX_IDS` — router (indices 0–6), cognition (7–20),
event_bus (21–31), accumulators (32–45), registry (46–59), and
errors (60–63) — and cross-observe each other in a ring (each also
declares the next observer's TX ID), so every announcement has a
receiver other than its sender, which publishing requires. Their
shims validate the exact report contract against the sender's
declared partitions and count the observed exchange
(`stock_tx_received`, per-node and in `NodeBusStats`) without
forwarding bus telemetry to the stock handler. Malformed reports
fail closed. `harness_pump_once` dispatches queued bus frames and
delivers them in the same pump. This is telemetry, not
enforcement: untagged stock traffic still forwards unchanged, and
a failed announcement (no receiver, full queue) is counted in
`stock_tx_rejected` without changing the handled message's result.
An undeclared ID still fails `UNKNOWN_MESSAGE`. The remaining
stock modules adopt tier by tier as their traffic migrates.

Three semantic typed-TX pairs exist on top of the telemetry.
First: `sensors` -> `world_model`
(`semantic_tx_observation.c/.h`).
Their generated descriptors additionally declare
`SEMANTIC_TX_OBSERVATION_ID` (`0x12000`), transmit for `sensors`
and receive for `world_model`; every other descriptor is
unchanged. The payload carries content — one conditioned sensor
`Observation` plus its caller-declared grounding binding
(sensor name, entity, predicate, unit) — under an exact-size,
magic, major-version, nonzero strictly-increasing sequence, and
field-bounds contract. The `world_model` handler validates
fail-closed (malformed, wrong-version, replayed, oversize, or
source/binding-mismatched frames reject counted, store
untouched) and grounds accepted frames as PROPOSED world-model
facts in the harness knowledge base; there is no promote path.
`agi ground` is the production caller: it samples the built-in
sensors, publishes semantic frames, and reports the consumer's
grounded/duplicate/rejected counters. Consumption counters move
only on frames that actually arrive and act — observed exchange
evidence, distinct from assembly seed corroboration, which is
descriptor evidence only. Untagged legacy traffic and telemetry
reports are unchanged and no enforcement flips. Limits: one
pair, caller-declared bindings, in-process facts, descriptors
are not authentication.

Second pair: `reasoning` -> `planning`
(`semantic_tx_conclusion.c/.h`, ID `0x12001`). The adopted
`reasoning` descriptor additionally declares it transmit;
`planning` is a Tier-0 substrate with no stock descriptor, so
it joins the bus plug-and-play with a self-describing
descriptor declaring only that receive ID. The payload carries
one reasoning consult outcome (subject/predicate/object,
verified flag, support/contradiction sums, premise assertion
ids) under the same exact-size/magic/major-version/sequence/
field-bounds contract. The consumer is honest about
epistemics: a verified conclusion is counted and creates
nothing; an unverified consult is a measured knowledge gap and
creates one learning plan for the subject unless an active
plan already exists (counted duplicate). Nothing is accepted,
promoted, or written to a knowledge store. The production
caller is cognition's knowledge-query drain, which publishes
every consult outcome (direct or chain-verified); publish
refusal in an isolated harness is counted and changes nothing
there. Limits: subject/predicate/object bounded to 48/32/48
bytes so the frame fits the bus payload bound, plan target is
the subject verbatim, descriptors are not authentication.

Third pair: `memory` -> `reasoning`
(`semantic_tx_recall.c/.h`, ID `0x12002`). Both are adopted
stock descriptors: `memory` additionally declares it transmit
and `reasoning` additionally declares it receive, beside its
conclusion transmit ID from the second pair. The payload
carries one recalled verbatim memory item (content,
short/long-term kind, importance, cycle timestamp, access
count, cited assertion id or -1) under the same
exact-size/magic/major-version/sequence/field-bounds contract.
The consumer is honest about epistemics: a recalled item is a
record that something was stored, not evidence it is true, so
reasoning records the content as an unverified hypothesis at
neutral confidence 0.5 — importance is audit data and is
explicitly not used as confidence, and a cited assertion id
is provenance, not verification. A repeat recall of content
that already stands as a hypothesis is a counted duplicate.
Nothing is verified, accepted, promoted, or written to a
knowledge store. The production caller is the `agi recall`
one-shot, which publishes the retrieved persistent-memory item
and reports whether reasoning recorded it; publish refusal
(content over the 64-byte claim bound, nodes not joined) is
counted and the recall answer is unchanged. Limits: content
bounded to reasoning's 64-byte claim field, descriptors are
not authentication.

Honest limits: a node's code must already be linked into the
process (the descriptor carries a handler function pointer) — this
is plug-and-play at the bus/registration layer, not dynamic loading
of unknown binaries.
Router routes are learned from descriptors: joining or adopting
learns a refcounted `MSG_NOTIFY` route for every
producer→receiver pair sharing a declared ID, leaving or
detaching retires exactly those declarations, and explicit router
policy (allow or deny, whenever installed) always wins over a
learned route, so declared node frames are counted allowed by the
router send hook rather than undeclared. No traffic is sniffed, no
route is learned for an undeclared pair, and fabric's explicit
link table is not rewritten by learning. Descriptors are
declarations inside one trusted
process, not authentication.

## 4. Message taxonomy

Defined in `port.h` (`MessageType`), conventions in
`protocols.h`. If this table and `protocols.h` disagree, the code
wins.

| Type | Payload convention | Producers today | Consumers today |
| --- | --- | --- | --- |
| `MSG_NOTIFY` | `float` = sensor reading; string = named event notice | `sensors.c` (subscriptions), `event_bus.c` (publish notices) | `working_memory`, `event_bus` |
| `MSG_REQUEST` | string: "remember/do this" | `agi modules command` (`module_command.c`), tests | `working_memory`, `goal`, `io`, `safety`, `speech` |
| `MSG_RESPONSE` | responder-defined; echoes request's `user_data` | `working_memory` (stored chunk name) | `module_command.c` (correlated await) |
| `MSG_BROADCAST` | any | `kernel_broadcast` | `event_bus` (records) |
| `MSG_TIMER` | `uint32_t SENSORS_TIMER_MAGIC` for periodic sensor activation; other timers define their own payload | `timer.c` | `sensors` (samples + publishes on accept) |
| `MSG_ERROR` | string describing the failure | callers | `event_bus` (records as `ERROR_RAISED`) |
| `MSG_SHUTDOWN` | none | — | reserved, unused |
| `MSG_OBSERVATION` | `Observation` (sensor) or `TextObservation` (text) struct (`observation.h`), selected by exact payload size | `sensors.c`, `harness.c` (from the `io` port) | `cognition` |
| `MSG_NONE` | — | — | unused |

Thirty modules currently install real handlers beyond the supervision
default: `working_memory`, `event_bus`, `episodic_memory`, `sensors`,
`cognition`, six periphery modules, six memory-cluster modules, six
affect-cluster modules, six values-cluster modules (`morals`, `ethics`,
`faith`, `safety`, `restrictions`, `danger`), and `goal`. Every other
module still uses the default handler, which rejects unhandled messages with a failure result. These modules do not implement message handling.
That is the honest state of adoption; `NERVOUS_SYSTEM.md` §6.4
gives the migration order for the rest.

The `goal` handler accepts a fixed-size `GoalCommandMsg` in a local
`MSG_REQUEST`: create, activate, update progress, complete, fail, or cancel.
Creation validates a bounded NUL-terminated description and priority in
[0,1]. Other commands require zeroed unused fields and a valid state
transition. Remote-origin, wrong-type, wrong-size, malformed, and unknown
commands are rejected without mutating goal state. This handler does not
execute a plan or external action; completion remains an explicit
caller-reported outcome.

## 5. Request/response

`proto_request(from, to, data, size, corr_id)` sends `MSG_REQUEST`
with the correlation id in `Message.user_data`. The responder
replies with `proto_respond(from, &request, data, size)`, which
sends `MSG_RESPONSE` back to the requester's port echoing the same
`user_data`. Requests from the system port (-1) get no reply
(there is nowhere to send it). `working_memory` acknowledges every
stored chunk name this way.

The production caller is `agi modules command <module>
[--timeout-ms <ms>] <payload...>` (`module_command.c`): it sends
one `MSG_REQUEST` from a dedicated reply port with a fresh
correlation id, pumps dispatch, and awaits one `MSG_RESPONSE`
from the target module's port echoing that id (default timeout
1000 ms, bounds 0–60000). A correlated reply is printed (binary
envelopes by size, never as fake text) and exits 0. No correlated
reply within the timeout is a counted abstention — mismatched
replies are discarded and counted, nothing is resent (the handler
may already have acted), and the command exits 3. Unknown module
or send failure exits 1. On main only `working_memory` replies;
command handlers that accept without replying (`goal`, `io`,
`safety`, `speech`) therefore abstain until their reply frames
land — the abstention says so instead of inventing an answer.
(there is nowhere to send it). There is no timeout, retry, or
matching machinery — correlating responses is the requester's job.
`working_memory` acknowledges every stored chunk name this way.
The other `MSG_REQUEST` command handlers reply the same way with
typed `*CommandReplyMsg` envelopes declared beside each handler:
`goal` (command, id, result, status/progress after the command),
`io` (result, queued output bytes), `safety` (allowed, violation
count after the check — blocked queries reply too), and `speech`
(result, stored bytes, speaking, which stays 0: storage only, no
synthesis). A well-formed command that the underlying API rejects
still replies with the rejection in the envelope; malformed,
unknown, and remote-origin commands get no reply, and neither do
`MSG_NOTIFY` payloads. `tests/test_reply_correlation.c` pins the
correlation echo and the no-reply cases.

Typed command handlers in the sensors, agency (planning, evaluator,
autonomous, drive, aspirations), and body/memory (semantic_memory,
consolidation, recall, history, notes, brain, vitals) tranches answer
every well-formed local `MSG_REQUEST` with exactly one `MSG_RESPONSE`
carrying a `ProtoReplyMsg` frame (`protocols.h`): magic, echoed op,
result mirroring the handler return, and the op's primary observable
in `value_i`/`value_f`/`text` when one exists. Abstentions and
rejections reply with result -1 and no fabricated value; malformed
or remote-origin requests get no reply at all. Pinned by
`tests/test_reply_correlation.c`.

## 6. Pub/sub

Two pub/sub mechanisms exist, for two different shapes of traffic:

**Sensor subscriptions** (`sensors.c`): `sensor_subscribe(sensor,
port, threshold)` registers a port to receive `MSG_NOTIFY` with a
`float` payload whenever the sensor's reading changes by more than
`threshold` (max 4 subscribers per sensor). This is the
threshold-gated firing the nervous-system design is built on.
Production wiring (`init.c`): `working_memory` subscribes to
`port_queue_depth` (threshold 1.0), `process_rss_kb`
(threshold 1024.0), and `port_drops_total` (threshold 1.0).

**Event bus** (`event_bus.c`): a typed in-memory log
(`EventBusType`: percept received, memory stored, goal created,
plan selected, action proposed/completed, error raised,
improvement proposed, load high). It bridges to the port fabric both ways:

- Fabric → bus: `event_bus_handle_message` records incoming
  `MSG_NOTIFY`/`MSG_BROADCAST` as `PERCEPT_RECEIVED` and
  `MSG_ERROR` as `ERROR_RAISED`, with the sender's port name as
  source.
- Bus → fabric: `event_bus_subscribe(bus, port)` registers a port;
  every `event_bus_publish` also sends it a `MSG_NOTIFY` carrying
  the event's payload string. Subscribing the bus's own port is
  rejected so the bridge cannot loop.

Production producer: `working_memory` publishes `MEMORY_STORED`
on each accepted chunk store. Production consumer:
`episodic_memory` subscribes to the bus port and records each
NUL-terminated event payload as an episode with `event_bus` as
source provenance. The consumer rejects malformed or oversized
payloads and reports failure when its bounded episode store is full.
The current wire payload does not carry the original event type or
producer metadata, so consumers must not infer those fields.

## 7. Connection policy (router)

Which source→target pairs are intended is declared in the router
table (`router.c`), consulted on every send via the kernel's send
hook. First matching rule wins; rules match on (source, target,
signal type) with `*` as wildcard type. Three verdicts:

- **allowed** — an advisory or blocking rule matched positively.
- **denied** — a blocking rule matched negatively. The message
  is dropped before enqueue (deny-drop flip, lane AN): the send
  fails, nothing is queued, and the denial is logged and counted.
  Advisory rules never block. Remote-ingress sends are judged by
  their authenticated remote source name, not as `system`.
- **undeclared** — no rule matched. Delivered and counted.

Counters are in `KernelStats` (`router_allowed`,
`router_undeclared`, `router_denied`) and shown by `microstats`.
The signal type on the wire is the `MessageType` name
(`"MSG_NOTIFY"` etc.).

Harness-declared rules (`harness.c`): `vision→cognition MSG_NOTIFY`,
`hearing→cognition MSG_NOTIFY`, `cognition→motor MSG_NOTIFY`,
`evaluator→cognition *`, `timer→sensors MSG_TIMER`, `system→sensors MSG_TIMER` (fallback),
`sensors→working_memory MSG_NOTIFY`, and `sensors→cognition MSG_OBSERVATION`.
Default-deny is not enforced anywhere yet — undeclared sends are
still delivered; flipping that is a design decision, not a bug
fix. Explicit deny, by contrast, now drops.

## 8. Not yet adopted (honest list)

- Only `working_memory`, `event_bus`, `episodic_memory`, `sensors`, and
  `cognition` have real handlers; all other modules still use the
  failure-returning default handler and report unhandled traffic.
- The event-bus consumer receives payload text only; original event
  type and producer metadata are not encoded on the wire.
- Existing module producers have not all migrated to the bus facade;
  direct kernel/port calls remain during adoption.
- No request timeouts, retries, or response matching.
- No cross-process or cross-node transport (see
  `PHY_EVALUATION.md` for the evaluation and revisit triggers).
- The `events` module (kind counter) is unrelated to the bus and
  has no callers.

## 9. Periodic sensor activation (Milestone A)

The production `--mode reactor` path starts a periodic sensor timer after
`harness_connect()` has installed and verified the real `sensors` handler.
The default interval is 1000 ms; deployments may override it with the
positive integer environment variable `AGI_SENSOR_INTERVAL_MS`. Invalid
values fail closed: the reactor does not start sampling.

The timer service sends from the registered `timer` module port when
available; if no `timer` port is registered (for example, in an isolated
harness), it falls back to the `system` source (port `-1`). Both paths target
the sensor module port and carry the exact 32-bit `SENSORS_TIMER_MAGIC`
payload. `sensors_handle_message()` accepts that `MSG_TIMER` payload
and, on accept, samples every registered source through the perception
conditioning pipeline and publishes accepted readings: threshold
subscriptions deliver changed readings to working memory as `MSG_NOTIFY`
float payloads, typed observations go to cognition while delivery is
ready, and conditioning rejects reach nobody but are counted in the
per-sensor statistics (stale/fault health is observable from
handler-driven samples alone). The kernel's post-activation
`sensors_run()` is coalesced once so an activation never double-samples.
The handler also accepts typed `MSG_REQUEST` `SensorsCommand` payloads
(`SENSORS_OP_SAMPLE_ALL`, `SENSORS_OP_SAMPLE_ONE` by sensor id);
malformed messages, unknown ids, and sourceless sensors fail closed
with nothing sampled, and `sensors_last_sample_summary()` reports the
last pass (sampled/accepted/rejected/notified/observations).

Handler readiness is a startup invariant: the periodic timer is armed only
after the real handler is installed. On a supervised sensor restart,
`sensors_init()` resets sensor state and subscriptions, so the restart hook
reinstalls the handler and rebuilds the three built-in working-memory
subscriptions before timer delivery resumes. If initialization, handler
installation, or subscription restoration fails, the timer is cancelled.

The cognition handler also accepts a private `MSG_TIMER` wake signal
from the registered timer module (system-source fallback only when the
timer module port is absent). In reactor mode, `harness_start_periodic_agency()`
arms a separate periodic timer targeting cognition; its interval defaults
to 1000 ms and may be set with the positive integer environment variable
`AGI_AGENCY_INTERVAL_MS`. Each accepted wake runs `cognition_run()` even
without a new observation, allowing one bounded internal agency action.
The timer is started only after cognition-handler readiness and is cancelled
on reactor shutdown. It does not authorize network, shell, or filesystem
actions; the current executor is limited to read-only local evidence
inspection and evaluation. The per-goal budget and lifecycle are persisted
in cognition snapshot v3.
On SIGINT/SIGTERM, the signal path calls `kernel_request_shutdown()`.
The reactor does not fire another due timer after that request. The kernel
finishes the mailbox drain already in progress, then stops dispatching other
queued work; shutdown persistence and module cleanup follow in `main.c`.
The periodic timer is cancelled when the reactor loop exits.

This path is limited to sensor sampling and working-memory delivery
through the float path. It does not invoke cognition through that
path; the typed sensor → cognition path is §10.

## 10. Typed sensor observations (Milestone B)

A periodic sensor reading becomes a typed observation message
delivered to the cognition module, which consumes it through a new
typed entry point, runs a cognitive cycle, and leaves measurable
state changes. Message receipt alone is never the evidence.

The contract is `Observation` (`observation.h`): `magic`
(`OBSERVATION_MAGIC`, `"OBSV"`), per-source monotonic `seq`
(starting at 1; 0 = unsequenced), `measured_ms` (`clock_now_ms()` at
read time; 0 = unknown), `source[32]` (sensor name), `sensor_id`,
`modality` (`OBS_SENSOR`, the only modality), raw finite `value`,
and source-declared `precision` (0.0 = unmeasured, never perfect).
The struct is 64 bytes and is static-asserted to fit in one
`Message` payload (`MAX_MESSAGE_SIZE` 256). There is no cognitive
confidence in the observation: confidence lives in
hypotheses/relations and must never be confused with source
precision. The observation carries no unit: the built-in sensors
have no units in the code, and inventing units would fabricate
semantics.

The message type is `MSG_OBSERVATION`, appended after
`MSG_SHUTDOWN` so every existing numeric value is preserved. Its
scheduling urgency is 0.55, the same as `MSG_NOTIFY`.

`sensors_run()` sends one typed observation per freshly-read sensor
after the existing `MSG_NOTIFY` float sends, so a typed-send failure
can never delay Milestone A's delivery. The `seq` is a per-source
counter in `sensors.c`, incremented on every send attempt, so a
failed send still advances the sequence and the gap is visible at
the receiver. A failed typed send (queue full) is dropped, never
retried, never blocking, and never logged per-send; it is counted
by the cognition port's drop counter (`port_dropped`) and visible as
a `seq` gap. Sending is gated on the harness-verified cognition
handler: `harness_cognition_observations_ready()` (see below). The harness also declares the `sensors → cognition`
`MSG_OBSERVATION` fabric route, so typed sends are accounted as an
intended connection rather than an undeclared migration send.

`cognition_handle_message()` validates before touching cognition
state; any failure returns -1 (a supervised failure under the §7
per-message-isolation rule, no cycle, no state change, never a
partial application): `msg` non-NULL, type `MSG_OBSERVATION`, size
`sizeof(Observation)`; `magic` and `modality` exact; `source`
non-empty and NUL-terminated within 32 bytes; `sensor_id >= 0`;
`value` and `precision` finite, `precision >= 0.0f`;
`measured_ms > 0`; `seq != 0`; and per-source dedup: `seq` strictly
greater than the last accepted `seq` for that source and
`measured_ms` not less than the last accepted time, otherwise the
observation is rejected as a replay, conflicting sequence, or
stale. A `seq` gap is counted and accepted — a gap never
cascade-rejects everything after one drop. The dedup table is
file-static in `cognition.c` (8 entries, one per sensor slot), not
part of the `Cognition` struct, so the persistence format does not
change; it resets only on process restart. The drop count is
queryable as `cognition_observation_dropped(source)`.

On acceptance the handler calls `cognition_perceive_observation()`,
which never calls `cognition_perceive()` and never renders a sensor
value as text for perception (the text firewall). It finds or
creates the concept named by the bare sensor name with type
`PERCEPT_EVENT`, activation `v/(1+v)` for `v > 0` else `0.1f` (the
same squash the working-memory path uses; sign and magnitude beyond
the squash are not preserved in the concept), and
`last_observed = measured_ms`; the latest reading wins. It writes
the canonical trace string `sensor:<source>=<value>@<measured_ms>`
to `last_observation` for bookkeeping only — it feeds the cycle's
episodic record and the phonological loop, exactly as a typed line
does today, and is never re-parsed. It feeds attention directly
(`attention_bottom_up` with novelty `1 - activation`, urgency
`0.3`, then the same spotlight application as the text path),
increments `perceptions`, sets `observation_pending`, and publishes
`EVENT_BUS_PERCEPT_RECEIVED` via the event bus (one publication per
accepted observation, the audit trail). A return of `0` authorizes
`run_autonomous` once for the drain under the §7 rule, so
`cognition_run()` fires `cognition_cycle()` — one cycle per drain
with at least one accepted observation; a drain of only rejected
observations produces no cycle. No new wake mechanism, timer,
thread, or scheduler change is involved.

Text utterances share the type with a distinct payload:
`TextObservation` (exact size selects the contract, `OBS_TEXT`,
source exactly `io`, zero-padded, `text_len` exact, no embedded
NUL, lines over 199 bytes refused by the producer rather than
truncated). The handler authenticates the `io` producer port,
dedups by monotonic `seq` (replay/stale rejects, no state change),
and on acceptance calls `cognition_perceive()` over the exact line
once; the drain's `cognition_run()` cycles once, as with sensors.
The one-shot input path scores any pending prediction outcome before posting,
then neither perceives nor cycles again for that line; if the
route is unavailable or the handler rejects, it perceives/cycles
directly and reports the degradation on stderr. Either way a line
is perceived exactly once, never both paths.

The cycle consumes the observation through its existing steps:
concept activation, attention, the cycle's episodic record (one
entry per cycle, the latest observation of the drain), curiosity and
working-memory updates, and `cognition_act`, which can match a
prediction only if a causal relation's antecedent appears in the
trace string — the same rule as for text input. Reasoning consumes
nothing in this milestone: sensor observations create no relations,
and no causal inference is drawn from readings. Nothing is written
to the knowledge graph. Sensor-derived concepts persist in the same
store and format as text-derived concepts; the dedup table and the
messages themselves are transient by design.

Harness and lifecycle: `harness_connect()` installs the cognition
handler as the fifth real handler (after working_memory, event_bus,
episodic_memory, sensors), verified by
`kernel_set_module_handler()`'s 0/−1 return, and sets a separate
readiness flag exposed by `harness_cognition_observations_ready()`.
The cognition handler is deliberately NOT folded into the
`harness_connect()` `connected` predicate (`handlers_installed == 4`
stays as Milestone A left it): a cognition-handler failure must
never block the sensor timer. Typed sending simply stays off and
the failure is logged, while the float path keeps running. The
restart hook reinstalls the handler via
`harness_restore_cognition_handler()` when the `cognition` module
restarts (handler-only; there are no subscriptions to rebuild) and
re-sets the readiness flag only on verified success; on failure the
flag is cleared and typed sending stops, and the sensor timer is NOT
cancelled. Shutdown is unchanged: SIGINT/SIGTERM →
`kernel_request_shutdown()` → finish the current drain, drop the
rest → save. Observations in flight are processed if in the current
drain, otherwise dropped.

Scope: reactor mode only (the sensor timer only runs there).
Terminal and autonomous modes are byte-for-byte unchanged, and the
`io → cognition` message migration is a separate, later step — B is
sensor-only.

## 11. Knowledge and reasoning (Milestone C)

Knowledge lives in one canonical store for durable semantic
assertions: the `kg_*` triple core, extended with typed, metadata-bearing
assertions (`knowledge_graph.h`). Everything else is a specialized
projection, cache, or consumer — not a second authority. This adopts
the `KNOWLEDGE_SUBSTRATE.md` decision (canonical substrate), which
still awaits project-owner ratification (see below).

The assertion (`Assertion`) carries a stable monotonic id (never
reused, even after retraction), subject[64] / predicate[32] /
object[64], epistemic category (formal / empirical / interpretive /
testimonial), source type (user-teach, text-parse, sensor, inference,
episodic, system-seed, legacy, api), source id, method, episode id
(-1 = none), confidence in [0,1] (0.5 = no information), lifecycle
status (proposed / accepted / disputed / retracted), wall-clock
`created_at` / `updated_at`, `supersedes_id` / `retracts_id`,
derivation premises (up to 4 assertion ids), derivation method, and
retraction reason. Cap: 4096 assertions; 256 dispute records.
Writes are validated (non-empty fields within sizes, enums in range,
confidence finite in [0,1]).

Truth hardening (2026-12-29, "AGI gains its knowledge through
truth"): the store enforces PROPOSED entry itself. `kg_assert_add`
ignores any caller-supplied status — ACCEPTED included — and always
stores PROPOSED (add-time conflict detection may mark it DISPUTED);
only the v2 loader restores an already-ACCEPTED current-format
record. `kg_assert_set_status` to ACCEPTED always fails: no
basis-recording promotion path has been ruled on yet, so promotion
is fail-closed rather than basis-free (demotion, dispute, retraction
and supersession are unchanged). This removes assertion bypasses;
it builds no promotion machinery.

The API is `kg_assert_add` (assigns the id; always PROPOSED),
`kg_assert_get`, `kg_assert_query_all`
(NULL = wildcard; status filter -1 = any non-retracted,
`ASSERT_RETRACTED` = retracted only, else exact status; insertion
order; bounded), `kg_assert_set_status`, `kg_assert_retract`
(reason required), `kg_assert_supersede` (sets the link both ways:
old.supersedes_id = new, new.supersedes_id = old), plus
`kg_dispute_count` / `kg_dispute_get`. Legacy `kg_add` / `kg_query`
remain as adapters (legacy provenance, first-match semantics);
`kg_query` is status-blind and deprecated for truth-bearing reads —
`kg_query_status` takes the same status filter as
`kg_assert_query_all`, and code generation's `CG_OP_KG_QUERY` pushes
true only on an ACCEPTED match, abstaining (error) on a
PROPOSED/DISPUTED-only match instead of executing assertion as
truth.

Teach contract (teach/query validation slice): `teach: <condition> =
<result>` goes through `knowledge_teach`, which validates the rule,
stores it in the legacy list, mirrors it into the canonical store as
a PROPOSED assertion (predicate `taught`, testimonial, source
`teach`, confidence 0.5), and saves both `knowledge.dat` and
`knowledge_graph.dat`. The command confirms the rule only on success; a
failed save is reported as a failure and the fact stays in memory,
dirty (`save_dirty`), until the next successful save persists it —
see `docs/PERSISTENCE.md` for the dirty-not-rollback contract. The
read path is `language_taught_rule_lookup` (ACCEPTED first, then
PROPOSED, then the legacy list, with a RETRACTED canonical twin
suppressing the legacy rule); the reasoning consult counts ACCEPTED
assertions only, so a PROPOSED taught fact is a candidate, never
verified evidence. No promotion happens on the teach path.

On-disk format is KG v2 (`knowledge_graph.dat`, header
`# AGI-KG 2`): one assertion per line, escaped TSV, 18 columns
(id, subject, predicate, object, category, source_type, source_id,
method, episode_id, confidence, status, created_at, updated_at,
supersedes_id, retracts_id, premise_ids, derivation_method,
retraction_reason), atomic temp+rename+fsync save, transactional
load with rollback. v1 files (`# AGI-KG 1` or no header) load and
upgrade in memory to legacy-provenance assertions (testimonial, 0.5,
proposed); the next save writes v2. Disputes persist as a trailing
`# DISPUTES` section (`# DISPUTE <a> <b> <class> <detected_at>`);
a malformed dispute line fails the whole load with rollback.

Contradiction semantics: functional predicates are a closed list
(`is_a`, `means`) — same (subject, predicate), different object is a
conflict unless the two objects are linked by `is_a` themselves.
Polarity is the `NOT <predicate>` predicate form (a negated twin is
a conflict by definition). Nothing wins by overwrite: on conflict
the new assertion is stored proposed, both are marked disputed, a
dispute record is created, and retrieval returns both, flagged.
Resolution is a status transition (supersession or retraction with
a reason), never a deletion. Retraction is user/maintainer-only by
default; the system proposes, it does not execute. There is no
in-place edit of subject/predicate/object — a correction is a new
assertion that supersedes the old one. Staleness is a query-time
mark (90-day default), never a deletion; stale assertions stay
queryable and stay in reasoning evidence.

Confidence has one shared meaning: P(assertion true | evidence) in
[0,1]. Web edge `strength`, memory `importance`, episodic
`significance`, and activation are salience, not confidence, and are
never converted. Two clocks, labeled, never compared: wall time for
all persisted cross-store times; cycle stamps internal only.

The reasoning activation route is the `reasoning` module, consulted
from `cognition_cycle`'s even-cycle reason step:
`reasoning_consult_query` assembles supporting assertions plus
negated/functional-conflict twins as evidence (weight = assertion
confidence, contradicting with supports=-1), runs the inherited
`reasoning_verify_hypothesis` rule (thresholds 0.8/0.6/0.2,
unchanged), and records an `AdvancedConclusion` with
`source_hypothesis` when verified. The answer carries premise ids
so every conclusion is traceable to its assertions. `cognition_reason`
(private transitive closure over working relations) is unchanged and
is not the knowledge reasoning path. Verified conclusions are
imported into cognition as hypotheses with the conclusion's certainty
and the reasoning hypothesis's support/contradiction counts. The
user-facing query path is the one-shot `agi query <subject> <predicate> <object>`
command (dispatch form `ask:`), which queues a query for the next reason step; `recall`
stays for episodes + verbatim memory.

`reasoning_consult_chain` extends the consult to multi-hop chains
over ACCEPTED assertions only, for the transitive predicates `is_a`
and `causes`; other predicates abstain rather than assuming
transitivity. PROPOSED assertions are never hops and are never
promoted by a chain, contested hops break the chain, and an
incomplete chain abstains with reasoning state untouched. Strength
is the product of hop confidences × 0.9^(hops−1), recorded as one
chain evidence item (never summed as independent corroboration);
the answer carries the ordered premise ids and node names actually
used. Production caller: cognition's knowledge-query drain runs the
chain consult when the direct consult does not verify; a verified
chain conclusion is imported like a direct one and the ask answer
prints the chain and its premise ids, while an abstention leaves
the answer not verified. Attempts/found/abstained are counted
(`cognition_chain_consult_*`).

Sensor promotion (Milestone B handoff): a sensor-derived concept
with activation >= 0.8 for 3 consecutive reason steps AND a causal
or property relation about that sensor is proposed as a canonical
assertion (empirical, source sensor, confidence = the relation's
strength, status proposed — never auto-accepted). Only concepts that
arrived via typed observations can promote (tracked by sensor name);
text-derived concepts never do. Assertions are built from typed
concept/relation fields only; the `last_observation` trace string is
never parsed.

Knowledge-change events: every canonical write/status transition
publishes `EVENT_BUS_KNOWLEDGE_CHANGED` with payload
`"<id>:<OPERATION>"` (`ASSERTION_PROPOSED`, `ASSERTION_ACCEPTED`,
`ASSERTION_REVISED`, `CONFLICT_IDENTIFIED`; `EVIDENCE_ATTACHED` and
`KNOWLEDGE_GAP_IDENTIFIED` are defined but have no producer yet).
Subscribers retrieve canonical state by id; the payload carries no
claim copy. Delivery failure never rolls back a committed assertion.

Semantic-web mirror rules (repairs two live bugs): `semantic_feed_web`
links one direction only for `causes`, `leads_to`, and `is_a` (the
reverse edge is never created) and submits every extracted triple to
the canonical store as a proposed assertion with its extraction
confidence (0.9/0.85/0.8) and category; negated triples submit as
`NOT <predicate>` and create no web link. `semantic_web_learn_from_input`
likewise links one direction for `causes`/`is_a`. The web v2 format
(`semantic_web.dat`, `# AGI-WEB 2`) escapes `|`/`\`, rejects newlines
on write, carries per-edge `derived`/`method` columns, saves
atomically, and loads strictly with a load report
(`semantic_web_load_status`: loaded nodes, skipped lines, first bad
line, reverse-causal edge count, status). `inference_transitive_closure`
no longer closes `link_related`; every closure-added link is a derived
web link (derived=1, method `transitive-closure`) plus a derived
canonical assertion (confidence = product of premise strengths x 0.9,
premise ids resolved where they exist). `ecc_check_consistency`
deletes exact duplicates only (same target, type, and derived flag);
`ecc_audit_web` reports same-target different-type pairs and
synonym+antonym co-presence as errors, never as deletion triggers.

Stage D persistence (`knowledge_load_merge`, `ltm_reload`, memory v2,
`warning_mask`, `memory_forget` wiring, the `migration` module) merged
in PR #133, and the teach/query validation slice merged in PR #172.
Still not in C: a `benchmarks` module and a checked-in ranked-retrieval
fixture corpus with independent relevance judgments; the benchmark
numbers in the tests are measured against an in-memory fixture
(precision@5 0.800, recall@10 0.939, contradiction detection 5/5,
verification accuracy 10/10, trace completeness 5/5, determinism
across two runs), which is not held-out evidence. The canonical
substrate direction itself (OQ1) and the OQ2–OQ9 defaults used here
(retraction user/maintainer-only; inferred strength product x 0.9 as
proposed; thresholds p@5 >= 0.8 / r@10 >= 0.8 / verification >= 0.9;
stale 90 days; `semantic_memory` as a cache; memory v2 + 4096 cap;
`ask:` in C; promotion >= 0.8 for 3 cycles) were decided under the
project owner's finish-AGI directive and remain open to his
correction.

## 12. Learning and adaptation (Milestone D)

Learning is a persistent, measured, reversible change in future
behaviour attributable to a scored outcome (design DQ1, proposed
under the finish-AGI directive; the thresholds below still await
project-owner sign-off). All four conditions must hold: the change
persists across a restart, it is measured against a held-out
baseline, it is attributable to a scored outcome, and it is
reversible by rollback. A change that fails any condition is not
called learning.

Signal hierarchy (DQ2): prediction outcomes are primary, human
feedback is secondary, retrieval/reasoning quality deltas are
tertiary. A scalar reward exists only inside the UCB curiosity
policy; it is never a learning signal on its own. The six
heuristic reward/penalty emission sites that existed before D
(`learning_run`, `episodic_memory_run`, `working_memory_run`,
`counter_factual_run`, `curiosity_run`, and the constant reward in
`curiosity_learned`) are removed as theater. The reward purpose
itself (NS-6) is still recorded as decided by #107 and still
awaits the project owner's confirmation.

The outcome router (`cognition_process_outcome`, `cognition.c`)
runs in the one-shot input path between `cognition_perceive` and
`cognition_cycle`. Reactor mode scores too (D5 entry, PR #171):
`cognition_perceive_observation` scores the pending prediction
against the typed observation before perceiving it — exact
source-name match against the pending consequent, occurred-only
(+0.05), trace string never parsed; a non-matching source leaves
the prediction pending because a sensor reading cannot express
negation. That is the D5 entry slice, not D5 acceptance: no
held-out reactor-mode improvement claim is made. For each
input it determines an outcome for the pending prediction, in
order: explicit feedback (`feedback: good` → occurred,
`feedback: bad` → not occurred; other feedback text is not an
outcome); negation (`"not <to>"` in the input → not occurred,
checked before the consequent match since `"not wet"` contains
`"wet"`); consequent match (`<to>` as a substring → occurred).
Anything else leaves the prediction pending; the metacognition
60 s timeout expires it, and expired is not incorrect. A
different consequent is not an outcome. The router is
deterministic (no `rand()`). Feedback with no pending prediction
is an orphan: counted by metacognition, not recorded, and no
learning state changes except appreciation. A prediction that
expired from the open table is likewise an orphan, and its
pending slot is freed so prediction creation cannot wedge.

On a scored outcome the router, in order: scores the prediction
(`cognition_record_prediction_outcome`, which refuses a
double-score by construction); forwards it to metacognition
(`metacognition_observe_outcome`, which already forwards matched
outcomes to the calibration ledger — there is no separate
`calibration_record` call, or every outcome would be recorded
twice); updates the causal relation's strength by ±0.05, clamped
to [0,1] (inferred relations are never updated); encodes the
outcome and logs it as a learning experience; adapts the learning
rate; records the UCB outcome; and practices the consequent's
skill on a correct score. A failure in any step after scoring is
logged and counted (`cognition_outcome_failures()`), never fatal,
and never rolls back the score.

Credit assignment (DQ3): relation strength moves ±0.05 per scored
outcome, clamped to [0,1]. `cognition_act` only predicts from a
causal relation whose strength is at least 0.1
(`COGNITION_PREDICTION_FLOOR`). A relation driven below the floor
stops predicting; the lowest strength reachable through scoring is
0.05, and there is no mechanism yet to lift a floored relation
back except a re-teach (open gap, flagged for D3). The bounded
supervised pattern trainer (`learning_train_pattern`, sigmoid
update with an explicit target and learning rate, weights and bias
clamped to [-1,1]) trains one pattern on a labeled input. The encoder
(`learning_encode_scored_outcome`) maps a scored outcome to an
experience: input[0] is the strength before the update, output[1]
the strength after it; the other inputs are the from/to concept
activations, the scored fraction, the prediction accuracy (0.5
when unmeasured), appreciation, the normalised cycle count, and a
reserved 0.0. A skill starts at proficiency 0.1 on acquire, grows
by `learning_rate * (1 - proficiency)` per scored success
(`learning_record_scored_practice`; bare practice records only),
counts as learned above 0.8, and decays 0.01 per `learning_run` tick when
unpracticed, floored at 0.1. `learning_run` runs once per 10
cognition cycles. Skills improve only via scored successes;
unscored cycles never move them. The one-shot `skill: <name>` dispatch form
acquires a named skill.

Persistence (DQ4, proposed): `learning.dat` v1
(`learning_persistence.c`, magic `AGILRN1`) is a sectioned binary
— header (magic, version 1, payload length, FNV-1a checksum) plus
(tag, length, payload) sections: tag 1 `LearningState`, tag 2 the
curiosity UCB state, tag 3 the metacognition counters
(predictions_observed, outcomes_observed, orphan_outcomes,
expired_predictions), tag 4 a SHA-256 digest (in-repo `sha256.c`,
FIPS 180-4) over the complete bytes of every preceding section,
always written last and verified on load (final, exactly once,
exact length, exact match, else reject with live state untouched).
Pre-digest files without tag 4 still load on the FNV-1a checksum
alone. The digest is integrity, not authentication (no key).
Unknown tags are skipped on load. Saves are
atomic (temp + fsync + rename); loads decode into a candidate
before replacing live state. The metacognition open-prediction
table is transient. The cognition snapshot is v2
(`cognition.dat`, `COG_SNAPSHOT_VERSION` 2): the prediction
counters sit right after `prediction_accuracy`; v1 files still
load, with the counters at 0. The calibration ledger has a
default path (`calibration.dat`), set at startup in `init.c`
and loaded once per process; the one-shot `load` command does
not re-load it (append-only; a second load would duplicate
records). Retraction and forgetting are human-only in this
milestone (CU-6, still awaiting the project owner's
ratification); rollback is via snapshots.

Events: a working-memory load excursion publishes
`EVENT_BUS_LOAD_HIGH` with payload `load=<n>` (replacing the
former penalty emission); there is no load-low event.

Evaluation (DQ5, proposed): five held-out fixture families in
`tests/fixtures/learning_corpus.dat` (PRED, RECALL, SKILL, FORGET,
POISON) and the runner suite `benchmarks/fixtures/learning-v1.json`
(v1.1, `specification_only`, no adapters yet — a bare run reports
all twelve cases inconclusive). Gates: prediction-accuracy delta
>= +0.10 with n >= 20 and binomial alpha = 0.05, retrieval
no-regression 0.02, forgetting bound 0.05, Brier worsening bound
0.05. The baselines recorded in `docs/MILESTONE_STATUS.md` §D
are predicted by design analysis, to be confirmed by the test
run; they are not measured values.


## 13. Verified planning execution bridge

`planning_executor` connects the planning offer-token contract to the bounded
`TaskExecutor` queue. It permits one outstanding plan step, invokes a caller
supplied execution callback, and advances the plan only when a separate
verification callback returns true. Execution failure, failed verification,
or deadline expiry fails the step; cancellation invalidates the offer. The
bridge disables automatic retries because callbacks may have side effects.
It does not grant action permissions, route callbacks through the
ActionGateway, persist plans, or provide parallel execution. Its
production caller is the one-shot CLI (`agi plan <word>` / `plan status` /
`plan cancel`, #241), offer-only: steps are presented, never
executed or advanced there. See `docs/PLANNING_EXECUTION.md` for
the contract and explicit limitations.
