#include "capabilities.h"
#include <string.h>

static CapabilitiesState state = {0};

static int capabilities_padded(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

void capabilities_init(void* state_ptr) {
    CapabilitiesState* c = (CapabilitiesState*)state_ptr;
    if (!c) return;
    memset(c, 0, sizeof(CapabilitiesState));
}

void capabilities_run(void* state_ptr) {
    /* Ticking grants and enables nothing. */
    (void)state_ptr;
}

void capabilities_cleanup(void* state_ptr) {
    capabilities_init(state_ptr);
}

int capabilities_register(CapabilitiesState* c, const char* module_name, const char* capability, int risk_level) {
    if (!c || risk_level < 0) return -1;
    /* A capability name has one owner: re-registering under
     * a different module rejects instead of shadowing the
     * lookup; same-owner duplicates keep registry semantics. */
    const char* owner = registry_owner(&c->registry, capability);
    if (owner && (!module_name || strcmp(owner, module_name) != 0)) {
        return -1;
    }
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
    return c ? registry_count(&c->registry) : -1;
}


static int capabilities_handle_command(const Message* msg) {
    if (!msg || msg->is_remote || msg->size != sizeof(CapabilitiesCmdMsg)) return -1;
    CapabilitiesCmdMsg p; memcpy(&p, msg->data, sizeof(p));
    if (p.magic != CAPABILITIES_CMD_MAGIC || !capabilities_padded(p.name, sizeof(p.name))) return -1;
    if (p.op == CAPABILITIES_CMD_REGISTER) {
        if (!capabilities_padded(p.module_name, sizeof(p.module_name)) || p.risk_level < 0 ||
            (p.enabled != 0 && p.enabled != 1) || registry_lookup(&state.registry, p.name)) return -1;
        if (capabilities_register(&state, p.module_name, p.name, p.risk_level) < 0) return -1;
        return capabilities_set_enabled(&state, p.name, p.enabled);
    }
    if (p.op == CAPABILITIES_CMD_SET_ENABLED) {
        if ((p.enabled != 0 && p.enabled != 1) || !registry_lookup(&state.registry, p.name)) return -1;
        return capabilities_set_enabled(&state, p.name, p.enabled);
    }
    if (p.op == CAPABILITIES_CMD_QUERY) return capabilities_has(&state, p.name) ? 0 : -1;
    return -1;
}

int capabilities_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return capabilities_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(CapabilitiesReportMsg)) {
        return -1;
    }
    CapabilitiesReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!capabilities_padded(payload.name, sizeof(payload.name)) ||
        !capabilities_padded(payload.module_name,
                             sizeof(payload.module_name)) ||
        payload.risk_level < 0 ||
        (payload.enabled != 0 && payload.enabled != 1) ||
        state.registry.entry_count < 0 ||
        state.registry.entry_count >= REGISTRY_MAX_ENTRIES ||
        registry_lookup(&state.registry, payload.name) != NULL) {
        return -1;
    }
    RegistryEntry* e =
        &state.registry.entries[state.registry.entry_count++];
    memset(e, 0, sizeof(*e));
    memcpy(e->name, payload.name, sizeof(e->name));
    memcpy(e->owner, payload.module_name, sizeof(e->owner));
    e->value = payload.risk_level;
    e->enabled = payload.enabled;
    return 0;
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
