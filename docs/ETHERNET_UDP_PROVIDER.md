# Ethernet UDP provider

Status: **initial transport prototype only**. Raw UDP is not a production-secure remote module transport. The guarded kernel callback seam is not cryptographic authentication and must not be used as a substitute for the post-quantum security profile in [Post-quantum security](POST_QUANTUM_SECURITY.md).

## What is implemented

- A version 1 binary message envelope in `interconnect_wire.h/.c`.
- Explicit big-endian integer encoding; no native C structs are sent on the wire.
- Fixed endpoint ID fields, message type, delivery-class field, sequence and correlation IDs, payload length, flags, and CRC-32 integrity check.
- A bounded 1,200-byte UDP datagram format, with payload limited to 1,096 bytes. This fits within a conventional 1,500-byte IP MTU, but deployments with smaller path MTUs or encapsulation must validate fragmentation behavior.
- IPv4/IPv6 address-family selection through `getaddrinfo` and UDP sockets, including Winsock on Windows.
- A configured endpoint-to-host/port peer table, with addresses resolved once during provider startup rather than on each send.
- A receive poll API with a synchronous callback; the callback's payload pointer is valid only during that callback.
- Registration with the existing interconnect provider registry as an Ethernet transport with message and remote capabilities.
- Loopback codec/socket tests and an independent-process sender/receiver integration harness.

## What is not implemented yet

- No automatic peer discovery or endpoint directory; peers are configured explicitly.
- UDP is best-effort. The initial provider does not implement acknowledgements, retransmission, ordering, deduplication, or delivery completion.
- `agi_udp_transport_poll_kernel()` can now inject a received message into a named local module mailbox after mandatory authentication and authorization callbacks succeed. The queued `Message` retains `is_remote`, the remote endpoint ID, and the authenticated principal; remote senders use the reserved `from_port == -2` value and are never impersonated as a local module or the system endpoint.
- The host application must provide authentication and authorization callbacks. These callbacks are only a guarded integration seam; they do not provide PQ cryptography or protect datagrams in transit. A verifier that checks a detached HMAC/signature alone does not provide confidentiality or forward secrecy. The raw UDP provider must not be exposed as a production remote-module path. Production traffic requires the PQ-secure transport profile documented in [Post-quantum security](POST_QUANTUM_SECURITY.md). CRC-32 remains corruption detection only.
- No managed receiver thread or automatic application-startup lifecycle is included; the embedding runtime owns polling and shutdown.
- No congestion-control policy beyond OS UDP behavior and caller-managed polling/queues.
- No zero-copy, DMA, RDMA, RoCEv2, TCP, or QUIC path.
- No measured 400/800 GbE or 1.6 TbE performance claim. The current 1,200-byte datagram cap is a conservative initial software transport choice, not a high-throughput tuning result.
- The provider is not a UCIe, PCIe, or CXL hardware implementation and does not implement a physical PHY.

## Wire envelope

The fixed 104-byte header contains:

| Offset | Width | Field |
|---:|---:|---|
| 0 | 4 | Magic |
| 4 | 2 | Protocol version |
| 6 | 2 | Header size |
| 8 | 4 | Flags |
| 12 | 4 | Payload length |
| 16 | 2 | Message type |
| 18 | 2 | Delivery class |
| 20 | 8 | Sequence number |
| 28 | 8 | Correlation ID |
| 36 | 32 | Source endpoint ID |
| 68 | 32 | Destination endpoint ID |
| 100 | 4 | CRC-32 |

Integers use network byte order. CRC-32 covers the complete header with the checksum field treated as zero, followed by the payload. This detects accidental corruption; it is **not** cryptographic authentication.

## Minimal provider setup

The embedding runtime initializes a transport, adds explicit peer routes before starting it, binds a UDP socket, and registers the provider. For module delivery, it must install both security callbacks with `agi_udp_transport_set_security()` and call `agi_udp_transport_poll_kernel()`. The generic callback API remains available for non-kernel consumers.

```c
AgiUdpTransport transport;
agi_udp_transport_init(&transport);
agi_udp_transport_add_peer(&transport, "reasoning",
                           "192.0.2.20", 41000);
agi_udp_transport_start(&transport, "0.0.0.0", 41000);
agi_udp_transport_register_provider(&transport,
                                    "agi-ethernet-udp", 50);

/* Runtime-owned receive loop: poll(..., dispatch_message, runtime). */
/* Stop the transport during orderly shutdown. */
```

The example address is documentation-only. Deployments must supply their own addresses, firewall rules, endpoint authorization, and lifecycle management. The transport must be stopped before its context is destroyed or unregistered.

## Identity model

- AGI endpoint IDs identify logical modules.
- Node IDs identify runtime instances and are planned for the endpoint directory.
- IP address and UDP port are network locators.
- MAC addresses are link-local interface addresses; they are not stable module IDs and are not routed end-to-end across IP networks.

## Tests

- `make tests/test_ethernet_udp` builds codec and socket loopback coverage.
- `./tests/test_ethernet_udp` runs the in-process loopback test.
- `python3 tests/test_ethernet_udp_process.py` starts separate sender and receiver processes and verifies message dispatch to the receiver callback.
- `make test` includes both checks.

The next required increment is a production QUIC/TLS 1.3 provider that enforces X25519MLKEM768 key establishment and ML-DSA-65 mutual certificate authentication with no classical-only fallback. Then add certificate lifecycle, replay protection, reliable delivery classes, endpoint discovery, congestion/backpressure policy, and workload benchmarks. RDMA and hardware transports remain optional later phases.

## Authenticated module ingress

`agi_udp_transport_poll_kernel()` is the guarded receive-to-module path. Both callbacks are mandatory:

- `AgiUdpAuthenticate` validates the datagram's cryptographic peer proof and returns a principal. It must verify that the authenticated principal is entitled to assert the `message->source` endpoint ID; trusting that string alone is not authentication.
- `AgiUdpAuthorize` applies the principal/source/target/message-type policy. A non-`1` result rejects the packet.

Only after both callbacks accept does AGI enqueue the payload. Messages larger than the local mailbox payload limit are rejected rather than truncated. The kernel mailbox's `Message` records `is_remote`, `remote_source`, and `remote_principal`; local module handlers can distinguish remote messages without trusting `from_port` as a remote identity. The remote source is not represented as a local port and is never converted to the `system` sender.

This is a fail-closed integration seam, not a cryptographic implementation. It does not satisfy AGI's PQC requirement. Do not use it to admit production remote traffic. Only a PQ-authenticated secure session with a verified ML-DSA identity and required ML-KEM hybrid key exchange may be bound to this ingress API.
