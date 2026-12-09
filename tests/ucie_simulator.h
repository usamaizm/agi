#ifndef TESTS_UCIE_SIMULATOR_H
#define TESTS_UCIE_SIMULATOR_H

#include "interconnect.h"

typedef enum {
    UCIE_SIM_RESET = 0,
    UCIE_SIM_INITIALIZED,
    UCIE_SIM_TRAINING,
    UCIE_SIM_ACTIVE,
    UCIE_SIM_FAILED
} UcieSimState;

typedef struct {
    UcieSimState state;
    InterconnectCapabilities capabilities;
    uint64_t packets_sent;
    uint64_t bytes_sent;
    uint64_t last_correlation_id;
    char provider_name[INTERCONNECT_PROVIDER_NAME_MAX];
    int provider_registered;
} UcieSimulator;

/* Deterministic software model only; it does not drive a physical UCIe PHY. */
agi_status ucie_simulator_init(UcieSimulator *sim,
                               InterconnectCapabilities capabilities);
agi_status ucie_simulator_train(UcieSimulator *sim);
agi_status ucie_simulator_register(UcieSimulator *sim,
                                   const char *provider_name,
                                   int priority);
agi_status ucie_simulator_fail(UcieSimulator *sim);
agi_status ucie_simulator_recover(UcieSimulator *sim);
agi_status ucie_simulator_shutdown(UcieSimulator *sim);

#endif
