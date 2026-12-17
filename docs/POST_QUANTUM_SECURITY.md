# Post-quantum security architecture

Status: **mandatory production requirement; strict OpenSSL QUIC/TLS policy and POSIX live transport hardening are merged; the transport is not yet registered as a runtime provider and remote kernel ingress remains disabled**.

AGI's network fabric must not rely on RSA, ECDSA, Ed25519, classical Diffie-Hellman, or classical-only TLS as its only protection. Post-quantum cryptography (PQC) is a release-blocking requirement for remote module traffic, not an optional plugin or a future optimization.

## Required cryptographic profile

### Key establishment and transport confidentiality

- Use TLS 1.3 over QUIC for the production IP transport.
- Require the IETF hybrid group `X25519MLKEM768` (RFC 10024): X25519 plus NIST ML-KEM-768 (FIPS 203).
- Configure the TLS stack to reject connections that do not negotiate the required hybrid group. No classical-only downgrade or silent fallback is permitted.
- Use an approved TLS 1.3 AEAD suite, with `TLS_AES_256_GCM_SHA384` as the initial preferred profile.
- Disable QUIC 0-RTT for state-changing AGI module messages until replay and idempotency semantics are explicitly proven safe.

The hybrid construction is intentional: the IETF specification combines the two key exchanges so that the session remains protected if at least one component remains secure. It gives AGI post-quantum protection while retaining a classical hedge during the transition.

### Peer identity and authentication

- Use NIST ML-DSA-65 (FIPS 204) certificates for node identity and mutual authentication.
- Encode ML-DSA public keys and signatures in X.509 using RFC 9881.
- Validate the certificate chain against AGI-managed trust roots, check validity and revocation/rotation policy, and bind the certificate identity to the node ID and its authorized endpoint IDs.
- Do not accept a classical-only certificate as a fallback. A peer without a valid PQ identity is not an authenticated AGI peer.
- Apply authorization separately to principal, source endpoint, destination endpoint, message type, and relevant capability/tenant boundary.

ML-KEM establishes shared secrets; it does not authenticate a peer. ML-DSA authentication is therefore required as a separate control.

### Data integrity, replay, and key lifecycle

- Let the authenticated encrypted transport provide packet confidentiality and integrity; retain the wire CRC only for accidental-corruption diagnostics.
- Use QUIC packet protection/replay handling plus AGI-level message IDs, bounded deduplication windows, expiry/deadlines, and idempotency rules for application-level replay. The transport replay window described below is a short-lived listener-generation guard, not a durable substitute for application idempotency.
- Rotate node certificates and keys, support trust-root rollover, protect private keys using OS keystores/HSMs where available, and never log private key material or shared secrets.
- Keep algorithm identifiers and protocol versions explicit in handshake telemetry. Fail closed on unknown, downgraded, or unsupported profiles.
- Make cryptographic randomness, constant-time library operations, memory cleansing, and dependency patching part of the security review.

## Initial implementation choice

Use OpenSSL 3.5 LTS or later as the initial cryptographic and QUIC backend. OpenSSL 3.5 provides ML-KEM, ML-DSA, the `X25519MLKEM768` TLS group, QUIC clients, and native QUIC servers. AGI uses OpenSSL's native QUIC API rather than introducing a second TLS implementation.

The first implementation slice is `security/pqc_quic_tls.c` and `.h`. It creates native QUIC client/server TLS contexts and enforces singleton allow-lists for `X25519MLKEM768`, `mldsa65`, and `TLS_AES_256_GCM_SHA384`; QUIC's TLS 1.3-only protocol; mutual peer-certificate verification; mandatory AGI ALPN; no early data; and disabled session caching/tickets. The credential loader requires explicit PEM identity and trust files and rejects local identities that do not use ML-DSA-65 keys. Client helpers configure ALPN and DNS-SAN verification. Its post-handshake verifier checks the actual negotiated group, cipher, ALPN, peer ML-DSA-65 public key, peer handshake signature, and ML-DSA-65 keys/signatures throughout the verified certificate chain. The optional `make test-pqc` target generates ML-DSA-65 and RSA test identities, accepts the PQ identity, and proves that a classical RSA identity is rejected.

The identity-policy layer in `security/pqc_identity_policy.c/.h` extracts required node, tenant, endpoint, and capability URIs from the already chain-validated ML-DSA certificate's URI subjectAltName: `spiffe://agi/node/<node-id>`, `spiffe://agi/tenant/<tenant-id>`, `spiffe://agi/endpoint/<endpoint-id>`, and `spiffe://agi/capability/<capability-id>`. Exactly one node and tenant, plus bounded nonempty endpoint and capability lists, are required. Duplicate, malformed, unknown AGI URI claims, missing claims, and over-limit lists fail closed. The extended message authorization check requires the wire source to be certificate-bound, the destination to be in an explicit local endpoint allow-list, the message type to be allowed, the peer tenant to match the local tenant, and the certificate to carry the required capability. The verified-connection helper extracts these claims only after strict PQC session verification; the live QUIC request/response test applies tenant, capability, endpoint, destination, and message-type policy to both directions. This still does not deliver remote messages to kernel mailboxes.

