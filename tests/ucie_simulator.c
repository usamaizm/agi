#include "ucie_simulator.h"

#include <string.h>

static agi_status simulated_send(void *context, const char *source,
                                 const char *target, const void *payload,
                                 size_t payload_size, uint64_t correlation_id) {
    UcieSimulator *sim = (UcieSimulator *)context;

    if (!sim || !source || !source[0] || !target || !target[0] ||
        (payload_size != 0 && !payload)) {
        return AGI_ERR_INVALID;
    }
    if (sim->state != UCIE_SIM_ACTIVE) {
        return AGI_ERR_STATE;
    }
    if (sim->capabilities.max_payload_bytes != 0 &&
        (uint64_t)payload_size > sim->capabilities.max_payload_bytes) {
        return AGI_ERR_INVALID;
    }

    if (sim->packets_sent != UINT64_MAX) {
        ++sim->packets_sent;
    }
    if (UINT64_MAX - sim->bytes_sent < (uint64_t)payload_size) {
        sim->bytes_sent = UINT64_MAX;
    } else {
        sim->bytes_sent += (uint64_t)payload_size;
    }
    sim->last_correlation_id = correlation_id;
    return AGI_OK;
}

agi_status ucie_simulator_init(UcieSimulator *sim,
                               InterconnectCapabilities capabilities) {
    if (!sim || capabilities.max_payload_bytes == 0 ||
        capabilities.protocol_revision == 0) {
        return AGI_ERR_INVALID;
    }
    memset(sim, 0, sizeof(*sim));
    sim->capabilities = capabilities;
    sim->state = UCIE_SIM_INITIALIZED;
    return AGI_OK;
}

agi_status ucie_simulator_train(UcieSimulator *sim) {
    if (!sim) return AGI_ERR_INVALID;
    if (sim->state != UCIE_SIM_INITIALIZED) return AGI_ERR_STATE;
    sim->state = UCIE_SIM_TRAINING;
    /* Training is deterministic in this model; hardware training is not. */
    sim->state = UCIE_SIM_ACTIVE;
    return AGI_OK;
}

agi_status ucie_simulator_register(UcieSimulator *sim,
                                   const char *provider_name,
                                   int priority) {
    if (!sim || !provider_name || !provider_name[0]) return AGI_ERR_INVALID;
    if (sim->state != UCIE_SIM_ACTIVE) return AGI_ERR_STATE;
    return interconnect_register_provider(provider_name,
                                          INTERCONNECT_TRANSPORT_UCIE,
                                          priority, sim->capabilities,
                                          simulated_send, sim);
}

agi_status ucie_simulator_fail(UcieSimulator *sim) {
    if (!sim) return AGI_ERR_INVALID;
    if (sim->state != UCIE_SIM_ACTIVE) return AGI_ERR_STATE;
    sim->state = UCIE_SIM_FAILED;
    return AGI_OK;
}

agi_status ucie_simulator_recover(UcieSimulator *sim) {
    if (!sim) return AGI_ERR_INVALID;
    if (sim->state != UCIE_SIM_FAILED) return AGI_ERR_STATE;
    sim->state = UCIE_SIM_INITIALIZED;
    return AGI_OK;
}

agi_status ucie_simulator_shutdown(UcieSimulator *sim) {
    if (!sim) return AGI_ERR_INVALID;
    if (sim->state == UCIE_SIM_RESET) return AGI_ERR_STATE;
    sim->state = UCIE_SIM_RESET;
    return AGI_OK;
}
