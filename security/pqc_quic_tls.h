#ifndef AGI_PQC_QUIC_TLS_H
#define AGI_PQC_QUIC_TLS_H

#include <openssl/ssl.h>

#ifdef __cplusplus
extern "C" {
#endif

/* AGI's production QUIC TLS policy. Requires OpenSSL 3.5 or newer.
 * Callers must load an ML-DSA-65 certificate/private key and the AGI trust
 * store before accepting connections. The context never loads ambient roots. */
#define AGI_PQC_QUIC_ALPN "agi-interconnect/1"
#define AGI_PQC_QUIC_GROUP "X25519MLKEM768"
#define AGI_PQC_QUIC_SIGNATURE "mldsa65"
#define AGI_PQC_QUIC_CIPHER "TLS_AES_256_GCM_SHA384"

int agi_pqc_quic_tls_supported(void);
SSL_CTX *agi_pqc_quic_tls_context_new(int server);
int agi_pqc_quic_tls_context_configure(SSL_CTX *ctx, int server);

/* Load an explicit PEM identity chain, matching ML-DSA-65 private key, and
 * explicit PEM trust bundle. This helper alone is insufficient for QUIC:
 * transport constructors refuse contexts without full-chain CRL checking. */
int agi_pqc_quic_tls_load_identity(SSL_CTX *ctx, const char *chain_file,
                                   const char *private_key_file,
                                   const char *trust_bundle_file);
/* Strict trust mode: load an explicit PEM CRL and require revocation
 * checking for every certificate in the verified chain. CRLs must cover all
 * issuers in the chain; absent/stale/invalid CRLs cause verification failure.
 * For trust-root
 * rotation, build a new fully configured SSL_CTX/listener generation, route
 * new sessions to it, then drain and close the old generation. */
int agi_pqc_quic_tls_load_identity_with_crl(
    SSL_CTX *ctx, const char *chain_file, const char *private_key_file,
    const char *trust_bundle_file, const char *crl_file);
int agi_pqc_quic_tls_set_crl_policy(SSL_CTX *ctx,
                                     const char *crl_file);
/* True only when full-chain CRL flags are enabled and at least one loaded\n * CRL is currently within its lastUpdate/nextUpdate validity window. */\nint agi_pqc_quic_tls_has_crl_policy(const SSL_CTX *ctx);

/* Configure mandatory AGI ALPN and DNS-SAN peer-name verification on clients. */
int agi_pqc_quic_tls_set_client_alpn(SSL *ssl);
int agi_pqc_quic_tls_set_peer_name(SSL *ssl, const char *peer_name);

/* Call only after the QUIC/TLS handshake has completed. This verifies the
 * actual negotiated group, cipher, ALPN, peer certificate key type, peer
 * CertificateVerify signature, and certificate-chain verification result. */
int agi_pqc_quic_tls_verify_peer(SSL *ssl);

#ifdef __cplusplus
}
#endif
#endif
