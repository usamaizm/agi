#ifndef CAPABILITIES_H
#define CAPABILITIES_H

#include "module.h"
#include "registry.h"

/*
 * capabilities — the system's capability table.
 *
 * Split out of the former capability_registry module (2026-12-05
 * checkup): capabilities holds the capability entries — name, owning
 * module, risk level, enabled flag — and the capability vocabulary
 * (register/has/owner/set_enabled). Storage and the generic
 * register/lookup/enable mechanism live in registry (registry.h);
 * a capability's risk level is the registry entry's value.
 */

#define CAPABILITIES_MAX 128

typedef struct {
    char name[48];
    char module_name[32];
    int risk_level;
    int enabled;
} CapabilityEntry;

typedef struct {
    RegistryState registry;
} CapabilitiesState;

void capabilities_init(void* state);
void capabilities_run(void* state);
void capabilities_cleanup(void* state);

int capabilities_register(CapabilitiesState* c, const char* module_name, const char* capability, int risk_level);
int capabilities_has(CapabilitiesState* c, const char* capability);
const char* capabilities_owner(CapabilitiesState* c, const char* capability);
int capabilities_set_enabled(CapabilitiesState* c, const char* capability, int enabled);
int capabilities_count(CapabilitiesState* c);

CapabilitiesState* capabilities_module_state(void);
Module* capabilities_module(void);

#endif
