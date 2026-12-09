#include "interconnect.h"
#include "local_bus.h"
#include <stdint.h>

static agi_status ucie_local_send(void *context, const char *source,
                                 const char *target, const void *payload,
                                 size_t payload_size, MessageType message_type,
                                 uint64_t correlation_id) {
    (void)context;
    return local_bus_send(source, target, payload, payload_size,
                          message_type, correlation_id);
}

agi_status interconnect_register_ucie_software_provider(void) {
    InterconnectCapabilities caps = {
        INTERCONNECT_CAP_MESSAGES | INTERCONNECT_CAP_ORDERED |
        INTERCONNECT_CAP_SOFTWARE,
        1u, 0u, MAX_MESSAGE_SIZE, 0u
    };
    agi_status status = interconnect_register_provider(
        "agi-ucie-software-fabric", INTERCONNECT_TRANSPORT_UCIE, -50,
        caps, ucie_local_send, NULL);
    return status == AGI_ERR_STATE ? AGI_OK : status;
}

agi_status interconnect_register_local_bus_provider(void) {
    InterconnectCapabilities caps = {
        INTERCONNECT_CAP_MESSAGES | INTERCONNECT_CAP_ORDERED |
        INTERCONNECT_CAP_SOFTWARE,
        1u, 0u, MAX_MESSAGE_SIZE, 0u
    };
    agi_status status = interconnect_register_provider(
        "agi-in-process-bus", INTERCONNECT_TRANSPORT_IN_PROCESS, -100,
        caps, ucie_local_send, NULL);
    return status == AGI_ERR_STATE ? AGI_OK : status;
}
