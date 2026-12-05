#include "capability_registry.h"
#include <string.h>

static CapabilityRegistryState state = {0};

void capability_registry_init(void* state_ptr) {
    CapabilityRegistryState* cr = (CapabilityRegistryState*)state_ptr;
    if (!cr) return;
    memset(cr, 0, sizeof(CapabilityRegistryState));
}

void capability_registry_run(void* state_ptr) {
    CapabilityRegistryState* cr = (CapabilityRegistryState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!cr || !ctx) return;
    if (cr->capability_count > 0) emit_action(ctx, ACTION_REWARD, 0.01f, 0);
}

void capability_registry_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int capability_registry_register(CapabilityRegistryState* cr, const char* module_name, const char* capability, int risk_level) {
    if (!cr || !module_name || !capability) return -1;
    for (int i = 0; i < cr->capability_count; i++) {
        if (strcmp(cr->capabilities[i].name, capability) == 0 &&
            strcmp(cr->capabilities[i].module_name, module_name) == 0) {
            cr->duplicate_count++;
            return i;
        }
    }
    if (cr->capability_count >= CAPABILITY_REGISTRY_MAX_CAPABILITIES) return -1;

    CapabilityEntry* e = &cr->capabilities[cr->capability_count++];
    strncpy(e->name, capability, sizeof(e->name) - 1);
    e->name[sizeof(e->name) - 1] = '\0';
    strncpy(e->module_name, module_name, sizeof(e->module_name) - 1);
    e->module_name[sizeof(e->module_name) - 1] = '\0';
    e->risk_level = risk_level;
    e->enabled = 1;
    return cr->capability_count - 1;
}

int capability_registry_has(CapabilityRegistryState* cr, const char* capability) {
    if (!cr || !capability) return 0;
    for (int i = 0; i < cr->capability_count; i++) {
        if (cr->capabilities[i].enabled && strcmp(cr->capabilities[i].name, capability) == 0) return 1;
    }
    return 0;
}

const char* capability_registry_owner(CapabilityRegistryState* cr, const char* capability) {
    if (!cr || !capability) return NULL;
    for (int i = 0; i < cr->capability_count; i++) {
        if (strcmp(cr->capabilities[i].name, capability) == 0) return cr->capabilities[i].module_name;
    }
    return NULL;
}

int capability_registry_set_enabled(CapabilityRegistryState* cr, const char* capability, int enabled) {
    if (!cr || !capability) return -1;
    for (int i = 0; i < cr->capability_count; i++) {
        if (strcmp(cr->capabilities[i].name, capability) == 0) {
            cr->capabilities[i].enabled = enabled ? 1 : 0;
            return 0;
        }
    }
    return -1;
}

CapabilityRegistryState* capability_registry_module_state(void) {
    return &state;
}

Module* capability_registry_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "capability_registry", &state, capability_registry_init, capability_registry_run, capability_registry_cleanup);
    }
    return &m;
}
