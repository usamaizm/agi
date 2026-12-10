# AGI communications and interconnect engineering roadmap

Status: **architecture and implementation plan**. This document is a plan, not evidence that network transports, hardware providers, or performance targets are implemented.

This roadmap is the canonical engineering checklist for turning AGI's existing local message system into a portable, standards-based, local-and-distributed module fabric. GitHub issues track individual implementation tasks; this document records their dependencies, acceptance criteria, and architectural invariants.

## 1. Architectural decision

AGI will expose **one transport-independent logical endpoint and message API** to cognitive modules. The fabric selects an available provider according to endpoint location, negotiated capabilities, delivery semantics, and policy.

- **Ethernet + IP is the primary system-level network foundation** for communication between processes, hosts, boards, clusters, and AGI systems.
- **UDP/IP is the first portable datagram provider**. Reliability, ordering, deadlines, and duplicate suppression are explicit fabric/message-class features, not assumptions about UDP.
- **TCP and/or QUIC are optional stream/control providers**, selected where reliable ordered streams, congestion behavior, and security simplify the workload. QUIC is not a prerequisite for the first transport.
- **RoCEv2 is an optional RDMA data path** for registered buffers between compatible RNICs. The core must work without RDMA.
- **Shared memory and in-process queues** remain the preferred low-overhead local paths where appropriate.
- **PCIe** is a device-I/O path; **CXL** is for supported coherent memory/device use cases; **UCIe** is die-to-die connectivity inside compatible packages. They are complementary hardware integration paths, not replacements for Ethernet/IP at system scale.
- A provider may advertise a capability only when that capability is implemented and validated. Software simulation, a configured link-rate value, or a provider name is not hardware or standards compliance.

The UCIe-inspired part is the fabric architecture—independent endpoints, link lifecycle, virtual channels, flow control, health, and capability negotiation—not a claim that AGI implements the UCIe PHY or protocol stack.

## 2. Identity, addressing, and naming

Keep four concepts distinct:

| Identifier | Scope and purpose |
|---|---|
| AGI endpoint ID | Stable logical identity of a module, independent of process, host, NIC, or transport |
| Node ID | Stable identity of an AGI runtime instance/host in the deployment |
| IP address + UDP/TCP port | Routable locator for a transport service |
| MAC address | Link-local Ethernet interface address used by Ethernet/neighbor discovery and diagnostics |

MAC addresses are not module identities and are not generally end-to-end addresses across routed networks. An endpoint directory maps endpoint IDs to node IDs, capabilities, and one or more reachable transport locators. Discovery must tolerate multiple NICs, address changes, restarts, and multiple endpoints per node.

## 3. Layered architecture and ownership

1. **Cognitive module contract:** typed operations/events, schema versions, permissions, resource limits, and lifecycle.
2. **Endpoint API:** stable send/receive/request/response/subscribe interfaces; modules do not select sockets or hardware devices.
3. **AGI fabric:** endpoint directory, route selection, delivery classes, authorization, priority, queueing, retries, health, observability, and policy.
4. **Transport providers:** local queue/shared-memory, UDP/IP, optional TCP/QUIC, optional RoCEv2, and future hardware-specific providers.
5. **Platform/device integration:** OS sockets, NIC drivers, DMA/RDMA registration, PCIe/CXL/UCIe controllers, firmware, and physical PHYs.

The endpoint contract and wire protocol are separate from any particular transport. A local provider and a remote Ethernet provider must dispatch the same logical message contract. A module must not need to know whether its peer is in the same process, another process, another machine, or a supported chiplet.

## 4. Wire protocol and message envelope

Network messages use an explicitly serialized, versioned wire format. Never transmit a native C struct directly. The format must define byte order, field widths, alignment rules, maximum lengths, extension behavior, and compatibility rules.

Required envelope fields:

- magic and protocol version;
- header length and total/payload length;
- source and destination endpoint IDs;
- message type and schema identifier/version;
- flags and delivery class;
- message ID and optional correlation ID;
- sequence number when ordering/deduplication is requested;
- optional deadline/expiry and hop/trace metadata;
- integrity/authentication metadata appropriate to the provider.

Decoder requirements:

