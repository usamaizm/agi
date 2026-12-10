#include "pqc_quic_tls.h"

#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/ssl.h>
#include <openssl/quic.h>
#include <openssl/x509.h>
#include <string.h>

static const unsigned char agi_alpn_wire[] = {
    (unsigned char)(sizeof(AGI_PQC_QUIC_ALPN) - 1),
    'a','g','i','-','i','n','t','e','r','c','o','n','n','e','c','t','/','1'
};

int agi_pqc_quic_tls_supported(void) {
#if OPENSSL_VERSION_NUMBER >= 0x30500000L
    return OSSL_QUIC_client_method() != NULL && OSSL_QUIC_server_method() != NULL;
#else
    return 0;
#endif
}

static int select_agi_alpn(SSL *ssl, const unsigned char **out,
                           unsigned char *outlen, const unsigned char *in,
                           unsigned int inlen, void *arg) {
    unsigned char *selected = NULL;
    unsigned char selected_len = 0;
    int result;
    (void)ssl;
    (void)arg;
    result = SSL_select_next_proto(&selected, &selected_len,
                                  agi_alpn_wire, sizeof(agi_alpn_wire),
                                  in, inlen);
    if (result != OPENSSL_NPN_NEGOTIATED) return SSL_TLSEXT_ERR_ALERT_FATAL;
    *out = selected;
    *outlen = selected_len;
    return SSL_TLSEXT_ERR_OK;
}

int agi_pqc_quic_tls_context_configure(SSL_CTX *ctx, int server) {
    int verify_mode;
    if (!ctx || !agi_pqc_quic_tls_supported()) return 0;

    /* These singleton allow-lists intentionally make classical-only
     * negotiation impossible. Do not add compatibility fallbacks here. */
    if (SSL_CTX_set_min_proto_version(ctx, TLS1_3_VERSION) != 1 ||
        SSL_CTX_set_max_proto_version(ctx, TLS1_3_VERSION) != 1 ||
        SSL_CTX_set1_groups_list(ctx, AGI_PQC_QUIC_GROUP) != 1 ||
        SSL_CTX_set1_sigalgs_list(ctx, AGI_PQC_QUIC_SIGNATURE) != 1 ||
        SSL_CTX_set1_client_sigalgs_list(ctx, AGI_PQC_QUIC_SIGNATURE) != 1 ||
        SSL_CTX_set_ciphersuites(ctx, AGI_PQC_QUIC_CIPHER) != 1 ||
        SSL_CTX_set_max_early_data(ctx, 0) != 1)
        return 0;

    /* Disable session resumption until AGI has a reviewed ticket/key lifecycle.
     * QUIC TLS 1.3 does not support 0-RTT in OpenSSL's current QUIC API, and
     * this additionally prevents PSK-only handshakes bypassing fresh KEX. */
    SSL_CTX_set_options(ctx, SSL_OP_NO_TICKET);
    SSL_CTX_set_session_cache_mode(ctx, SSL_SESS_CACHE_OFF);

    verify_mode = SSL_VERIFY_PEER;
    if (server) verify_mode |= SSL_VERIFY_FAIL_IF_NO_PEER_CERT;
    SSL_CTX_set_verify(ctx, verify_mode, NULL);
    SSL_CTX_set_verify_depth(ctx, 8);

    if (server)
        SSL_CTX_set_alpn_select_cb(ctx, select_agi_alpn, NULL);

    return 1;
}

SSL_CTX *agi_pqc_quic_tls_context_new(int server) {
    SSL_CTX *ctx;
    const SSL_METHOD *method;
    if (!agi_pqc_quic_tls_supported()) return NULL;
    method = server ? OSSL_QUIC_server_method() : OSSL_QUIC_client_method();
    ctx = SSL_CTX_new(method);
    if (!ctx) return NULL;
    if (!agi_pqc_quic_tls_context_configure(ctx, server)) {
        SSL_CTX_free(ctx);
        return NULL;
    }
    return ctx;
}

int agi_pqc_quic_tls_set_client_alpn(SSL *ssl) {
    if (!ssl || !agi_pqc_quic_tls_supported()) return 0;
    return SSL_set_alpn_protos(ssl, agi_alpn_wire,
                               (unsigned int)sizeof(agi_alpn_wire)) == 0;
}

int agi_pqc_quic_tls_verify_peer(SSL *ssl) {
    X509 *peer = NULL;
    EVP_PKEY *key = NULL;
    const SSL_CIPHER *cipher;
    const char *group, *signature, *version;
    const unsigned char *alpn = NULL;
    unsigned int alpn_len = 0;
    int ok = 0;

    if (!ssl || !agi_pqc_quic_tls_supported() || !SSL_is_init_finished(ssl))
        return 0;

    version = SSL_get_version(ssl);
    group = SSL_get0_group_name(ssl);
    signature = SSL_get0_peer_signature_name(ssl);
    cipher = SSL_get_current_cipher(ssl);
    SSL_get0_alpn_selected(ssl, &alpn, &alpn_len);

    if (!version || strcmp(version, "TLSv1.3") != 0 ||
        !group || strcmp(group, AGI_PQC_QUIC_GROUP) != 0 ||
        !signature || OPENSSL_strcasecmp(signature, AGI_PQC_QUIC_SIGNATURE) != 0 ||
        !cipher || strcmp(SSL_CIPHER_get_name(cipher), AGI_PQC_QUIC_CIPHER) != 0 ||
        !alpn || alpn_len != sizeof(AGI_PQC_QUIC_ALPN) - 1 ||
        memcmp(alpn, AGI_PQC_QUIC_ALPN, alpn_len) != 0 ||
        SSL_get_verify_result(ssl) != X509_V_OK)
        goto done;

    peer = SSL_get1_peer_certificate(ssl);
    if (!peer) goto done;
    key = X509_get_pubkey(peer);
    if (!key || EVP_PKEY_is_a(key, "ML-DSA-65") != 1) goto done;
    ok = 1;

done:
    EVP_PKEY_free(key);
    X509_free(peer);
    return ok;
}