A first POSIX QUIC transport slice now exists in `security/pqc_quic_transport.c/.h`. It opens a UDP-backed OpenSSL QUIC listener or client connection, performs the mutual-authenticated handshake using the strict contexts, verifies the negotiated PQ profile before returning a connection, and uses one bidirectional QUIC stream per framed AGI wire message. The message envelope is length-prefixed and bounded; QUIC supplies reliable ordered delivery and authenticated encryption. A separate-process test generates an ML-DSA-65 CA and issues its leaf certificates through an OpenSSL CA database. It exercises a request/response message exchange over a live QUIC connection, verifies that a client restricted to classical X25519 cannot connect to the hybrid-only server, verifies that an RSA client identity is rejected even when the client retains hybrid key establishment, and revokes a separately issued ML-DSA client certificate before proving that the server rejects that revoked leaf during live mutual authentication. The positive exchange uses a different, non-revoked ML-DSA identity under the same CRL.

This is still **not production-ready remote module dispatch**. The transport currently provides POSIX socket lifecycle only; Windows socket lifecycle is fail-closed. CRL checking is now mandatory for QUIC sessions. Listener/client startup additionally refuses contexts with absent, not-yet-valid, or expired loaded CRLs; OpenSSL rechecks CRL validity during certificate verification. Live integration coverage proves rejection of a genuinely revoked ML-DSA leaf certificate. A correctly CA-signed expired-CRL fixture now proves the startup freshness gate rejects stale CRLs; automated refresh/monitoring remains unimplemented. Automated revocation issuance/refresh, CRL freshness monitoring, trust-root rollover orchestration, and private-key rotation/HSM integration still require implementation. Listener accept and client/server TLS-over-QUIC handshake processing use configurable monotonic deadlines (5 seconds by default; 1..60000 ms). Tests cover an idle listener and a peer that sends a valid QUIC Initial then stalls before completing mutual authentication; the server times out and releases its pending connection reservation. The transport replay window is bounded to 1024 entries per listener generation and 64 live entries per tenant, keyed by authenticated tenant/node/source/sequence and fingerprinted with SHA-256. Entries expire after 10 minutes. Exact duplicates return AGI_ERR_STATE, sequence reuse with different content returns AGI_ERR_INVALID, and exhausted capacity fails closed with AGI_ERR_FULL. All authenticated inbound messages require nonzero sequence numbers; missing sequence values fail closed regardless of delivery class. This cache does not survive listener-generation replacement or process restart; durable idempotency must still be enforced by the application action gateway for state-changing work. Stream accept/send/receive operations now use a configurable absolute I/O deadline (5 seconds by default, 1..60000 ms configurable); this bounds an idle peer from holding an application stream operation forever. TLS/QUIC handshakes use the separate configurable listener/client handshake deadline described below. Trust-root rotation must use a new immutable SSL_CTX/listener generation: validate the new roots and CRL, start the replacement listener, route new sessions to it, then drain and close the old listener/sessions. The transport is not registered with the runtime provider registry and does not deliver messages into kernel mailboxes.

Platforms without a supported OpenSSL 3.5+ build keep remote module ingress disabled. No classical-only fallback is permitted.

## AGI transport consequences

The current Ethernet UDP provider is a transport prototype, not a secure production transport. Its CRC-32 is not authentication or encryption. The callback-based trust seam has been removed. Raw UDP provider registration and raw UDP kernel ingress now fail closed; the UDP implementation is limited to isolated codec and socket tests.

Production module ingress must occur only after a PQ-authenticated QUIC session has been established, the actual negotiated profile has been checked, and the remote ML-DSA principal has been bound to authorized endpoint IDs.

The remaining implementation sequence is:
1. Automate CRL refresh/monitoring, add revoked-intermediate coverage, and complete immutable SSL_CTX/listener generation rollover orchestration; the current stack includes freshness gating, an expired-CRL test, and a graceful-drain primitive.
2. Expand handshake failure-injection and shutdown/recovery coverage; listener/stream deadlines, per-tenant connection and byte-rate quotas, bounded transport replay detection, and graceful drain have initial implementations and live integration tests. The action gateway now has thread-safe, requester/operation-scoped idempotency with an optional fsync-backed recovery journal; certificate-identity binding, journal compaction/retention, and broader recovery procedures remain required.
3. Port the socket lifecycle to Windows and add cross-platform PQC QUIC CI; platforms without the complete profile remain disabled.
4. Integrate the secure provider with the interconnect registry and kernel ingress only after all authorization and lifecycle gates are complete and tested.
5. Benchmark throughput, latency, CPU, memory, handshake sizes, and concurrent peers before hardware offload.

