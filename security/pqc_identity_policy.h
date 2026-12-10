#ifndef AGI_PQC_IDENTITY_POLICY_H
#define AGI_PQC_IDENTITY_POLICY_H

#include "interconnect_wire.h"
#include <openssl/x509.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define AGI_PQC_IDENTITY_ID_SIZE 32u
#define AGI_PQC_IDENTITY_MAX_ENDPOINTS 16u
#define AGI_PQC_MESSAGE_TYPE_BIT(type) (UINT32_C(1) << (unsigned)(type))

typedef struct {
    char node_id[AGI_PQC_IDENTITY_ID_SIZE];
    char endpoint_ids[AGI_PQC_IDENTITY_MAX_ENDPOINTS]
                     [AGI_PQC_IDENTITY_ID_SIZE];
    size_t endpoint_count;
} AgiPqcPeerIdentity;

/* Extract identity claims only from URI subjectAltName entries on the
 * already chain-validated peer certificate. Required forms:
 *   spiffe://agi/node/<node-id>
 *   spiffe://agi/endpoint/<endpoint-id>
 * Exactly one node URI and 1..MAX_ENDPOINTS endpoint URIs are required.
 * Unknown AGI SPIFFE URI forms, duplicate claims, malformed IDs, absent
 * SANs, and over-limit endpoint lists fail closed. */
int agi_pqc_identity_from_certificate(X509 *certificate,
                                      AgiPqcPeerIdentity *identity);

/* Authorize a decoded wire message against the certificate-bound peer
 * endpoint claims, a local endpoint allow-list, and an explicit message-type
 * bit mask. This does not replace tenant/capability policy or replay control. */
int agi_pqc_identity_authorize_message(
    const AgiPqcPeerIdentity *peer,
    const AgiWireMessage *message,
    const char *const *local_endpoint_ids,
    size_t local_endpoint_count,
    uint32_t allowed_message_types);

#ifdef __cplusplus
}
#endif
#endif
