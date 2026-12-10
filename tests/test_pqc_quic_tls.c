#include "pqc_quic_tls.h"

#include <assert.h>
#include <openssl/ssl.h>
#include <stdio.h>

int main(int argc, char **argv) {
    SSL_CTX *client, *server, *classical, *revocation;
    SSL *client_ssl;
    assert(agi_pqc_quic_tls_supported());
    client = agi_pqc_quic_tls_context_new(0);
    server = agi_pqc_quic_tls_context_new(1);
    assert(client != NULL);
    assert(server != NULL);
    assert((SSL_CTX_get_verify_mode(client) & SSL_VERIFY_PEER) != 0);
    assert((SSL_CTX_get_verify_mode(server) &
            (SSL_VERIFY_PEER | SSL_VERIFY_FAIL_IF_NO_PEER_CERT)) ==
           (SSL_VERIFY_PEER | SSL_VERIFY_FAIL_IF_NO_PEER_CERT));
    assert(SSL_CTX_get_session_cache_mode(client) == SSL_SESS_CACHE_OFF);
    assert(SSL_CTX_get_session_cache_mode(server) == SSL_SESS_CACHE_OFF);
    assert(agi_pqc_quic_tls_verify_peer(NULL) == 0);

    if (argc == 9) {
        revocation = agi_pqc_quic_tls_context_new(0);
        assert(revocation != NULL);
            assert(agi_pqc_quic_tls_load_identity_with_crl(
            revocation, argv[1], argv[2], argv[3], argv[7]) == 1);
        assert(agi_pqc_quic_tls_has_crl_policy(revocation) == 1); /* loaded CRL is currently valid */
        assert(agi_pqc_quic_tls_load_identity_with_crl(
            revocation, argv[1], argv[2], argv[3],
            "/nonexistent/agi-test.crl") == 0);
        assert(agi_pqc_quic_tls_load_identity_with_crl(
            revocation, argv[1], argv[2], argv[3], argv[8]) == 1);
        assert(agi_pqc_quic_tls_has_crl_policy(revocation) == 0);
        SSL_CTX_free(revocation);
    }

    if (argc == 7 || argc == 8 || argc == 9) {
        assert(agi_pqc_quic_tls_load_identity(client, argv[1], argv[2],
                                               argv[3]) == 1);
        assert(agi_pqc_quic_tls_has_crl_policy(client) == 0);
        client_ssl = SSL_new(client);
        assert(client_ssl != NULL);
        assert(agi_pqc_quic_tls_set_client_alpn(client_ssl) == 1);
        assert(agi_pqc_quic_tls_set_peer_name(client_ssl, "agi-test") == 1);
        SSL_free(client_ssl);

        classical = agi_pqc_quic_tls_context_new(0);
        assert(classical != NULL);
        assert(agi_pqc_quic_tls_load_identity(classical, argv[4], argv[5],
                                               argv[6]) == 0);
        SSL_CTX_free(classical);
    } else {
        assert(argc == 1);
    }

    SSL_CTX_free(client);
    SSL_CTX_free(server);
    puts("test_pqc_quic_tls: strict policy and identity checks OK");
    return 0;
}
