#ifndef CAPABILITY_REGISTRY_H
#define CAPABILITY_REGISTRY_H

#include "module.h"

#define CAPABILITY_REGISTRY_MAX_CAPABILITIES 128

typedef struct {
    char name[48];
    char module_name[32];
    int risk_level;
    int enabled;
} CapabilityEntry;

typedef struct {
    CapabilityEntry capabilities[CAPABILITY_REGISTRY_MAX_CAPABILITIES];
    int capability_count;
    int duplicate_count;
} CapabilityRegistryState;

void capability_registry_init(void* state);
void capability_registry_run(void* state);
void capability_registry_cleanup(void* state);

int capability_registry_register(CapabilityRegistryState* cr, const char* module_name, const char* capability, int risk_level);
int capability_registry_has(CapabilityRegistryState* cr, const char* capability);
const char* capability_registry_owner(CapabilityRegistryState* cr, const char* capability);
int capability_registry_set_enabled(CapabilityRegistryState* cr, const char* capability, int enabled);

CapabilityRegistryState* capability_registry_module_state(void);
Module* capability_registry_module(void);

#endif
