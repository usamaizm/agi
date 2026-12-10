# Ethernet transport contract

Status: **architecture contract; no production Ethernet socket or RDMA provider is implemented yet**.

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

The network wire format must be explicitly serialized. Never transmit a native C struct directly: padding, alignment, endianness, and ABI differences make that non-portable.

The versioned envelope must carry at least:

- magic and wire-format version;
- header length and payload length;
- source and destination endpoint IDs;
- message type and flags;
- schema/version identifier;
- correlation/message identifier;
- sequence number where ordering is requested;
- optional deadline/expiry;
- integrity field or authenticated protection metadata.

All integer fields use network byte order. Decoders validate lengths, versions, enum values, and configured maximums before allocating or dispatching payloads. Unknown optional fields can be skipped only when the envelope version defines that behavior.

The existing in-process `Message` structure is not itself the network wire format. Its 256-byte payload bound is also not an appropriate limit for future bulk data. Large payloads should use separately managed buffers or chunked transfer with explicit ownership and lifetime.

## Delivery classes

The fabric must make delivery semantics explicit instead of imposing one expensive behavior on every message:

1. **Best-effort datagram:** telemetry and replaceable state updates; expiry is preferable to stale delivery.
2. **Reliable message:** control requests and state-changing commands; bounded retry, duplicate detection, correlation, and deadline handling.
3. **Ordered stream:** workloads whose consumers require byte/message order; use a stream transport or explicit sequence/reassembly.
4. **Bulk data:** large tensors, images, model parameters, or memory regions; use chunking initially and optional RDMA registered-buffer transfer when both endpoints negotiate support.

A successful local socket send means the operating system accepted the datagram; it does not prove remote receipt or application processing. A transport acknowledgement, when used, must be distinguished from an application-level response.

## RDMA and DMA boundary

RoCEv2 is an optional optimization for large data movement between compatible RNICs. It requires registered/pinned memory, queue-pair and completion-queue lifecycle, access permissions, device/driver support, and a suitable network configuration. It is not a drop-in replacement for ordinary messages, and the AGI core must work without it.

DMA is a hardware capability of a device/adapter, not a universal application message protocol. Providers advertise DMA/RDMA capabilities only when those operations are actually implemented and validated. CPU fallback or copied socket I/O remains available.

## Security and operational requirements

- Authenticate peers and authorize endpoint-to-endpoint capabilities.
- Use encryption for traffic crossing trust boundaries; do not assume a private Ethernet segment is trusted.
- Bound packet sizes, reassembly memory, outstanding requests, queues, and retry counts.
- Prevent replay/duplicate command execution with message IDs and idempotency policy.
- Expose counters for bytes, packets, drops, retries, timeouts, queue pressure, and negotiated capabilities.
- Treat link loss and peer restart as normal lifecycle events; rediscover and reconnect without silently claiming delivery.

## Implementation sequence

1. Define and test the portable serialized envelope and endpoint-address representation.
2. Implement a UDP/IP provider and receiver path with loopback integration tests across two processes.
3. Add discovery/configuration and peer authentication; document firewall and deployment behavior.
4. Benchmark throughput, latency percentiles, CPU cost, loss, queue pressure, and recovery under controlled conditions.
5. Add optional TCP/QUIC control/stream providers where measurements justify them.
6. Add an optional RoCEv2 provider for registered-buffer bulk transfers on supported NICs.
7. Add physical UCIe, PCIe, and CXL integrations only against real hardware, drivers, and conformance evidence.

The first implementation must not advertise 800 Gb/s, 1.6 Tb/s, RDMA, or standards compliance based solely on a configured link-rate field. Report negotiated hardware capability separately from measured application throughput.
