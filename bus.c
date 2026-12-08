#include "bus.h"
#include "kernel.h"
#include "interconnect.h"

#include <string.h>

static BusStats stats;

static int resolve_sender(const char* name) {
    if (!name || strcmp(name, "system") == 0) return -1;
    int port = kernel_get_port(name);
    return port < 0 ? -2 : port;
}

int bus_resolve_endpoint(const char* module) {
    if (!module || module[0] == '\0') return -1;
    return kernel_get_port(module);
}

int bus_send(const char* from_module, const char* to_module,
             const void* data, size_t size, MessageType type) {
    return bus_send_typed(from_module, to_module, data, size, type, 0);
}

int bus_send_typed_local(const char* from_module, const char* to_module,
                         const void* data, size_t size, MessageType type,
                         uintptr_t user_data) {
    int from_port = resolve_sender(from_module);
    if (from_port < -1 || !to_module || to_module[0] == '\0' ||
        (size > 0 && !data) || size > MAX_MESSAGE_SIZE) {
        stats.send_failures++;
        return -1;
    }
    if (kernel_send_typed(from_port, to_module, data, size, type,
                          user_data) != 0) {
        stats.send_failures++;
        return -1;
    }
    stats.sent++;
    return 0;
}

int bus_send_typed(const char* from_module, const char* to_module,
                   const void* data, size_t size, MessageType type,
                   uintptr_t user_data) {
    const InterconnectRequirements requirements = {
        INTERCONNECT_CAP_MESSAGES, 0u, 1u, 0, 1
    };
    agi_status status;

    /* Public module messages use the UCIe logical fabric by default. */
    status = interconnect_register_ucie_software_provider();
    if (status != AGI_OK) return -1;
    status = interconnect_register_local_bus_provider();
    if (status != AGI_OK) return -1;
    status = interconnect_send_auto(&requirements,
                                    from_module ? from_module : "system",
                                    to_module, data, size, type,
                                    (uint64_t)user_data, NULL);
    return status == AGI_OK ? 0 : -1;
}

int bus_broadcast(const char* from_module, const void* data, size_t size) {
    int from_port = resolve_sender(from_module);
    if (from_port < -1 || (size > 0 && !data) || size > MAX_MESSAGE_SIZE) {
        stats.send_failures++;
        return -1;
    }
    int delivered = kernel_broadcast(from_port, data, size);
    if (delivered < 0) {
        stats.send_failures++;
        return -1;
    }
    stats.broadcast_deliveries += (unsigned long)delivered;
    return delivered;
}

int bus_receive(const char* module, Message* message) {
    int port = bus_resolve_endpoint(module);
    return port < 0 ? -1 : port_receive(get_port_manager(), port, message);
}

int bus_peek(const char* module, Message* message) {
    int port = bus_resolve_endpoint(module);
    return port < 0 ? -1 : port_peek(get_port_manager(), port, message);
}

int bus_available(const char* module) {
    int port = bus_resolve_endpoint(module);
    return port < 0 ? -1 : port_available(get_port_manager(), port);
}

const BusStats* bus_stats(void) {
    return &stats;
}

void bus_stats_reset(void) {
    memset(&stats, 0, sizeof(stats));
}