## Standards and references

- NIST FIPS 203 — ML-KEM: https://csrc.nist.gov/pubs/fips/203/final
- NIST FIPS 204 — ML-DSA: https://csrc.nist.gov/pubs/fips/204/final
- NIST FIPS 205 — SLH-DSA: https://csrc.nist.gov/pubs/fips/205/final
- IETF RFC 10024 — PQ/T hybrid key agreement for TLS 1.3: https://www.rfc-editor.org/rfc/rfc10024
- IETF RFC 9881 — ML-DSA in X.509 PKI: https://www.rfc-editor.org/rfc/rfc9881
- OpenSSL post-quantum support: https://docs.openssl.org/3.5/


### Per-tenant connection isolation

The QUIC listener enforces both a global concurrent-connection ceiling and a tenant-specific ceiling after the peer certificate has been validated and its tenant URI SAN parsed. Tenant quotas are held in a bounded 64-entry table; a tenant first seen without an explicit setting receives a default limit of 16. Operators can configure a tenant limit from 1 to 1024 before accepting sessions. A full tenant table rejects additional previously unseen tenants rather than bypassing isolation. Tenant occupancy is released when the authenticated connection object is destroyed. These are concurrent-session quotas, not byte-rate or compute quotas.


### QUIC handshake deadlines

The listener no longer blocks indefinitely while waiting for a new connection. It uses nonblocking connection acceptance and a finite readiness wait, independently configurable from the subsequent peer-handshake deadline. Accepted server connections and outgoing clients drive the QUIC handshake through nonblocking OpenSSL operations, pollable network descriptors, QUIC timer events, and one monotonic absolute deadline. The listener's connection-arrival wait and the accepted peer's TLS-over-QUIC handshake have independent 5000 ms defaults; each is configurable from 1..60000 ms. The client exposes the same bounded range through its timeout-aware connect API. A timeout closes the incomplete connection and does not create an authenticated connection state or consume a tenant connection slot. Current tests cover the idle-listener timeout, successful live PQC handshakes, and a peer that sends a valid Initial and stalls mid-handshake.

### Per-tenant byte-rate backpressure

Each authenticated tenant may be assigned an aggregate ingress-plus-egress byte token bucket. The default is unlimited until an operator configures a rate; a configured rate is bounded to 1 byte/s..1 GiB/s with a burst of 1 byte..16 MiB. The bucket is shared across that tenant's authenticated connections, so opening additional sessions does not multiply its configured allowance. Message bytes are charged before application payload transmission and before the receiver reads the declared frame body. When tokens are unavailable, the operation waits for refill only within the same absolute stream I/O deadline; if the budget cannot become available in time, the operation fails with the existing I/O status. The receive path reads only the bounded frame length before charging, and wire-frame maximums remain enforced. A frame larger than the configured burst is rejected immediately because the bucket can never accumulate enough tokens for it. This is byte-rate backpressure, not a compute quota, and operators must choose rates/bursts appropriate to their largest permitted message and workload.

### Application idempotency

The action gateway now scopes idempotency keys by requester, action, resource, and caller-supplied key, preventing unrelated principals or operations from sharing a result namespace. The bounded store serializes begin/finish/lookups with a portable atomic lock and returns copied entries rather than exposing pointers after unlocking. It can now be opened with an append-only journal: POSIX files are restricted to mode 0600, while Windows deployments must apply an appropriate filesystem ACL externally. Begin and terminal records are flushed and fsynced/committed before the in-memory state is updated, and restart recovery restores both completed results and pending claims. A malformed or truncated journal fails closed; a pending claim is never silently retried as new work. The store remains capped at 128 entries with no expiry or compaction, and each journal path must have a single writer process. Its FNV record checksum detects accidental corruption but is not a cryptographic tamper-proof authenticator. The generic action-gateway API still accepts a requester field, but the new PQC adapter derives that field from the verified ML-DSA peer certificate and checks certificate-bound source endpoint, local target endpoint, tenant, message-type, and capability policy before calling the gateway. The adapter requires a durable idempotency store and derives its idempotency key/fingerprint from the wire message. This adapter does not connect the transport to kernel mailboxes or enable remote module dispatch; broader recovery/rotation procedures and a reviewed kernel-ingress policy remain required.

### QUIC stream I/O deadlines

After the authenticated handshake, client and server connection objects switch to nonblocking application I/O. Stream accept, send, and receive operations are driven through OpenSSL 3.5+ QUIC readiness polling with one monotonic absolute deadline per operation. The default is 5000 ms; callers may configure 1..60000 ms per authenticated connection. Repeated partial progress does not reset the deadline. A timeout fails the operation with the transport I/O error rather than leaving a worker blocked indefinitely. The initial listener/client handshake is separately bounded by the handshake deadline described above.
