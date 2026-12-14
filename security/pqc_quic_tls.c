#include "pqc_quic_tls.h"

#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/ssl.h>
#include <openssl/quic.h>
#include <openssl/x509.h>
#include <openssl/x509_vfy.h>
#include <openssl/objects.h>
#include <stdio.h>
#include <string.h>

static const unsigned char agi_alpn_wire[] = {
    (unsigned char)(sizeof(AGI_PQC_QUIC_ALPN) - 1),
    'a','g','i','-','i','n','t','e','r','c','o','n','n','e','c','t','/','1'
};

int agi_pqc_quic_tls_supported(void) {
#if OPENSSL_VERSION_NUMBER >= 0x30500000L
    return OSSL_QUIC_client_thread_method() != NULL && OSSL_QUIC_server_method() != NULL;
#else
    return 0;
#endif
}

static int select_agi_alpn(SSL *ssl, const unsigned char **out,
                           unsigned char *outlen, const unsigned char *in,
                           unsigned int inlen, void *arg) {
    unsigned int offset = 0;
    (void)ssl;
    (void)arg;
    while (offset < inlen) {
        unsigned int length = in[offset++];
        if (length == 0 || length > inlen - offset)
            return SSL_TLSEXT_ERR_ALERT_FATAL;
        if (length == sizeof(AGI_PQC_QUIC_ALPN) - 1 &&
            memcmp(in + offset, AGI_PQC_QUIC_ALPN, length) == 0) {
            *out = agi_alpn_wire + 1;
            *outlen = (unsigned char)length;
            return SSL_TLSEXT_ERR_OK;
        }
        offset += length;
    }
    return SSL_TLSEXT_ERR_ALERT_FATAL;
}

