# Ethernet UDP provider

Status: **isolated transport prototype only; not registered as a runtime provider and not permitted to deliver into module mailboxes**.

The UDP implementation remains useful for codec and socket-loopback tests. It is not an AGI remote-module transport. CRC-32 is accidental-corruption detection only; it is not authentication, confidentiality, or replay protection.

## What is implemented

- A version 1 binary message envelope in `interconnect_wire.h/.c`.
- Explicit big-endian integer encoding; no native C structs are sent on the wire.
- Fixed endpoint ID fields, message type, delivery-class field, sequence and correlation IDs, payload length, flags, and CRC-32 integrity check.
- A bounded 1,200-byte UDP datagram format, with payload limited to 1,096 bytes.
- IPv4/IPv6 UDP socket setup, including Winsock support.
- Explicit peer-to-host/port mapping and synchronous receive callbacks.
- Loopback codec/socket tests and an independent-process sender/receiver test.

## Production caller

`agi doctor` is the production caller for this substrate. It initializes
only the transport record, queries `agi_udp_transport_status()`, and
requires `agi_udp_transport_require_authenticated()` before it would ever
report the transport available. Plain UDP fails that auth gate
(`AGI_ERR_STATE`), so doctor reports
`NOT AVAILABLE: Ethernet UDP transport ...` and starts no socket, sends
no datagram, and receives nothing. `module_server` registration state is
reported on the adjacent doctor line; runtime registration itself runs
once through `module_server_register_all()` from `init.c`.

## Security boundary

- `agi_udp_transport_register_provider()` always returns `AGI_ERR_STATE`. Plain UDP is never advertised to the runtime interconnect registry.
- `agi_udp_transport_poll_kernel()` always returns `AGI_ERR_STATE`. No raw UDP datagram can enter a local module mailbox, regardless of caller callbacks.
- The previous callback-based authenticator/authorizer seam has been removed. A user-supplied callback around plaintext UDP is not a replacement for a PQ-authenticated, encrypted transport.
- The generic receive callback is retained only for isolated protocol and transport testing. Do not connect it to module dispatch or treat it as a trusted remote principal.
- Production inter-node communication is blocked pending the native QUIC/TLS provider described in [Post-quantum security](POST_QUANTUM_SECURITY.md).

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

CRC-32 covers the complete header with the checksum field treated as zero, followed by the payload. It must never be interpreted as a cryptographic check.

## Tests

- `make tests/test_ethernet_udp` builds codec and socket loopback coverage.
- `./tests/test_ethernet_udp` runs the in-process loopback test, including assertions that provider registration and kernel ingress fail closed.
- `python3 tests/test_ethernet_udp_process.py` starts separate sender and receiver processes and verifies transport-level datagram delivery only.
- `make test` includes both UDP prototype tests.

The production transport milestone is a QUIC/TLS 1.3 provider using the strict profile in [Post-quantum security](POST_QUANTUM_SECURITY.md), followed by certificate lifecycle, principal-to-endpoint authorization, replay controls, reliable delivery classes, and independent-process negative tests. RDMA and hardware transports remain later optional phases.
