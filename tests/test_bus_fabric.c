#include "bus.h"
#include "fabric.h"
#include "kernel.h"
#include "router.h"
#include "interconnect.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    assert(kernel_init() == 0);

    KernelModule sender = {0};
    KernelModule receiver = {0};
    assert(kernel_register_module("fabric_sender", &sender) >= 0);
    assert(kernel_register_module("fabric_receiver", &receiver) >= 0);

    router_init(router_module_state());
    fabric_init(fabric_state());
    bus_stats_reset();
    interconnect_reset();
    /* Match application startup: provider registration happens before sends. */
    assert(interconnect_register_ucie_software_provider() == AGI_OK);
    assert(interconnect_register_local_bus_provider() == AGI_OK);

    FabricState* fabric = fabric_state();
    assert(fabric_connect(fabric, "fabric_sender", "fabric_receiver",
                          "MSG_NOTIFY", 1, 0) == 0);
    assert(fabric_is_connected(fabric, "fabric_sender", "fabric_receiver",
                               MSG_NOTIFY) == 1);
    assert(fabric_is_connected(fabric, "fabric_sender", "fabric_receiver",
                               MSG_ERROR) == 0);

    const char payload[] = "infinity-fabric";
    assert(fabric_send(fabric, "fabric_sender", "fabric_receiver",
                       payload, sizeof(payload), MSG_NOTIFY) == 0);
    assert(bus_available("fabric_receiver") == 1);

    Message message = {0};
    assert(bus_peek("fabric_receiver", &message) == 0);
    assert(message.type == MSG_NOTIFY);
    assert(message.size == sizeof(payload));
    assert(strcmp(message.data, payload) == 0);
    assert(bus_receive("fabric_receiver", &message) == 0);
    assert(bus_available("fabric_receiver") == 0);

    assert(fabric_send(fabric, "fabric_sender", "fabric_receiver",
                       payload, sizeof(payload), MSG_ERROR) == -1);
    assert(fabric->sends == 1);
    assert(fabric->rejected_sends == 1);
    assert(bus_stats()->sent == 1);
    assert(bus_stats()->send_failures == 0);

    InterconnectSelection route;
    InterconnectRequirements local_messages = {
        INTERCONNECT_CAP_MESSAGES, 0u, 1u, 0, 1
    };
    assert(interconnect_select_provider(&local_messages, &route) == AGI_OK);
    assert(route.transport == INTERCONNECT_TRANSPORT_UCIE);
    assert(bus_send("fabric_sender", "fabric_receiver", payload,
                    sizeof(payload), MSG_NOTIFY) == 0);
    assert(bus_receive("fabric_receiver", &message) == 0);
    assert(strcmp(message.data, payload) == 0);

    assert(bus_send_typed("fabric_sender", "fabric_receiver", payload,
                          sizeof(payload), MSG_REQUEST, 77) == 0);
    assert(bus_receive("fabric_receiver", &message) == 0);
    assert(message.type == MSG_REQUEST);
    assert(message.user_data == 77);

    assert(bus_broadcast("fabric_sender", payload, sizeof(payload)) == 1);
    assert(bus_receive("fabric_receiver", &message) == 0);
    assert(message.type == MSG_BROADCAST);
    assert(strcmp(message.data, payload) == 0);
    assert(bus_stats()->broadcast_deliveries == 1);

    assert(bus_send("missing_sender", "fabric_receiver", payload,
                    sizeof(payload), MSG_NOTIFY) == -1);
    assert(bus_send("fabric_sender", "missing_receiver", payload,
                    sizeof(payload), MSG_NOTIFY) == -1);

    kernel_shutdown();
    puts("test_bus_fabric: OK");
    return 0;
}
