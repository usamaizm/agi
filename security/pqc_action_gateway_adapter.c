#include "pqc_action_gateway_adapter.h"

#include <openssl/evp.h>

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

static int valid_text(const char *value, size_t capacity) {
    size_t length;
    if (!value || !value[0]) return 0;
    length = strlen(value);
    return length < capacity;
}

static int message_fingerprint(const AgiWireMessage *message,
                               char output[IDEMPOTENCY_FINGERPRINT]) {
    unsigned char encoded[AGI_WIRE_MAX_DATAGRAM];
    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned int digest_size = 0;
    size_t encoded_size = 0;
    size_t i;
    int ok = 0;
    if (agi_wire_encode(message, encoded, sizeof(encoded),
                        &encoded_size) != AGI_OK ||
        EVP_Digest(encoded, encoded_size, digest, &digest_size,
                   EVP_sha256(), NULL) != 1 ||
        digest_size != 32u)
        goto done;
    for (i = 0; i < digest_size; ++i) {
        if (snprintf(output + i * 2, 3, "%02x", digest[i]) != 2)
            goto done;
    }
    output[64] = '\0';
    ok = 1;
done:
    OPENSSL_cleanse(encoded, sizeof(encoded));
    OPENSSL_cleanse(digest, sizeof(digest));
    return ok;
}

static int tenant_scoped_key(const AgiPqcPeerIdentity *peer,
                             const AgiWireMessage *message,
                             char output[80]) {
    char scope[AGI_PQC_IDENTITY_ID_SIZE * 3 + 32];
    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned int digest_size = 0;
    size_t i;
    int scope_length;
    int ok = 0;
    if (!peer || !message) return 0;
    scope_length = snprintf(scope, sizeof(scope), "%s|%s|%s|%" PRIu64,
                            peer->tenant_id, peer->node_id,
                            message->source, message->sequence);
    if (scope_length < 0 || (size_t)scope_length >= sizeof(scope))
        return 0;
    if (EVP_Digest(scope, (size_t)scope_length, digest, &digest_size,
                   EVP_sha256(), NULL) != 1 ||
        digest_size != 32u)
        goto done;
    if (snprintf(output, 5, "pqc:") != 4)
        goto done;
    for (i = 0; i < digest_size; ++i) {
        if (snprintf(output + 4 + i * 2, 3, "%02x", digest[i]) != 2)
            goto done;
    }
    output[68] = '\0';
    ok = 1;
done:
    OPENSSL_cleanse(scope, sizeof(scope));
    OPENSSL_cleanse(digest, sizeof(digest));
    return ok;
}

bool agi_pqc_action_gateway_execute(
    SSL *authenticated_connection,
    ActionGateway *gateway,
    const AgiWireMessage *message,
    const AgiPqcActionGatewayPolicy *policy,
    PermissionAction permission,
    const char *action,
    const char *resource,
    uint32_t approval_id,
    double rate_cost,
    ActionGatewayExecuteFn execute,
    void *context,
    char *result,
    size_t result_size) {
    AgiPqcPeerIdentity peer;
    ActionGatewayRequest request;
    char idempotency_key[80];
    char fingerprint[IDEMPOTENCY_FINGERPRINT];
    int key_length;

    if (!authenticated_connection || !gateway || !message || !policy ||
        !policy->local_endpoint_ids || policy->local_endpoint_count == 0 ||
        policy->local_endpoint_count > AGI_PQC_IDENTITY_MAX_ENDPOINTS ||
        !valid_text(policy->local_tenant_id, AGI_PQC_IDENTITY_ID_SIZE) ||
        !valid_text(policy->required_capability,
                    AGI_PQC_IDENTITY_ID_SIZE) ||
        !valid_text(action, ACTION_GATEWAY_TEXT) ||
        !valid_text(resource, ACTION_GATEWAY_TEXT) ||
        message->sequence == 0 ||
        !gateway->idempotency ||
        !idempotency_store_is_durable(gateway->idempotency) ||
        !agi_pqc_quic_connection_identity(authenticated_connection, &peer) ||
        !agi_pqc_identity_authorize_message_ex(
            &peer, message, policy->local_endpoint_ids,
            policy->local_endpoint_count, policy->allowed_message_types,
            policy->local_tenant_id, policy->required_capability) ||
        !message_fingerprint(message, fingerprint))
        return false;

    key_length = tenant_scoped_key(&peer, message, idempotency_key);
    if (!key_length)
        return false;

    memset(&request, 0, sizeof(request));
    request.permission = permission;
    request.requester = peer.node_id;
    request.action = action;
    request.resource = resource;
    request.idempotency_key = idempotency_key;
    request.fingerprint = fingerprint;
    request.require_durable_idempotency = true;
    request.approval_id = approval_id;
    request.rate_cost = rate_cost;
    return action_gateway_execute(gateway, &request, execute, context,
                                  result, result_size);
}
