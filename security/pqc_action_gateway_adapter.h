#ifndef AGI_PQC_ACTION_GATEWAY_ADAPTER_H
#define AGI_PQC_ACTION_GATEWAY_ADAPTER_H

#include "action_gateway.h"
#include "pqc_identity_policy.h"
#include "pqc_quic_transport.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const char *const *local_endpoint_ids;
    size_t local_endpoint_count;
    const char *local_tenant_id;
    uint32_t allowed_message_types;
    const char *required_capability;
} AgiPqcActionGatewayPolicy;

/* Execute only after deriving the requester from the authenticated QUIC
 * certificate and authorizing the wire message's source, target, tenant,
 * message type, and capability. Requires a durable idempotency store.
 * The idempotency key and fingerprint are derived from the wire message. */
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
    size_t result_size);

#ifdef __cplusplus
}
#endif
#endif
