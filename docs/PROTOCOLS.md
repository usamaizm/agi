# Protocols — how information flows between modules

This document describes the communication protocols that exist in
the code today. It is kept honest: if a behavior is not listed
here as implemented, it is not implemented. The design intent
behind these protocols is in `NERVOUS_SYSTEM.md`; this document is
the ground truth for what actually runs.

## 1. Transport

One transport ships: in-process port queues (`port.c`). Every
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

### Event-driven activation

`kernel_wake_module(name)` posts a zero-payload `MSG_NONE` control
token to the target mailbox. The reactor consumes the token without
calling the module's domain-message handler, then activates its
`run_autonomous` callback. Normal mailbox traffic also activates an
event-driven module once after its queued messages have been drained.
Set `KernelModule.flags = KERNEL_MODULE_EVENT_DRIVEN` at registration,
or use `kernel_set_module_flags`, to opt in. Idle reactor polls do not
run opted-in callbacks. Modules without the flag retain the legacy
periodic sweep during migration.

This is asynchronous message submission with event-triggered activation,
not parallel callback execution: handlers and autonomous callbacks still
run serially on the reactor thread. The next runtime stage must introduce
bounded worker execution with per-module serialization, cancellation,
shutdown/join, and explicit state-ownership rules before claiming
concurrent cognition.


## 2. Adaptive work arbitration

The scheduler exposes an event-submission API (scheduler_submit_work)
and on-demand selection (scheduler_next_work). Work carries a stable
ID, target capability/module name, baseline priority, normalized urgency,
importance and novelty, estimated cost, enqueue time, and optional
monotonic deadline. Selection considers those signals plus waiting-time
aging and observed runtime estimates. The default weights are configurable;
a caller may replace the scoring function without changing queue mechanics.

The queue is bounded (SCHEDULER_MAX_PENDING); submissions to unknown or
disabled tasks, duplicate IDs, invalid work, and full queues are rejected.
Pending work can be cancelled. Completion feedback updates per-task
reliability and runtime moving averages; reliability is telemetry and does
not silently disable a module. The legacy interval/tick API remains for
incremental migration.

The scheduler arbitrates and returns work metadata; it does not execute
work, create threads, or own module state. Callers must serialize access
to SchedulerState. Integrating this queue with a bounded worker pool,
per-module execution serialization, futures, cancellation propagation,
and lifecycle supervision remains a subsequent runtime step. This API is
an implemented adaptive policy foundation, not a claim that the whole
application is concurrently asynchronous.

## 3. Message taxonomy

Defined in `port.h` (`MessageType`), conventions in
`protocols.h`. If this table and `protocols.h` disagree, the code
wins.

| Type | Payload convention | Producers today | Consumers today |
| --- | --- | --- | --- |
| `MSG_NOTIFY` | `float` = sensor reading; string = named event notice | `sensors.c` (subscriptions), `event_bus.c` (publish notices) | `working_memory`, `event_bus` |
| `MSG_REQUEST` | string: "remember/do this" | tests, `protocols.h` callers | `working_memory` |
| `MSG_RESPONSE` | responder-defined; echoes request's `user_data` | `working_memory` (stored chunk name) | requester |
| `MSG_BROADCAST` | any | `kernel_broadcast` | `event_bus` (records) |
| `MSG_TIMER` | set by whoever armed the timer | `timer.c`, reactor heartbeat | arming module |
| `MSG_ERROR` | string describing the failure | callers | `event_bus` (records as `ERROR_RAISED`) |
| `MSG_SHUTDOWN` | none | — | reserved, unused |
| `MSG_NONE` | — | — | unused |

Only two modules currently install real handlers beyond the
supervision default: `working_memory` and `event_bus`. Every other
module still runs `dummy_handler` (absorbs, returns success).
That is the honest state of adoption; `NERVOUS_SYSTEM.md` §6.4
gives the migration order for the rest.

## 4. Request/response

`proto_request(from, to, data, size, corr_id)` sends `MSG_REQUEST`
with the correlation id in `Message.user_data`. The responder
replies with `proto_respond(from, &request, data, size)`, which
sends `MSG_RESPONSE` back to the requester's port echoing the same
`user_data`. Requests from the system port (-1) get no reply
(there is nowhere to send it). There is no timeout, retry, or
matching machinery — correlating responses is the requester's job.
`working_memory` acknowledges every stored chunk name this way.

## 5. Pub/sub

Two pub/sub mechanisms exist, for two different shapes of traffic:

**Sensor subscriptions** (`sensors.c`): `sensor_subscribe(sensor,
port, threshold)` registers a port to receive `MSG_NOTIFY` with a
`float` payload whenever the sensor's reading changes by more than
`threshold` (max 4 subscribers per sensor). This is the
threshold-gated firing the nervous-system design is built on.
Production wiring (`init.c`): `working_memory` subscribes to
`port_queue_depth` (threshold 1.0) and `process_rss_kb`
(threshold 1024.0).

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

Production producer today: `working_memory` publishes
`MEMORY_STORED` on every chunk store. No production module
subscribes yet; the first real consumer should subscribe rather
than poll `event_bus_latest`.

## 6. Connection policy (router)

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

## 7. Not yet adopted (honest list)

- No module besides `working_memory` and `event_bus` has a real
  handler; all other traffic lands on `dummy_handler`.
- No event-bus consumer in production.
- No request timeouts, retries, or response matching.
- Router denials do not block delivery.
- No cross-process or cross-node transport (see
  `PHY_EVALUATION.md` for the evaluation and revisit triggers).
- The `events` module (kind counter) is unrelated to the bus and
  has no callers.
