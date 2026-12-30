#include "registry.h"
#include <limits.h>
#include <string.h>

static RegistryState state = {0};

static int registry_padded(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

void registry_init(void* state_ptr) {
    RegistryState* r = (RegistryState*)state_ptr;
    if (!r) return;
    memset(r, 0, sizeof(RegistryState));
}

void registry_run(void* state_ptr) {
    /* Ticking registers and enables nothing. */
    (void)state_ptr;
}

void registry_cleanup(void* state_ptr) {
    registry_init(state_ptr);
}

int registry_register(RegistryState* r, const char* name, const char* owner, int value) {
    if (!r || !name || !owner || !name[0] || !owner[0] ||
        strlen(name) >= REGISTRY_NAME_MAX ||
        strlen(owner) >= REGISTRY_OWNER_MAX ||
        r->entry_count < 0 || r->entry_count > REGISTRY_MAX_ENTRIES) {
        return -1; /* never truncates into a collision */
    }
    for (int i = 0; i < r->entry_count; i++) {
        if (strcmp(r->entries[i].name, name) == 0 &&
            strcmp(r->entries[i].owner, owner) == 0) {
            if (r->duplicate_count < INT_MAX) r->duplicate_count++;
            return i;
        }
    }
    if (r->entry_count >= REGISTRY_MAX_ENTRIES) return -1;

    RegistryEntry* e = &r->entries[r->entry_count++];
    memset(e, 0, sizeof(*e));
    memcpy(e->name, name, strlen(name) + 1);
    memcpy(e->owner, owner, strlen(owner) + 1);
    e->value = value;
    /* Explicit registration enables the entry; a reported
     * entry records its enabled flag exactly instead. */
    e->enabled = 1;
    return r->entry_count - 1;
}

const RegistryEntry* registry_lookup(RegistryState* r, const char* name) {
    if (!r || !name) return NULL;
    for (int i = 0; i < r->entry_count; i++) {
        if (strcmp(r->entries[i].name, name) == 0) return &r->entries[i];
    }
    return NULL;
}

int registry_has(RegistryState* r, const char* name) {
    const RegistryEntry* e = registry_lookup(r, name);
    return (e && e->enabled) ? 1 : 0;
}

const char* registry_owner(RegistryState* r, const char* name) {
    const RegistryEntry* e = registry_lookup(r, name);
    return e ? e->owner : NULL;
}

int registry_set_enabled(RegistryState* r, const char* name, int enabled) {
    if (!r || !name || (enabled != 0 && enabled != 1)) return -1;
    for (int i = 0; i < r->entry_count; i++) {
        if (strcmp(r->entries[i].name, name) == 0) {
            r->entries[i].enabled = enabled;
            return 0;
        }
    }
    return -1;
}

int registry_count(RegistryState* r) {
    return r ? r->entry_count : -1;
}


static int registry_handle_command(const Message* msg) {
    if (!msg || msg->is_remote || msg->size != sizeof(RegistryCmdMsg)) return -1;
    RegistryCmdMsg p; memcpy(&p, msg->data, sizeof(p));
    if (p.magic != REGISTRY_CMD_MAGIC || !registry_padded(p.name, sizeof(p.name))) return -1;
    if (p.op == REGISTRY_CMD_REGISTER) {
        if (!registry_padded(p.owner, sizeof(p.owner)) || (p.enabled != 0 && p.enabled != 1)) return -1;
        for (int i=0;i<state.entry_count;i++) if (!strcmp(state.entries[i].name,p.name)) return -1;
        if (registry_register(&state, p.name, p.owner, p.value) < 0) return -1;
        return registry_set_enabled(&state, p.name, p.enabled);
    }
    if (p.op == REGISTRY_CMD_SET_ENABLED) {
        if ((p.enabled != 0 && p.enabled != 1) || !registry_lookup(&state, p.name)) return -1;
        return registry_set_enabled(&state, p.name, p.enabled);
    }
    if (p.op == REGISTRY_CMD_QUERY) return registry_has(&state, p.name) ? 0 : -1;
    return -1;
}

int registry_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return registry_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(RegistryReportMsg)) {
        return -1;
    }
    RegistryReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!registry_padded(payload.name, sizeof(payload.name)) ||
        !registry_padded(payload.owner, sizeof(payload.owner)) ||
        (payload.enabled != 0 && payload.enabled != 1) ||
        state.entry_count < 0 ||
        state.entry_count >= REGISTRY_MAX_ENTRIES) {
        return -1;
    }
    for (int i = 0; i < state.entry_count; i++) {
        if (strcmp(state.entries[i].name, payload.name) == 0 &&
            strcmp(state.entries[i].owner, payload.owner) == 0) {
            return -1;
        }
    }
    RegistryEntry* e = &state.entries[state.entry_count++];
    memset(e, 0, sizeof(*e));
    memcpy(e->name, payload.name, sizeof(e->name));
    memcpy(e->owner, payload.owner, sizeof(e->owner));
    e->value = payload.value;
    e->enabled = payload.enabled;
    return 0;
}

RegistryState* registry_module_state(void) {
    return &state;
}

Module* registry_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "registry", &state, registry_init, registry_run, registry_cleanup);
    }
    return &m;
}
