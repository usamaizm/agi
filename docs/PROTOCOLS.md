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

## 2. System bus and fabric

The system-wide communication facade is `bus.c` / `bus.h`. New integrations should use `bus_send`, `bus_send_typed`,
`bus_broadcast`, and the receive helpers rather than depending directly
on kernel internals. Existing producers are being migrated incrementally.
The bus resolves module names to kernel-owned ports and delegates
delivery to `kernel_send` / `kernel_broadcast`; it owns no second queue.

The topology layer is `fabric.c` / `fabric.h`. A fabric connection
declares a source, destination, and message type, and installs the
corresponding rule in `router.c`. `fabric_send` only sends over a
declared connection. Actual delivery still follows the existing
kernel → port transport path, including bounded queues and router
accounting. The router's migration behavior remains unchanged:
explicit denials are recorded but are not yet a global delivery block.

These layers have distinct responsibilities:

- `fabric`: logical topology and connection declarations
- `bus`: stable system-wide messaging API
- `kernel` / `router`: module dispatch and connection policy
- `port`: bounded in-process transport
- `event_bus`: typed event log and event subscriptions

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

Three modules currently install real handlers beyond the
supervision default: `working_memory`, `event_bus`, and
`episodic_memory`. Every other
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

Production producer: `working_memory` publishes `MEMORY_STORED`
on each accepted chunk store. Production consumer:
`episodic_memory` subscribes to the bus port and records each
NUL-terminated event payload as an episode with `event_bus` as
source provenance. The consumer rejects malformed or oversized
payloads and reports failure when its bounded episode store is full.
The current wire payload does not carry the original event type or
producer metadata, so consumers must not infer those fields.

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

- No module besides `working_memory`, `event_bus`, and
  `episodic_memory` has a real handler; all other traffic lands on
  `dummy_handler`.
- The event-bus consumer receives event payload text only; original
  event type and producer metadata are not encoded on the wire.
- Existing module producers have not all migrated to the bus facade; direct kernel/port calls remain during adoption.\n- No request timeouts, retries, or response matching.
- Router denials do not block delivery.
- No cross-process or cross-node transport (see
  `PHY_EVALUATION.md` for the evaluation and revisit triggers).
- The `events` module (kind counter) is unrelated to the bus and
  has no callers.
