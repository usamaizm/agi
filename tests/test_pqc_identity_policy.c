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

static X509 *load_certificate(const char *path) {
    FILE *file = fopen(path, "r");
    X509 *certificate;
    assert(file != NULL);
    certificate = PEM_read_X509(file, NULL, NULL, NULL);
    fclose(file);
    assert(certificate != NULL);
    return certificate;
}

int main(int argc, char **argv) {
    X509 *client_certificate, *server_certificate, *classical_certificate = NULL;
    AgiPqcPeerIdentity client_identity, server_identity, rejected_identity;

    assert(argc == 4);
    client_certificate = load_certificate(argv[1]);
    server_certificate = load_certificate(argv[2]);
    classical_certificate = load_certificate(argv[3]);

    assert(agi_pqc_identity_from_certificate(client_certificate,
                                             &client_identity) == 1);
    assert(strcmp(client_identity.node_id, "node.client") == 0);
    assert(strcmp(client_identity.tenant_id, "tenant.alpha") == 0);
    assert(client_identity.capability_count == 2);
    assert(strcmp(client_identity.capability_ids[0], "message.invoke") == 0);
    assert(strcmp(client_identity.capability_ids[1], "memory.read") == 0);
    assert(client_identity.endpoint_count == 2);
    assert(strcmp(client_identity.endpoint_ids[0], "node.client.memory") == 0);
    assert(strcmp(client_identity.endpoint_ids[1], "node.client.reasoning") == 0);

    assert(authorize(&client_identity, "node.client.memory", "node.server.core",
                     MSG_REQUEST) == 1);
    assert(authorize(&client_identity, "node.client.reasoning", "node.server.core",
                     MSG_RESPONSE) == 1);
    {
        AgiWireMessage message;
        const char *targets[] = { "node.server.core" };
        memset(&message, 0, sizeof(message));
        strcpy(message.source, "node.client.memory");
        strcpy(message.target, "node.server.core");
        message.message_type = MSG_REQUEST;
        assert(agi_pqc_identity_authorize_message_ex(
            &client_identity, &message, targets, 1,
            AGI_PQC_MESSAGE_TYPE_BIT(MSG_REQUEST),
            "tenant.alpha", "message.invoke") == 1);
        assert(agi_pqc_identity_authorize_message_ex(
            &client_identity, &message, targets, 1,
            AGI_PQC_MESSAGE_TYPE_BIT(MSG_REQUEST),
            "tenant.beta", "message.invoke") == 0);
        assert(agi_pqc_identity_authorize_message_ex(
            &client_identity, &message, targets, 1,
            AGI_PQC_MESSAGE_TYPE_BIT(MSG_REQUEST),
            "tenant.alpha", "admin.shutdown") == 0);
    }
    assert(authorize(&client_identity, "node.client.injected", "node.server.core",
                     MSG_REQUEST) == 0);
    assert(authorize(&client_identity, "node.client.memory", "node.server.admin",
                     MSG_REQUEST) == 0);
    assert(authorize(&client_identity, "node.client.memory", "node.server.core",
                     MSG_SHUTDOWN) == 0);

    assert(agi_pqc_identity_from_certificate(server_certificate,
                                             &server_identity) == 1);
    assert(strcmp(server_identity.node_id, "node.server") == 0);
    assert(server_identity.endpoint_count == 1);
    assert(strcmp(server_identity.endpoint_ids[0], "node.server.core") == 0);
    assert(strcmp(server_identity.tenant_id, "tenant.alpha") == 0);
    assert(server_identity.capability_count == 1);
    assert(strcmp(server_identity.capability_ids[0], "message.reply") == 0);

    assert(agi_pqc_identity_from_certificate(classical_certificate,
                                             &rejected_identity) == 0);

    X509_free(client_certificate);
    X509_free(server_certificate);
    X509_free(classical_certificate);
    puts("test_pqc_identity_policy: ML-DSA SAN identity, endpoint, and message policy OK");
    return 0;
}
