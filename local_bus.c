#include "local_bus.h"
#include "bus.h"

#include <stdint.h>

agi_status local_bus_send(const char *source, const char *target,
                          const void *payload, size_t payload_size,
                          MessageType message_type, uint64_t correlation_id) {
#if UINTPTR_MAX < UINT64_MAX
    if (correlation_id > (uint64_t)UINTPTR_MAX) return AGI_ERR_INVALID;
#endif
    if (!source || !source[0] || !target || !target[0] ||
        (payload_size > 0 && !payload) || payload_size > MAX_MESSAGE_SIZE)
        return AGI_ERR_INVALID;
    if (bus_send_typed_local(source, target, payload, payload_size,
                             message_type, (uintptr_t)correlation_id) != 0)
        return AGI_ERR_IO;
    return AGI_OK;
}

int local_bus_receive(const char *module, Message *message) {
    return bus_receive(module, message);
}

int local_bus_peek(const char *module, Message *message) {
    return bus_peek(module, message);
}

int local_bus_available(const char *module) {
    return bus_available(module);
}

int local_bus_broadcast(const char *source, const void *payload,
                        size_t payload_size, size_t *delivered) {
    int count;
    if (!source || !source[0] || (payload_size > 0 && !payload) ||
        payload_size > MAX_MESSAGE_SIZE || !delivered)
        return -1;
    count = bus_broadcast(source, payload, payload_size);
    if (count < 0) return -1;
    *delivered = (size_t)count;
    return 0;
}

int local_bus_resolve_endpoint(const char *module) {
    return bus_resolve_endpoint(module);
}