- validate magic, version, header and payload lengths before allocation or dispatch;
- reject integer overflow, unknown mandatory fields, invalid enums, truncation, and over-limit payloads;
- bound reassembly, outstanding requests, and per-peer memory;
- support explicit compatibility/version negotiation;
- fuzz the parser and test malformed inputs;
- keep bulk payloads out of small control packets; use bounded chunking or separately managed buffers with explicit ownership and lifetime.

The existing in-process `Message` in `port.h` remains an internal runtime structure, not the network wire format.

## 5. Delivery classes and flow control

Do not impose reliable ordered delivery on every signal. Define and test explicit classes:

1. **Best-effort / expiring telemetry:** replaceable readings and status updates; stale messages may be dropped.
2. **Reliable command/request:** bounded retries, acknowledgement semantics, deduplication/idempotency, correlation, deadlines, and explicit application response.
3. **Ordered stream:** use a stream provider or defined sequence/reassembly semantics.
4. **Bulk data:** bounded chunked transfer initially; optional registered-buffer RDMA after capability negotiation.
5. **Control/management:** lifecycle, discovery, health, configuration, and diagnostics; authenticated and rate-limited.

A successful local socket send means only that the local OS accepted data. It does not prove remote receipt or handler execution. Distinguish transport receipt acknowledgement from application completion.

Flow control must include bounded queues, receiver-advertised credits or equivalent admission control, per-class limits, backpressure, fair scheduling, and overload counters. Retries must be bounded and jittered; avoid retry storms and duplicate side effects.

## 6. DMA, IRQs, RDMA, and memory ownership

DMA and IRQs are platform/device mechanisms, not universal module messaging protocols.

- Ordinary sockets and local queues are the baseline and must not claim zero-copy or DMA.
- NIC DMA is managed by the OS/driver; AGI should use supported APIs rather than touching device registers.
- RoCEv2/RDMA requires compatible RNICs, registered/pinned memory, queue pairs, completion queues, access permissions, lifecycle management, and deployment/network configuration.
- Define buffer ownership, lifetime, bounds, registration, deregistration, and cancellation before exposing RDMA to modules.
- Interrupts/completions are consumed through OS and driver abstractions. Do not make application modules depend on hardware IRQ numbers or device-specific interrupt routing.
- Preserve a copied-buffer fallback for platforms without RDMA.

## 7. Security and trust boundaries

No network is trusted merely because it is on a private Ethernet segment. Before remote module execution is enabled:

- authenticate nodes and establish peer identity;
- authorize endpoint-to-endpoint operations and capabilities;
- encrypt traffic crossing trust boundaries;
- bind endpoint IDs to authenticated identities, not just IP/MAC addresses;
- protect against replay, spoofing, duplicate command execution, and resource exhaustion;
- bound packet sizes, queue depth, reassembly, concurrency, and retry budgets;
- make key/certificate provisioning and rotation explicit;
- log security-relevant decisions without leaking payload secrets.

Discovery must not imply authorization. Unknown peers default to denied for privileged operations.

## 8. Observability and performance methodology

Every provider exposes comparable counters and timestamps: packets/messages/bytes sent and received, drops, errors, retries, timeouts, duplicate suppression, queue depth, backpressure, negotiated capabilities, and endpoint/peer health.

Benchmarks must report:
- p50, p95, p99, and p99.9 latency (not only averages);
- throughput and message rate by payload size and delivery class;
- CPU utilization and cycles/byte where measurable;
- memory copies, allocations, queue pressure, and drops;
- loss/reordering behavior, recovery time, and tail latency under congestion;
- hardware, NIC/driver/firmware, link rate, MTU, switch topology, OS, compiler, and test configuration.

Separate **configured/negotiated link capability** from **measured application throughput**. Never claim 400/800 Gb/s or 1.6 Tb/s application performance because a NIC or standard supports that line rate.

Initial latency budgets are hypotheses, not promises. Establish baseline measurements on CI loopback and ordinary 1/10/25 GbE hardware before setting acceptance thresholds for faster hardware. Keep local IPC latency targets separate from cross-host network targets.

## 9. Implementation sequence and exit criteria

