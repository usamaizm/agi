#include "pqc_identity_policy.h"

#include <openssl/evp.h>
#include <openssl/x509v3.h>
#include <string.h>

#define AGI_NODE_URI_PREFIX "spiffe://agi/node/"
#define AGI_ENDPOINT_URI_PREFIX "spiffe://agi/endpoint/"
#define AGI_TENANT_URI_PREFIX "spiffe://agi/tenant/"
#define AGI_CAPABILITY_URI_PREFIX "spiffe://agi/capability/"

static int valid_id(const unsigned char *value, size_t length) {
    size_t i;
    if (!value || length == 0 || length >= AGI_PQC_IDENTITY_ID_SIZE)
        return 0;
    if (value[0] == '.' || value[length - 1] == '.')
        return 0;
    for (i = 0; i < length; ++i) {
        unsigned char c = value[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-'))
            return 0;
    }
    return 1;
}

static int copy_id(char output[AGI_PQC_IDENTITY_ID_SIZE],
                   const unsigned char *value, size_t length) {
    if (!valid_id(value, length)) return 0;
    memcpy(output, value, length);
    output[length] = '\0';
    return 1;
}

static int contains_endpoint(const AgiPqcPeerIdentity *identity,
                             const char *endpoint) {
    size_t i;
    for (i = 0; i < identity->endpoint_count; ++i) {
        if (strcmp(identity->endpoint_ids[i], endpoint) == 0)
            return 1;
    }
    return 0;
}

static int contains_local_endpoint(const char *const *endpoints,
                                   size_t count, const char *endpoint) {
    size_t i;
    for (i = 0; i < count; ++i) {
        if (endpoints[i] &&
            valid_id((const unsigned char *)endpoints[i], strlen(endpoints[i])) &&
            strcmp(endpoints[i], endpoint) == 0)
            return 1;
    }
    return 0;
}

int agi_pqc_identity_from_certificate(X509 *certificate,
                                      AgiPqcPeerIdentity *identity) {
    GENERAL_NAMES *names = NULL;
    int critical = -1;
    int count, i, node_count = 0, tenant_count = 0, ok = 0;
    const EVP_PKEY *public_key;

    if (!certificate || !identity) return 0;
    memset(identity, 0, sizeof(*identity));
    public_key = X509_get0_pubkey(certificate);
    if (!public_key || EVP_PKEY_is_a(public_key, "ML-DSA-65") != 1)
        return 0;
    names = X509_get_ext_d2i(certificate, NID_subject_alt_name,
                             &critical, NULL);
    if (!names || critical == -2) goto done;
    count = sk_GENERAL_NAME_num(names);
    if (count <= 0) goto done;

    for (i = 0; i < count; ++i) {
        const GENERAL_NAME *name = sk_GENERAL_NAME_value(names, i);
        const ASN1_IA5STRING *uri;
        const unsigned char *data;
        int signed_length;
        size_t length, prefix_length;

        if (!name || name->type != GEN_URI) continue;
        uri = name->d.uniformResourceIdentifier;
        if (!uri) goto done;
        data = ASN1_STRING_get0_data(uri);
        signed_length = ASN1_STRING_length(uri);
        if (!data || signed_length <= 0) goto done;
        length = (size_t)signed_length;
        if (memchr(data, '\0', length) != NULL) goto done;

        if (length >= sizeof(AGI_NODE_URI_PREFIX) - 1 &&
            memcmp(data, AGI_NODE_URI_PREFIX,
                   sizeof(AGI_NODE_URI_PREFIX) - 1) == 0) {
            prefix_length = sizeof(AGI_NODE_URI_PREFIX) - 1;
            if (++node_count != 1 ||
                !copy_id(identity->node_id, data + prefix_length,
                         length - prefix_length))
                goto done;
        } else if (length >= sizeof(AGI_ENDPOINT_URI_PREFIX) - 1 &&
                   memcmp(data, AGI_ENDPOINT_URI_PREFIX,
                          sizeof(AGI_ENDPOINT_URI_PREFIX) - 1) == 0) {
            size_t endpoint_index = identity->endpoint_count;
            char candidate[AGI_PQC_IDENTITY_ID_SIZE];
            size_t j;
            if (endpoint_index >= AGI_PQC_IDENTITY_MAX_ENDPOINTS ||
                !copy_id(candidate,
                         data + sizeof(AGI_ENDPOINT_URI_PREFIX) - 1,
                         length - (sizeof(AGI_ENDPOINT_URI_PREFIX) - 1)))
                goto done;
            for (j = 0; j < endpoint_index; ++j) {
                if (strcmp(identity->endpoint_ids[j], candidate) == 0)
                    goto done;
            }
            memcpy(identity->endpoint_ids[endpoint_index], candidate,
                   sizeof(candidate));
            ++identity->endpoint_count;
        } else if (length >= sizeof(AGI_TENANT_URI_PREFIX) - 1 &&
                   memcmp(data, AGI_TENANT_URI_PREFIX,
                          sizeof(AGI_TENANT_URI_PREFIX) - 1) == 0) {
            if (++tenant_count != 1 ||
                !copy_id(identity->tenant_id,
                         data + sizeof(AGI_TENANT_URI_PREFIX) - 1,
                         length - (sizeof(AGI_TENANT_URI_PREFIX) - 1)))
                goto done;
        } else if (length >= sizeof(AGI_CAPABILITY_URI_PREFIX) - 1 &&
                   memcmp(data, AGI_CAPABILITY_URI_PREFIX,
                          sizeof(AGI_CAPABILITY_URI_PREFIX) - 1) == 0) {
            size_t index = identity->capability_count;
            char candidate[AGI_PQC_IDENTITY_ID_SIZE];
            size_t j;
            if (index >= AGI_PQC_IDENTITY_MAX_CAPABILITIES ||
                !copy_id(candidate,
                         data + sizeof(AGI_CAPABILITY_URI_PREFIX) - 1,
                         length - (sizeof(AGI_CAPABILITY_URI_PREFIX) - 1)))
                goto done;
            for (j = 0; j < index; ++j) {
                if (strcmp(identity->capability_ids[j], candidate) == 0)
                    goto done;
            }
            memcpy(identity->capability_ids[index], candidate,
                   sizeof(candidate));
            ++identity->capability_count;
        } else if (length >= sizeof("spiffe://agi/") - 1 &&
                   memcmp(data, "spiffe://agi/",
                          sizeof("spiffe://agi/") - 1) == 0) {
            goto done;
        }
    }
    if (node_count != 1 || tenant_count != 1 ||
        identity->endpoint_count == 0 || identity->capability_count == 0)
        goto done;
    ok = 1;

done:
    GENERAL_NAMES_free(names);
    if (!ok) memset(identity, 0, sizeof(*identity));
    return ok;
}

int agi_pqc_identity_authorize_message(
    const AgiPqcPeerIdentity *peer,
    const AgiWireMessage *message,
    const char *const *local_endpoint_ids,
    size_t local_endpoint_count,
    uint32_t allowed_message_types) {
    size_t source_length, target_length;
    unsigned type;

    if (!peer || !message || !local_endpoint_ids ||
        local_endpoint_count == 0 || peer->endpoint_count == 0 ||
        peer->endpoint_count > AGI_PQC_IDENTITY_MAX_ENDPOINTS ||
        !memchr(peer->node_id, '\0', sizeof(peer->node_id)) ||
        !valid_id((const unsigned char *)peer->node_id,
                  strlen(peer->node_id)))
        return 0;
    if (!memchr(message->source, '\0', sizeof(message->source)) ||
        !memchr(message->target, '\0', sizeof(message->target)))
        return 0;
    source_length = strlen(message->source);
    target_length = strlen(message->target);
    if (!valid_id((const unsigned char *)message->source, source_length) ||
        !valid_id((const unsigned char *)message->target, target_length))
        return 0;
    type = (unsigned)message->message_type;
    if (type == 0 || type >= 32 ||
        (allowed_message_types & AGI_PQC_MESSAGE_TYPE_BIT(type)) == 0)
        return 0;
    if (!contains_endpoint(peer, message->source))
        return 0;
    if (!contains_local_endpoint(local_endpoint_ids, local_endpoint_count,
                                 message->target))
        return 0;
    return 1;
}

static int contains_capability(const AgiPqcPeerIdentity *peer,
                               const char *capability) {
    size_t i;
    for (i = 0; i < peer->capability_count; ++i) {
        if (strcmp(peer->capability_ids[i], capability) == 0)
            return 1;
    }
    return 0;
}

int agi_pqc_identity_authorize_message_ex(
    const AgiPqcPeerIdentity *peer,
    const AgiWireMessage *message,
    const char *const *local_endpoint_ids,
    size_t local_endpoint_count,
    uint32_t allowed_message_types,
    const char *local_tenant_id,
    const char *required_capability) {
    size_t i;
    if (!peer || !message || !local_tenant_id || !required_capability ||
        !memchr(peer->tenant_id, '\\0', sizeof(peer->tenant_id)) ||
        !valid_id((const unsigned char *)peer->tenant_id,
                  strlen(peer->tenant_id)) ||
        !valid_id((const unsigned char *)local_tenant_id,
                  strlen(local_tenant_id)) ||
        !valid_id((const unsigned char *)required_capability,
                  strlen(required_capability)) ||
        peer->capability_count == 0 ||
        peer->capability_count > AGI_PQC_IDENTITY_MAX_CAPABILITIES ||
        strcmp(peer->tenant_id, local_tenant_id) != 0)
        return 0;
    for (i = 0; i < peer->capability_count; ++i) {
        if (!memchr(peer->capability_ids[i], '\\0',
                    sizeof(peer->capability_ids[i])) ||
            !valid_id((const unsigned char *)peer->capability_ids[i],
                      strlen(peer->capability_ids[i])))
            return 0;
    }
    if (!contains_capability(peer, required_capability))
        return 0;
    return agi_pqc_identity_authorize_message(
        peer, message, local_endpoint_ids, local_endpoint_count,
        allowed_message_types);
}
