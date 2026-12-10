#include "pqc_identity_policy.h"

#include <openssl/pem.h>

#include <assert.h>
#include <stdio.h>
#include <string.h>

static int authorize(const AgiPqcPeerIdentity *identity,
                     const char *source, const char *target,
                     MessageType type) {
    AgiWireMessage message;
    const char *local_endpoints[] = { "node.server.core" };
    memset(&message, 0, sizeof(message));
    strcpy(message.source, source);
    strcpy(message.target, target);
    message.message_type = type;
    return agi_pqc_identity_authorize_message(
        identity, &message, local_endpoints, 1,
        AGI_PQC_MESSAGE_TYPE_BIT(MSG_REQUEST) |
        AGI_PQC_MESSAGE_TYPE_BIT(MSG_RESPONSE));
}

int main(int argc, char **argv) {
    FILE *file;
    X509 *certificate;
    AgiPqcPeerIdentity identity;

    assert(argc == 2);
    file = fopen(argv[1], "r");
    assert(file != NULL);
    certificate = PEM_read_X509(file, NULL, NULL, NULL);
    fclose(file);
    assert(certificate != NULL);

    assert(agi_pqc_identity_from_certificate(certificate, &identity) == 1);
    assert(strcmp(identity.node_id, "node.client") == 0);
    assert(identity.endpoint_count == 2);
    assert(strcmp(identity.endpoint_ids[0], "node.client.memory") == 0);
    assert(strcmp(identity.endpoint_ids[1], "node.client.reasoning") == 0);

    assert(authorize(&identity, "node.client.memory", "node.server.core",
                     MSG_REQUEST) == 1);
    assert(authorize(&identity, "node.client.reasoning", "node.server.core",
                     MSG_RESPONSE) == 1);
    assert(authorize(&identity, "node.client.injected", "node.server.core",
                     MSG_REQUEST) == 0);
    assert(authorize(&identity, "node.client.memory", "node.server.admin",
                     MSG_REQUEST) == 0);
    assert(authorize(&identity, "node.client.memory", "node.server.core",
                     MSG_SHUTDOWN) == 0);

    X509_free(certificate);
    puts("test_pqc_identity_policy: certificate-bound source, local target, and message policy OK");
    return 0;
}
