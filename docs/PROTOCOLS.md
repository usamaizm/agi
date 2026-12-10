# Protocols — how information flows between modules

This document describes the communication protocols that exist in
the code today. It is kept honest: if a behavior is not listed
here as implemented, it is not implemented. The design intent
behind these protocols is in `NERVOUS_SYSTEM.md`; this document is
the ground truth for what actually runs.

## 1. Transport

One production transport ships: in-process port queues (`port.c`). Every
module owns one port (bounded queue, `MAX_MESSAGES` deep); a send
copies the payload into the queue and wakes the reactor
(`port_notify`). The reactor drains every port on each cycle and
dispatches to the module's `handle_message`. Other transports
were evaluated and not adopted — see `PHY_EVALUATION.md`.

Message envelope (`Message`, `port.h`): `from_port`, `to_port`,
`type`, `size`, `data[MAX_MESSAGE_SIZE]`, `timestamp` (seconds),
`ts_ns` (monotonic nanoseconds, for latency measurement),
`user_data` (correlation word, see §3). A send to a full queue is
refused and counted (`port_dropped`).

An optional capability-driven provider registry now exists in `interconnect.c/.h`, alongside the original path adapter API. Providers advertise transport class, capabilities, protocol revision, payload limits, and priority. Callers can explicitly permit legacy/software paths; `interconnect_send_auto` falls back to lower-priority providers only on unavailable/not-ready results. No physical hardware provider is shipped. Startup registers the existing in-process bus as a low-priority software fallback; normal module traffic still uses the existing bus/fabric path unchanged. See [Hardware fabric](HARDWARE_FABRIC.md) for architecture, compatibility policy, and implementation limits.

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

### Runtime composition harness

`harness.c` / `harness.h` are the startup wiring point for the currently
implemented integration paths. After module registration and initialization,
`init.c` calls `harness_init()` and `harness_connect()`. The harness installs
the real handlers for `working_memory`, `event_bus`, and `episodic_memory`;
subscribes working memory to the three built-in queue/RSS/drop sensors;
subscribes episodic memory to event-bus notifications; and declares the six
current fabric routes (four intended nervous-system channels plus the two
implemented message paths). Its status snapshot reports successful wiring and
failures. Calls are idempotent within one process startup.

The harness composes existing services; it is not another message queue or
scheduler. Most registered modules still have no real message handler, and
fabric declarations do not mean every producer has migrated to `fabric_send`.
The router's current migration behavior still records undeclared/denied sends
without globally blocking delivery. See the module-maturity and protocol
limits above.

## 4. Message taxonomy

Defined in `port.h` (`MessageType`), conventions in
`protocols.h`. If this table and `protocols.h` disagree, the code
wins.

| Type | Payload convention | Producers today | Consumers today |
| --- | --- | --- | --- |
| `MSG_NOTIFY` | `float` = sensor reading; string = named event notice | `sensors.c` (subscriptions), `event_bus.c` (publish notices) | `working_memory`, `event_bus` |
| `MSG_REQUEST` | string: "remember/do this" | tests, `protocols.h` callers | `working_memory` |
| `MSG_RESPONSE` | responder-defined; echoes request's `user_data` | `working_memory` (stored chunk name) | requester |
| `MSG_BROADCAST` | any | `kernel_broadcast` | `event_bus` (records) |
| `MSG_TIMER` | `uint32_t SENSORS_TIMER_MAGIC` for periodic sensor activation; other timers define their own payload | `timer.c` | `sensors` (validated activation) |
| `MSG_ERROR` | string describing the failure | callers | `event_bus` (records as `ERROR_RAISED`) |
| `MSG_SHUTDOWN` | none | — | reserved, unused |
| `MSG_NONE` | — | — | unused |

Four modules currently install real handlers beyond the
supervision default: `working_memory`, `event_bus`,
`episodic_memory`, and `sensors`. Every other
module still uses the default handler, which rejects unhandled messages with a failure result. These modules do not implement message handling.
That is the honest state of adoption; `NERVOUS_SYSTEM.md` §6.4
gives the migration order for the rest.

## 5. Request/response

`proto_request(from, to, data, size, corr_id)` sends `MSG_REQUEST`
with the correlation id in `Message.user_data`. The responder
replies with `proto_respond(from, &request, data, size)`, which
sends `MSG_RESPONSE` back to the requester's port echoing the same
`user_data`. Requests from the system port (-1) get no reply
(there is nowhere to send it). There is no timeout, retry, or
matching machinery — correlating responses is the requester's job.
`working_memory` acknowledges every stored chunk name this way.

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
improvement proposed). It bridges to the port fabric both ways:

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
- **denied** — a blocking rule matched negatively. During the
  migration phase (NERVOUS_SYSTEM.md §4.6) the message is still
  delivered, but the denial is logged and counted.
- **undeclared** — no rule matched. Delivered and counted.

Counters are in `KernelStats` (`router_allowed`,
`router_undeclared`, `router_denied`) and shown by `microstats`.
The signal type on the wire is the `MessageType` name
(`"MSG_NOTIFY"` etc.).

Seeded rules (`init.c`): `vision→cognition MSG_NOTIFY`,
`hearing→cognition MSG_NOTIFY`, `cognition→motor MSG_NOTIFY`,
`evaluator→cognition *`, `sensors→working_memory MSG_NOTIFY`.
Default-deny is not enforced anywhere yet; flipping it is a
design decision, not a bug fix.

## 8. Not yet adopted (honest list)

- Only `working_memory`, `event_bus`, `episodic_memory`, and
  `sensors` have real handlers; all other modules still use the
  failure-returning default handler and report unhandled traffic.
- The event-bus consumer receives payload text only; original event
  type and producer metadata are not encoded on the wire.
- Existing module producers have not all migrated to the bus facade;
  direct kernel/port calls remain during adoption.
- No request timeouts, retries, or response matching.
- Router denials do not block delivery.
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

The timer targets the sensor module port and carries the exact 32-bit
`SENSORS_TIMER_MAGIC` payload. `sensors_handle_message()` accepts only
`MSG_TIMER` with that payload. The existing `sensors_run()` autonomous
callback performs sampling, and existing threshold subscriptions deliver
changed readings to working memory as `MSG_NOTIFY` float payloads.

Handler readiness is a startup invariant: the periodic timer is armed only
after the real handler is installed. On a supervised sensor restart,
`sensors_init()` resets sensor state and subscriptions, so the restart hook
reinstalls the handler and rebuilds the three built-in working-memory
subscriptions before timer delivery resumes. If initialization, handler
installation, or subscription restoration fails, the timer is cancelled.

On SIGINT/SIGTERM, the signal path calls `kernel_request_shutdown()`.
The reactor does not fire another due timer after that request. The kernel
finishes the mailbox drain already in progress, then stops dispatching other
queued work; shutdown persistence and module cleanup follow in `main.c`.
The periodic timer is cancelled when the reactor loop exits.

This path is limited to sensor sampling and working-memory delivery.
It does not invoke cognition; cognition integration remains a separate,
future milestone.
