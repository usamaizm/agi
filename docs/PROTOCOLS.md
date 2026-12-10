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
`init.c` calls `harness_init()` and `harness_connect()`. The harness installs the real handlers for `working_memory`, `event_bus`,
`episodic_memory`, and `sensors`; installs cognition's typed observation
handler as a separate fifth handler whose readiness does not affect the
Milestone A connected predicate; subscribes working memory to the three
built-in queue/RSS/drop sensors; subscribes episodic memory to event-bus
notifications; and declares the nine current fabric routes (four intended
nervous-system channels plus the five implemented message paths). Its status snapshot reports successful wiring and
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
| `MSG_OBSERVATION` | `Observation` struct (`observation.h`) | `sensors.c` | `cognition` |
| `MSG_NONE` | — | — | unused |

Five modules currently install real handlers beyond the
supervision default: `working_memory`, `event_bus`, `episodic_memory`,
`sensors`, and `cognition`. Every other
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

Harness-declared rules (`harness.c`): `vision→cognition MSG_NOTIFY`,
`hearing→cognition MSG_NOTIFY`, `cognition→motor MSG_NOTIFY`,
`evaluator→cognition *`, `timer→sensors MSG_TIMER`, `system→sensors MSG_TIMER` (fallback),
`sensors→working_memory MSG_NOTIFY`, and `sensors→cognition MSG_OBSERVATION`.
Default-deny is not enforced anywhere yet; flipping it is a
design decision, not a bug fix.

## 8. Not yet adopted (honest list)

- Only `working_memory`, `event_bus`, `episodic_memory`, `sensors`, and
  `cognition` have real handlers; all other modules still use the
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

The timer service sends from the registered `timer` module port when
available; if no `timer` port is registered (for example, in an isolated
harness), it falls back to the `system` source (port `-1`). Both paths target
the sensor module port and carry the exact 32-bit `SENSORS_TIMER_MAGIC`
payload. `sensors_handle_message()` accepts only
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
