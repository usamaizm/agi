#include "capabilities.h"
#include "context.h"
#include <string.h>

static CapabilitiesState state = {0};

void capabilities_init(void* state_ptr) {
    CapabilitiesState* c = (CapabilitiesState*)state_ptr;
    if (!c) return;
    memset(c, 0, sizeof(CapabilitiesState));
}

void capabilities_run(void* state_ptr) {
    CapabilitiesState* c = (CapabilitiesState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!c || !ctx) return;
    if (capabilities_count(c) > 0) emit_action(ctx, ACTION_REWARD, 0.01f, 0);
}

void capabilities_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int capabilities_register(CapabilitiesState* c, const char* module_name, const char* capability, int risk_level) {
    if (!c) return -1;
    return registry_register(&c->registry, capability, module_name, risk_level);
}

int capabilities_has(CapabilitiesState* c, const char* capability) {
    if (!c) return 0;
    return registry_has(&c->registry, capability);
}

const char* capabilities_owner(CapabilitiesState* c, const char* capability) {
    if (!c) return NULL;
    return registry_owner(&c->registry, capability);
}

int capabilities_set_enabled(CapabilitiesState* c, const char* capability, int enabled) {
    if (!c) return -1;
    return registry_set_enabled(&c->registry, capability, enabled);
}

int capabilities_count(CapabilitiesState* c) {
    return c ? registry_count(&c->registry) : 0;
}

CapabilitiesState* capabilities_module_state(void) {
    return &state;
}

Module* capabilities_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "capabilities", &state, capabilities_init, capabilities_run, capabilities_cleanup);
    }
    return &m;
}
