#include "registry.h"
#include "context.h"
#include <string.h>

static RegistryState state = {0};

void registry_init(void* state_ptr) {
    RegistryState* r = (RegistryState*)state_ptr;
    if (!r) return;
    memset(r, 0, sizeof(RegistryState));
}

void registry_run(void* state_ptr) {
    RegistryState* r = (RegistryState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!r || !ctx) return;
    if (r->entry_count > 0) emit_action(ctx, ACTION_REWARD, 0.01f, 0);
}

void registry_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int registry_register(RegistryState* r, const char* name, const char* owner, int value) {
    if (!r || !name || !owner) return -1;
    for (int i = 0; i < r->entry_count; i++) {
        if (strcmp(r->entries[i].name, name) == 0 &&
            strcmp(r->entries[i].owner, owner) == 0) {
            r->duplicate_count++;
            return i;
        }
    }
    if (r->entry_count >= REGISTRY_MAX_ENTRIES) return -1;

    RegistryEntry* e = &r->entries[r->entry_count++];
    strncpy(e->name, name, sizeof(e->name) - 1);
    e->name[sizeof(e->name) - 1] = '\0';
    strncpy(e->owner, owner, sizeof(e->owner) - 1);
    e->owner[sizeof(e->owner) - 1] = '\0';
    e->value = value;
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
    if (!r || !name) return -1;
    for (int i = 0; i < r->entry_count; i++) {
        if (strcmp(r->entries[i].name, name) == 0) {
            r->entries[i].enabled = enabled ? 1 : 0;
            return 0;
        }
    }
    return -1;
}

int registry_count(RegistryState* r) {
    return r ? r->entry_count : 0;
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
