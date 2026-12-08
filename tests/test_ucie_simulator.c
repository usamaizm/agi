#include "ucie_simulator.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct { unsigned calls; agi_status result; } Fallback;
static agi_status fallback_send(void *context, const char *source,
                                const char *target, const void *payload,
                                size_t size, uint64_t correlation_id) {
    Fallback *fallback = (Fallback *)context;
    (void)source; (void)target; (void)payload; (void)size; (void)correlation_id;
    ++fallback->calls;
    return fallback->result;
}
static agi_status unavailable_send(void *context, const char *source,
                                   const char *target, const void *payload,
                                   size_t size, uint64_t correlation_id) {
    (void)context; (void)source; (void)target; (void)payload;
    (void)size; (void)correlation_id;
    return AGI_ERR_NOT_FOUND;
}

int main(void) {
    UcieSimulator sim;
    Fallback fallback = {0, AGI_OK};
    InterconnectCapabilities caps = {
        INTERCONNECT_CAP_MESSAGES | INTERCONNECT_CAP_ORDERED,
        1u, 1u, 128u, 0u
    };
    InterconnectCapabilities unavailable_caps = {
        INTERCONNECT_CAP_MESSAGES, 1u, 1u, 128u, 0u
    };
    InterconnectRequirements req = {
        INTERCONNECT_CAP_MESSAGES, 16u, 1u, 0, 0
    };
    InterconnectSelection selected;
    const char payload[] = "die-to-die";
    interconnect_reset();

    assert(ucie_simulator_init(NULL, caps) == AGI_ERR_INVALID);
    assert(ucie_simulator_init(&sim, caps) == AGI_OK);
    assert(sim.state == UCIE_SIM_INITIALIZED);
    assert(ucie_simulator_register(&sim, "ucie-sim", 100) == AGI_ERR_STATE);
    assert(ucie_simulator_train(&sim) == AGI_OK);
    assert(sim.state == UCIE_SIM_ACTIVE);
    assert(ucie_simulator_train(&sim) == AGI_ERR_STATE);
    assert(ucie_simulator_register(&sim, "ucie-sim", 100) == AGI_OK);
    assert(interconnect_register_provider("unavailable", INTERCONNECT_TRANSPORT_CXL,
           200, unavailable_caps, unavailable_send, NULL) == AGI_OK);

    assert(interconnect_send_auto(&req, "die0", "die1", payload,
           sizeof(payload), 77, &selected) == AGI_OK);
    assert(strcmp(selected.provider_name, "ucie-sim") == 0);
    assert(sim.packets_sent == 1);
    assert(sim.bytes_sent == sizeof(payload));
    assert(sim.last_correlation_id == 77);

    assert(ucie_simulator_fail(&sim) == AGI_OK);
    assert(interconnect_send_auto(&req, "die0", "die1", payload,
           sizeof(payload), 78, &selected) == AGI_ERR_NOT_FOUND);
    assert(ucie_simulator_recover(&sim) == AGI_OK);
    assert(ucie_simulator_train(&sim) == AGI_OK);
    assert(ucie_simulator_shutdown(&sim) == AGI_OK);
    assert(ucie_simulator_train(&sim) == AGI_ERR_STATE);
    interconnect_reset();
    puts("test_ucie_simulator: OK");
    return 0;
}
