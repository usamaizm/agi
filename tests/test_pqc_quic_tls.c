#include "pqc_quic_tls.h"

#include <assert.h>
#include <openssl/ssl.h>
#include <stdio.h>

int main(void) {
    SSL_CTX *client, *server;
    assert(agi_pqc_quic_tls_supported());
    client = agi_pqc_quic_tls_context_new(0);
    server = agi_pqc_quic_tls_context_new(1);
    assert(client != NULL);
    assert(server != NULL);
    assert(SSL_CTX_get_min_proto_version(client) == TLS1_3_VERSION);
    assert(SSL_CTX_get_max_proto_version(client) == TLS1_3_VERSION);
    assert((SSL_CTX_get_verify_mode(client) & SSL_VERIFY_PEER) != 0);
    assert((SSL_CTX_get_verify_mode(server) &
            (SSL_VERIFY_PEER | SSL_VERIFY_FAIL_IF_NO_PEER_CERT)) ==
           (SSL_VERIFY_PEER | SSL_VERIFY_FAIL_IF_NO_PEER_CERT));
    assert(SSL_CTX_get_session_cache_mode(client) == SSL_SESS_CACHE_OFF);
    assert(SSL_CTX_get_session_cache_mode(server) == SSL_SESS_CACHE_OFF);
    assert(agi_pqc_quic_tls_verify_peer(NULL) == 0);
    SSL_CTX_free(client);
    SSL_CTX_free(server);
    puts("test_pqc_quic_tls: policy contexts OK");
    return 0;
}
