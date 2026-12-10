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
#define AGI_PQC_IDENTITY_MAX_CAPABILITIES 16u
#define AGI_PQC_MESSAGE_TYPE_BIT(type) (UINT32_C(1) << (unsigned)(type))

typedef struct {
    char node_id[AGI_PQC_IDENTITY_ID_SIZE];
    char endpoint_ids[AGI_PQC_IDENTITY_MAX_ENDPOINTS]
                     [AGI_PQC_IDENTITY_ID_SIZE];
    size_t endpoint_count;
    char tenant_id[AGI_PQC_IDENTITY_ID_SIZE];
    char capability_ids[AGI_PQC_IDENTITY_MAX_CAPABILITIES]
                       [AGI_PQC_IDENTITY_ID_SIZE];
    size_t capability_count;
} AgiPqcPeerIdentity;

/* Extract identity claims only from URI subjectAltName entries on the
 * already chain-validated peer certificate. Required forms:
 *   spiffe://agi/node/<node-id>
 *   spiffe://agi/endpoint/<endpoint-id>
 *   spiffe://agi/tenant/<tenant-id>
 *   spiffe://agi/capability/<capability-id>
 * Exactly one node and tenant URI, plus 1..MAX_ENDPOINTS endpoints and
 * 1..MAX_CAPABILITIES capability URIs, are required.
 * Unknown AGI SPIFFE URI forms, duplicate claims, malformed IDs, absent
 * SANs, and over-limit endpoint lists fail closed. */
int agi_pqc_identity_from_certificate(X509 *certificate,
                                      AgiPqcPeerIdentity *identity);

/* Authorize a decoded wire message against the certificate-bound peer
 * endpoint claims, a local endpoint allow-list, and an explicit message-type
 * bit mask. The extended policy additionally requires an exact tenant match
 * and a certificate-bound capability claim. Replay control remains separate. */
int agi_pqc_identity_authorize_message(
    const AgiPqcPeerIdentity *peer,
    const AgiWireMessage *message,
    const char *const *local_endpoint_ids,
    size_t local_endpoint_count,
    uint32_t allowed_message_types);

int agi_pqc_identity_authorize_message_ex(
    const AgiPqcPeerIdentity *peer,
    const AgiWireMessage *message,
    const char *const *local_endpoint_ids,
    size_t local_endpoint_count,
    uint32_t allowed_message_types,
    const char *local_tenant_id,
    const char *required_capability);

#ifdef __cplusplus
}
#endif
#endif