### Phase 0 — Contract and inventory
- [ ] Reconcile `interconnect.h/.c`, `bus.c`, `fabric.c`, `port.c`, `local_bus.c`, and shared-memory APIs; document the actual send/dispatch path.
- [ ] Define endpoint ID and node ID formats, lifecycle, ownership, and lookup semantics.
- [ ] Specify the versioned wire envelope, schema compatibility, maximums, and error codes.
- [ ] Define delivery classes and acknowledgement semantics.
- [ ] Map existing module message types and identify which handlers are real versus default/rejecting.
- [ ] Record current local-path latency/throughput baselines.

**Exit:** reviewed API/wire contract, threat model, message-class semantics, and baseline report.

### Phase 1 — Portable wire codec
- [ ] Implement encode/decode without native-struct serialization.
- [ ] Add golden byte-vector tests and cross-version compatibility tests.
- [ ] Add malformed/truncated/oversized/overflow test cases and fuzz harness.
- [ ] Add bounded payload and extension handling.

**Exit:** deterministic codec tests pass on supported POSIX and Windows toolchains; parser fuzzing finds no crash or unbounded allocation.

### Phase 2 — UDP/IP provider and two-process proof
- [ ] Implement provider lifecycle: configure, bind, start, stop, and cleanup.
- [ ] Support IPv4 and IPv6 with explicit bind/peer configuration.
- [ ] Integrate provider selection with the existing interconnect registry without changing module call sites.
- [ ] Add receiver validation and dispatch into the same endpoint/message handler path as local delivery.
- [ ] Add two-process loopback tests, including request/response correlation.
- [ ] Test unavailable peer, bind failure, malformed datagram, queue saturation, shutdown, and restart.
- [ ] Document firewall, port, configuration, and self-contained offline behavior.

**Exit:** two independent AGI processes exchange typed messages and correlated responses through the provider; tests prove dispatch, not merely successful socket writes.

### Phase 3 — Reliability, discovery, and policy
- [ ] Add endpoint registration and node directory with explicit configuration first.
- [ ] Add health/liveness and stale-route expiry.
- [ ] Add bounded acknowledgements, retry, duplicate suppression, idempotency, deadlines, and sequence handling for classes that require them.
- [ ] Add backpressure, fair scheduling, per-class queues, and congestion counters.
- [ ] Add authenticated peer identity and endpoint authorization.
- [ ] Test process crash/restart, address changes, loss, reordering, duplicate delivery, and overload.

**Exit:** remote delivery semantics are documented and demonstrated under injected failures; privileged operations reject unauthenticated peers.

### Phase 4 — Module adoption and end-to-end workflows
- [ ] Migrate module producers/consumers incrementally to the stable endpoint/bus API.
- [ ] Replace default/rejecting handlers with real behavior only where contracts and tests exist.
- [ ] Implement endpoint discovery/capability registration and dependency validation.
- [ ] Build a real workflow across perception/sensors → attention/routing → memory → reasoning → planning/action proposal → evaluation.
- [ ] Preserve provenance, correlation, deadlines, and failure diagnostics across every hop.
- [ ] Test local and remote placement of the same workflow without changing module-level APIs.

**Exit:** at least one meaningful multi-module workflow passes end-to-end locally and across two processes; every hop has traceable message and outcome evidence.

### Phase 5 — Benchmarking and transport selection
- [ ] Add repeatable microbenchmarks across payload sizes, concurrency levels, and delivery classes.
- [ ] Compare local queue, shared memory, UDP/IP, and TCP/QUIC where implemented.
- [ ] Measure tail latency, throughput, CPU cost, copies, drops, and recovery.
- [ ] Establish evidence-based provider selection thresholds; do not select by marketing line rate alone.
- [ ] Add performance regression reporting without making hardware-specific claims on generic CI.

**Exit:** published reproducible benchmark methodology and baseline results; provider selection justified by measured workload behavior.

### Phase 6 — Optional high-performance paths
- [ ] Evaluate TCP and QUIC for control, management, and ordered streams.
- [ ] Add RoCEv2 only with supported RNIC hardware, driver/API, registered-memory lifecycle, and integration tests.
- [ ] Define large-buffer transfer ownership and completion/cancellation semantics.
- [ ] Preserve CPU/socket fallback and feature negotiation.
- [ ] Validate congestion/loss behavior and operational configuration on a real test fabric.

