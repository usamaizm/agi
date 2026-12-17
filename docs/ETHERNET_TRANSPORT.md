# Ethernet transport contract

Status: **architecture contract**. The UDP/IP provider exists as an isolated, fail-closed prototype ([Ethernet UDP provider](ETHERNET_UDP_PROVIDER.md)); a PQC QUIC transport slice is merged but not registered as a runtime provider ([Post-quantum security](POST_QUANTUM_SECURITY.md)). No RDMA provider is implemented. Remote module dispatch remains disabled.

## Decision

AGI uses Ethernet with IP as its universal system-level network foundation. The logical endpoint API and message contract remain independent of the underlying link. The first network provider will use UDP/IP for datagram delivery, with reliability, ordering, and flow-control semantics selected explicitly by message class. TCP or QUIC may serve management and reliable-stream workloads. RoCEv2 is an optional high-performance data path for bulk buffers; it is not required for baseline operation.

This is an architecture decision, not a claim that every AGI module or host must support every Ethernet speed or RDMA feature.

## Layer responsibilities

| Layer | Responsibility |
| --- | --- |
| AGI endpoint contract | Stable module identity, message type, schema version, correlation ID, capabilities |
| AGI fabric | Discovery, routing, authorization, priorities, queue policy, health and retry policy |
| UDP/IP provider | Portable routed datagram transport between AGI processes |
| TCP/QUIC provider | Optional reliable streams and secure control/management traffic |
| RoCEv2 provider | Optional RDMA operations over a compatible loss-managed Ethernet fabric |
| Ethernet MAC/PHY | Link-layer framing and physical signaling supplied by NICs and switches |

Ethernet is not a replacement for UCIe, PCIe, or CXL at their respective hardware boundaries. Those standards are optional hardware providers beneath the same AGI endpoint contract. The software must never label an ordinary UDP socket as RDMA, DMA, CXL coherence, or UCIe compliance.

## Endpoint identity and addressing

A module has a stable logical AGI endpoint identifier that is independent of its network location. A discovered network route associates that endpoint with one or more transport addresses.

- **MAC address:** link-local Ethernet interface identity, useful for neighbor discovery, diagnostics, and local-link policy. It is not the AGI module's universal identity and normally is not carried as an end-to-end address across routers.
- **IP address:** routable host/interface address (IPv4 or IPv6).
- **UDP/TCP port:** identifies the AGI transport service on a host.
- **AGI endpoint ID:** identifies the destination module regardless of host, NIC, IP address, or transport.

Do not hard-code MAC addresses as module IDs. NICs can change, hosts can have multiple interfaces, and routers replace the link-layer frame at each hop.

## Message envelope requirements

The implemented envelope is specified in [Ethernet UDP provider](ETHERNET_UDP_PROVIDER.md) (104-byte header, big-endian, endpoint IDs, delivery class, sequence and correlation IDs, CRC-32 for accidental corruption only). Contract rules that remain binding: never transmit a native C struct; decoders validate lengths, versions, enum values, and configured maximums before allocating or dispatching; the in-process Message structure is not the wire format and its 256-byte payload bound is not a bulk-data limit.

## Delivery classes

The fabric must make delivery semantics explicit instead of imposing one expensive behavior on every message:

These classes are the AgiDeliveryClass values in interconnect_wire.h (best-effort, reliable, ordered, bulk, control).

1. **Best-effort datagram:** telemetry and replaceable state updates; expiry is preferable to stale delivery.
2. **Reliable message:** control requests and state-changing commands; bounded retry, duplicate detection, correlation, and deadline handling.
3. **Ordered stream:** workloads whose consumers require byte/message order; use a stream transport or explicit sequence/reassembly.
4. **Bulk data:** large tensors, images, model parameters, or memory regions; use chunking initially and optional RDMA registered-buffer transfer when both endpoints negotiate support.

A successful local socket send means the operating system accepted the datagram; it does not prove remote receipt or application processing. A transport acknowledgement, when used, must be distinguished from an application-level response.

## RDMA and DMA boundary

RoCEv2 is an optional optimization for large data movement between compatible RNICs. It requires registered/pinned memory, queue-pair and completion-queue lifecycle, access permissions, device/driver support, and a suitable network configuration. It is not a drop-in replacement for ordinary messages, and the AGI core must work without it.

DMA is a hardware capability of a device/adapter, not a universal application message protocol. Providers advertise DMA/RDMA capabilities only when those operations are actually implemented and validated. CPU fallback or copied socket I/O remains available.

## Security and operational requirements

Peer authentication, encryption, replay and idempotency controls are specified in [Post-quantum security](POST_QUANTUM_SECURITY.md) and are release-blocking for remote traffic. Operational requirements that remain: bound packet sizes, reassembly memory, outstanding requests, queues, and retry counts; expose counters for bytes, packets, drops, retries, timeouts, queue pressure, and negotiated capabilities; treat link loss and peer restart as normal lifecycle events.

## Implementation sequence

1. Done: serialized envelope and endpoint addressing (interconnect_wire).
2. Done as isolated prototype: UDP/IP provider with two-process loopback tests; registration and kernel ingress fail closed.
3. Partly done: PQC peer authentication and cert-bound identity merged; discovery/configuration and deployment documentation remain.
4. Open: benchmark throughput, latency percentiles, CPU cost, loss, queue pressure, and recovery.
5. Partly done: PQC QUIC transport slice merged (POSIX); runtime-provider registration and mailbox delivery remain gated.
6. Open: optional RoCEv2 provider for registered-buffer bulk transfers.
7. Open: physical UCIe/PCIe/CXL only against real hardware and conformance evidence.

The first implementation must not advertise 800 Gb/s, 1.6 Tb/s, RDMA, or standards compliance based solely on a configured link-rate field. Report negotiated hardware capability separately from measured application throughput.
