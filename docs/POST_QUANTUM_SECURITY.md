# Post-quantum security architecture

Status: **required architecture for production inter-node communication; implementation pending**.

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
- Use QUIC packet protection/replay handling plus AGI-level message IDs, bounded deduplication windows, expiry/deadlines, and idempotency rules for application-level replay.
- Rotate node certificates and keys, support trust-root rollover, protect private keys using OS keystores/HSMs where available, and never log private key material or shared secrets.
- Keep algorithm identifiers and protocol versions explicit in handshake telemetry. Fail closed on unknown, downgraded, or unsupported profiles.
- Make cryptographic randomness, constant-time library operations, memory cleansing, and dependency patching part of the security review.

## Initial implementation choice

Evaluate OpenSSL 3.5 LTS or later as the cryptographic backend because it provides standardized ML-KEM, ML-DSA, and the TLS 1.3 `X25519MLKEM768` group. Pair it with a maintained QUIC implementation that demonstrably supports the required OpenSSL version and hybrid group on every supported platform. Pin minimum versions and test the negotiated group and certificate signature in CI; library presence alone is not proof of PQ protection.

If the selected QUIC stack cannot provide ML-DSA certificate authentication and the required hybrid group on Windows and POSIX, choose another maintained stack or keep remote module ingress disabled on that platform. Do not quietly downgrade.

## AGI transport consequences

The current Ethernet UDP provider is a transport prototype, not a secure production transport. Its CRC-32 is not authentication or encryption. The callback seam added for guarded module ingress is not a cryptographic implementation and must not be treated as satisfying this requirement.

Production module ingress must occur only after a PQ-authenticated secure session has been established and the remote principal has been bound to the session. Raw UDP datagrams must not be injected into module mailboxes. The current raw UDP path may remain for isolated codec/transport tests, but production startup must not expose it as a trusted remote provider.

The likely production progression is:
1. Keep the current wire envelope as a logical message format, with a versioned migration for larger QUIC/TLS handshake and record overhead.
2. Add a QUIC/TLS 1.3 provider with required X25519MLKEM768 and ML-DSA-65 mutual identity.
3. Add peer identity-to-endpoint authorization, certificate lifecycle, revocation/rotation, and replay controls.
4. Add independent-process integration tests that assert the actual negotiated group and ML-DSA certificate type, reject classical-only peers, and prove that unauthorized messages never reach module handlers.
5. Benchmark throughput, latency, CPU, memory, handshake sizes, and concurrent peers before choosing MTU, stream/datagram framing, and hardware offload.

## Standards and references

- NIST FIPS 203 — ML-KEM: https://csrc.nist.gov/pubs/fips/203/final
- NIST FIPS 204 — ML-DSA: https://csrc.nist.gov/pubs/fips/204/final
- NIST FIPS 205 — SLH-DSA: https://csrc.nist.gov/pubs/fips/205/final
- IETF RFC 10024 — PQ/T hybrid key agreement for TLS 1.3: https://www.rfc-editor.org/rfc/rfc10024
- IETF RFC 9881 — ML-DSA in X.509 PKI: https://www.rfc-editor.org/rfc/rfc9881
- OpenSSL post-quantum support: https://docs.openssl.org/3.5/