**Exit:** optional provider advertises only tested capabilities and passes hardware-specific tests; core still works without it.

### Phase 7 — Local hardware and chiplet integration
- [ ] Specify PCIe provider use cases and driver boundary.
- [ ] Specify CXL provider use cases, coherency requirements, and memory ownership model.
- [ ] Specify UCIe integration boundary for compatible package/controller/PHY hardware.
- [ ] Define interrupt/completion abstraction and DMA safety rules.
- [ ] Build hardware-specific providers only against identified hardware, SDKs, drivers, and conformance evidence.
- [ ] Keep logical endpoint/message APIs unchanged.

**Exit:** each hardware provider has a real target platform, integration tests, documented limits, and no simulated compliance claims.

### Phase 8 — Multi-node operations and resilience
- [ ] Add topology-aware routing and multiple NIC/path selection.
- [ ] Add graceful node drain, rolling restart, endpoint migration, and reconnection.
- [ ] Add quotas, isolation, resource budgets, and denial-of-service protections.
- [ ] Add deployment tooling and operational diagnostics.
- [ ] Validate mixed-capability nodes and partial network failure.

**Exit:** a multi-node test deployment recovers predictably from node/link failures and exposes actionable diagnostics.

## 10. Latency and locality policy

Use the fastest safe path appropriate to placement:

- same thread/process: direct call or bounded local queue when semantics permit;
- same host: in-process queues or shared memory, with explicit synchronization and ownership;
- same machine, separate devices: supported PCIe/CXL/driver paths where the workload justifies them;
- separate hosts: Ethernet/IP, optionally RDMA for large data movement.

Do not send every small cognitive signal over the network when both endpoints are local. Avoid synchronous network round trips in latency-sensitive cognition loops where asynchronous pipelines, batching, caching, or co-location are better. A module's API remains transport-independent while deployment policy chooses locality.

## 11. Current repository reality and guardrails

At the time this roadmap is authored, the repository has an in-process port/bus path, a capability-driven provider registry, a logical UCIe-labelled software adapter, local shared-memory primitives, and hardware-fabric documentation. These do not constitute a production Ethernet provider, cross-process network transport, RDMA implementation, physical PHY, PCIe/CXL hardware backend, or UCIe-compliant PHY/protocol stack.

The existing `Message` payload is bounded and intended for local runtime delivery; it must not be reused as a network wire ABI. Existing module inventory counts are not evidence that every module has a real handler. See [Protocols](PROTOCOLS.md), [Hardware fabric](HARDWARE_FABRIC.md), [Module contract](MODULE_CONTRACT.md), and [Module maturity](../MODULE_MATURITY.md).

Implementation invariants:

- no proprietary wire protocol where an open standard fits;
- no hardware capability claims without hardware and tests;
- no module dependence on MAC/IP/socket/IRQ/device-specific details;
- no unbounded queues, allocations, retries, or reassembly;
- no silent delivery success when only local enqueue/send succeeded;
- no network trust based solely on link membership;
- no required hosted service or network dependency for the self-contained local core;
- every milestone includes tests, docs, diagnostics, and explicit limitations.

## 12. Related work and references

- [Ethernet transport contract (PR #136)](https://github.com/usamaizm/agi/blob/feat/ethernet-interconnect-foundation/docs/ETHERNET_TRANSPORT.md) — architecture decision and initial wire/provider requirements.
- [Hardware fabric](HARDWARE_FABRIC.md) — provider model and hardware compatibility boundaries.
- [Protocols](PROTOCOLS.md) — actual runtime messaging behavior.
- [Nervous-system design](NERVOUS_SYSTEM.md) — intended module signaling model.
- [Module contract](MODULE_CONTRACT.md) — maturity, metadata, lifecycle, and evidence rules.
- [Build and testing](BUILD_AND_TESTING.md) — supported build/test workflow.
- GitHub [integration issue #55](https://github.com/usamaizm/agi/issues/55) and [module maturity issue #14](https://github.com/usamaizm/agi/issues/14) — existing project tracking context.

Individual phases should become focused issues/PRs. Do not mark a phase complete until its exit criteria are met and CI or hardware test evidence is linked.
