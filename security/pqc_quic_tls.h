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

/* Configure the mandatory AGI ALPN identifier on a client connection. */
int agi_pqc_quic_tls_set_client_alpn(SSL *ssl);

/* Call only after the QUIC/TLS handshake has completed. This verifies the
 * actual negotiated group, cipher, ALPN, peer certificate key type, peer
 * CertificateVerify signature, and certificate-chain verification result. */
int agi_pqc_quic_tls_verify_peer(SSL *ssl);

#ifdef __cplusplus
}
#endif
#endif