int agi_pqc_quic_tls_context_configure(SSL_CTX *ctx, int server) {
    int verify_mode;
    if (!ctx || (server != 0 && server != 1) || !agi_pqc_quic_tls_supported()) return 0;

    /* These singleton allow-lists intentionally make classical-only
     * negotiation impossible. Do not add compatibility fallbacks here. */
    /* QUIC's TLS integration is TLS 1.3-only by protocol; OpenSSL documents
     * min/max version controls as ignored for QUIC contexts. */
    if (SSL_CTX_set1_groups_list(ctx, AGI_PQC_QUIC_GROUP) != 1 ||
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
    if (SSL_CTX_set_num_tickets(ctx, 0) != 1) return 0;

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
    method = server ? OSSL_QUIC_server_method() : OSSL_QUIC_client_thread_method();
    ctx = SSL_CTX_new(method);
    if (!ctx) return NULL;
    if (!agi_pqc_quic_tls_context_configure(ctx, server)) {
        SSL_CTX_free(ctx);
        return NULL;
    }
    return ctx;
}

int agi_pqc_quic_tls_load_identity(SSL_CTX *ctx, const char *chain_file,
                                   const char *private_key_file,
                                   const char *trust_bundle_file) {
    X509 *certificate;
    const EVP_PKEY *public_key, *private_key;
    if (!ctx || !chain_file || !chain_file[0] ||
        !private_key_file || !private_key_file[0] ||
        !trust_bundle_file || !trust_bundle_file[0] ||
        !agi_pqc_quic_tls_supported())
        return 0;
    if (SSL_CTX_use_certificate_chain_file(ctx, chain_file) != 1 ||
        SSL_CTX_use_PrivateKey_file(ctx, private_key_file, SSL_FILETYPE_PEM) != 1 ||
        SSL_CTX_check_private_key(ctx) != 1 ||
        SSL_CTX_load_verify_locations(ctx, trust_bundle_file, NULL) != 1)
        return 0;
    certificate = SSL_CTX_get0_certificate(ctx);
    private_key = SSL_CTX_get0_privatekey(ctx);
    if (!certificate || !private_key) return 0;
    public_key = X509_get0_pubkey(certificate);
    return public_key &&
           EVP_PKEY_is_a(public_key, "ML-DSA-65") == 1 &&
           EVP_PKEY_is_a(private_key, "ML-DSA-65") == 1;
}

int agi_pqc_quic_tls_set_crl_policy(SSL_CTX *ctx,
                                     const char *crl_file) {
    X509_STORE *store;
    if (!ctx || !crl_file || !crl_file[0]) return 0;
    store = SSL_CTX_get_cert_store(ctx);
    if (!store || X509_STORE_load_file(store, crl_file) != 1 ||
        X509_STORE_set_flags(store,
            X509_V_FLAG_CRL_CHECK | X509_V_FLAG_CRL_CHECK_ALL) != 1)
        return 0;
    return 1;
}

int agi_pqc_quic_tls_has_crl_policy(const SSL_CTX *ctx) {
    X509_STORE *store;
    X509_VERIFY_PARAM *parameters;
    STACK_OF(X509_OBJECT) *objects;
    unsigned long flags;
    int index, crl_count = 0;
    if (!ctx) return 0;
    store = SSL_CTX_get_cert_store((SSL_CTX *)ctx);
    parameters = store ? X509_STORE_get0_param(store) : NULL;
    if (!parameters) return 0;
    flags = X509_VERIFY_PARAM_get_flags(parameters);
    if ((flags & (X509_V_FLAG_CRL_CHECK | X509_V_FLAG_CRL_CHECK_ALL)) !=
        (X509_V_FLAG_CRL_CHECK | X509_V_FLAG_CRL_CHECK_ALL))
        return 0;

    /* Refuse to publish a QUIC listener/client from a context whose loaded
     * CRLs are already expired or not-yet-valid. OpenSSL also checks CRL
     * validity during each certificate verification; this is an early
     * configuration gate, not a substitute for periodic refresh. */
    objects = X509_STORE_get0_objects(store);
    if (!objects) return 0;
    for (index = 0; index < sk_X509_OBJECT_num(objects); ++index) {
        X509_OBJECT *object = sk_X509_OBJECT_value(objects, index);
        const X509_CRL *crl;
        const ASN1_TIME *last_update, *next_update;
        int last_cmp, next_cmp;
        if (!object || X509_OBJECT_get_type(object) != X509_LU_CRL)
            continue;
        crl = X509_OBJECT_get0_X509_CRL(object);
        if (!crl) return 0;
        last_update = X509_CRL_get0_lastUpdate(crl);
        next_update = X509_CRL_get0_nextUpdate(crl);
        if (!last_update || !next_update) return 0;
        last_cmp = X509_cmp_current_time(last_update);
        next_cmp = X509_cmp_current_time(next_update);
        /* OpenSSL returns zero when an ASN.1 time cannot be compared.
         * Treat malformed/unparseable validity bounds as invalid, too. */
        if (last_cmp == 0 || next_cmp == 0 || last_cmp > 0 || next_cmp < 0)
            return 0;
        ++crl_count;
    }
    return crl_count > 0;
}

int agi_pqc_quic_tls_load_identity_with_crl(
    SSL_CTX *ctx, const char *chain_file, const char *private_key_file,
    const char *trust_bundle_file, const char *crl_file) {
    if (!ctx ||
        !agi_pqc_quic_tls_load_identity(ctx, chain_file, private_key_file,
                                        trust_bundle_file) ||
        !agi_pqc_quic_tls_set_crl_policy(ctx, crl_file))
        return 0;
    return 1;
}

int agi_pqc_quic_tls_set_client_alpn(SSL *ssl) {
    if (!ssl || !agi_pqc_quic_tls_supported()) return 0;
    return SSL_set_alpn_protos(ssl, agi_alpn_wire,
                               (unsigned int)sizeof(agi_alpn_wire)) == 0;
}

int agi_pqc_quic_tls_set_peer_name(SSL *ssl, const char *peer_name) {
    if (!ssl || !peer_name || !peer_name[0] ||
        !agi_pqc_quic_tls_supported())
        return 0;
    return SSL_set_tlsext_host_name(ssl, peer_name) == 1 &&
           SSL_set1_host(ssl, peer_name) == 1;
}

static int is_mldsa65_certificate(const X509 *certificate) {
    const EVP_PKEY *public_key;
    const ASN1_BIT_STRING *signature = NULL;
    const X509_ALGOR *algorithm = NULL;
    const ASN1_OBJECT *algorithm_oid = NULL;
    char oid[80];
    if (!certificate) return 0;
    public_key = X509_get0_pubkey(certificate);
    X509_get0_signature(&signature, &algorithm, certificate);
    if (!public_key || !algorithm ||
        EVP_PKEY_is_a(public_key, "ML-DSA-65") != 1)
        return 0;
    X509_ALGOR_get0(&algorithm_oid, NULL, NULL, algorithm);
    if (!algorithm_oid || OBJ_obj2txt(oid, sizeof(oid), algorithm_oid, 1) <= 0)
        return 0;
    return strcmp(oid, "2.16.840.1.101.3.4.3.18") == 0;
}

int agi_pqc_quic_tls_verify_peer(SSL *ssl) {
    X509 *peer = NULL;
    STACK_OF(X509) *verified_chain = NULL;
    int chain_index;
    const SSL_CIPHER *cipher;
    const char *group, *signature, *version;
    const unsigned char *alpn = NULL;
    unsigned int alpn_len = 0;
    int ok = 0;

    if (!ssl || !agi_pqc_quic_tls_supported() || !SSL_is_init_finished(ssl))
        return 0;

    version = SSL_get_version(ssl);
    group = SSL_get0_group_name(ssl);
    if (SSL_get0_peer_signature_name(ssl, &signature) != 1) goto done;
    cipher = SSL_get_current_cipher(ssl);
    SSL_get0_alpn_selected(ssl, &alpn, &alpn_len);

    if (!version || strcmp(version, "QUICv1") != 0 ||
        !group || strcmp(group, AGI_PQC_QUIC_GROUP) != 0 ||
        !signature || OPENSSL_strcasecmp(signature, AGI_PQC_QUIC_SIGNATURE) != 0 ||
        !cipher || strcmp(SSL_CIPHER_get_name(cipher), AGI_PQC_QUIC_CIPHER) != 0 ||
        !alpn || alpn_len != sizeof(AGI_PQC_QUIC_ALPN) - 1 ||
        memcmp(alpn, AGI_PQC_QUIC_ALPN, alpn_len) != 0 ||
        SSL_get_verify_result(ssl) != X509_V_OK) {
        fprintf(stderr, "PQC verify profile: version=%s group=%s signature=%s cipher=%s alpn_len=%u verify=%ld\\n",
                version ? version : "(null)", group ? group : "(null)",
                signature ? signature : "(null)",
                cipher ? SSL_CIPHER_get_name(cipher) : "(null)",
                alpn_len, SSL_get_verify_result(ssl));
        goto done;
    }

    peer = SSL_get1_peer_certificate(ssl);
    if (!peer) goto done;
    if (!is_mldsa65_certificate(peer)) {
        fprintf(stderr, "PQC verify: peer leaf is not ML-DSA-65\\n");
        goto done;
    }
    verified_chain = SSL_get0_verified_chain(ssl);
    if (!verified_chain || sk_X509_num(verified_chain) < 1) {
        fprintf(stderr, "PQC verify: verified chain unavailable\\n");
        goto done;
    }
    for (chain_index = 0; chain_index < sk_X509_num(verified_chain); ++chain_index) {
        if (!is_mldsa65_certificate(sk_X509_value(verified_chain, chain_index))) {
            fprintf(stderr, "PQC verify: chain element %d is not ML-DSA-65\\n", chain_index);
            goto done;
        }
    }
    ok = 1;

done:
    X509_free(peer);
    return ok;
}
