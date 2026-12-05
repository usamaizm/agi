#include "module_manifest.h"
#include "context.h"
#include <string.h>
#include <stdlib.h>

static ModuleManifestState state = {0};

void module_manifest_init(void* state_ptr) {
    ModuleManifestState* mm = (ModuleManifestState*)state_ptr;
    if (!mm) return;
    memset(mm, 0, sizeof(ModuleManifestState));
}

void module_manifest_run(void* state_ptr) {
    ModuleManifestState* mm = (ModuleManifestState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!mm || !ctx) return;
    if (mm->entry_count > 0 && rand() % 100 < 5) {
        emit_action(ctx, ACTION_REWARD, 0.02f, 0);
    }
}

void module_manifest_cleanup(void* state_ptr) {
    (void)state_ptr;
}

static ModuleManifestEntry* module_manifest_find_or_add(ModuleManifestState* mm, const char* module_name) {
    if (!mm || !module_name) return NULL;
    for (int i = 0; i < mm->entry_count; i++) {
        if (strcmp(mm->entries[i].module_name, module_name) == 0) return &mm->entries[i];
    }
    if (mm->entry_count >= MODULE_MANIFEST_MAX) return NULL;
    ModuleManifestEntry* e = &mm->entries[mm->entry_count++];
    strncpy(e->module_name, module_name, sizeof(e->module_name) - 1);
    e->module_name[sizeof(e->module_name) - 1] = '\0';
    e->enabled = 1;
    return e;
}

int module_manifest_set(ModuleManifestState* mm, const char* module_name, const char* tier, const char* capabilities, const char* dependencies) {
    ModuleManifestEntry* e = module_manifest_find_or_add(mm, module_name);
    if (!e) return -1;
    if (tier) {
        strncpy(e->tier, tier, sizeof(e->tier) - 1);
        e->tier[sizeof(e->tier) - 1] = '\0';
    }
    if (capabilities) {
        strncpy(e->capabilities, capabilities, sizeof(e->capabilities) - 1);
        e->capabilities[sizeof(e->capabilities) - 1] = '\0';
    }
    if (dependencies) {
        strncpy(e->dependencies, dependencies, sizeof(e->dependencies) - 1);
        e->dependencies[sizeof(e->dependencies) - 1] = '\0';
    }
    return 0;
}

const ModuleManifestEntry* module_manifest_get(ModuleManifestState* mm, const char* module_name) {
    if (!mm || !module_name) return NULL;
    for (int i = 0; i < mm->entry_count; i++) {
        if (strcmp(mm->entries[i].module_name, module_name) == 0) return &mm->entries[i];
    }
    return NULL;
}

int module_manifest_count(ModuleManifestState* mm) {
    return mm ? mm->entry_count : 0;
}

ModuleManifestState* module_manifest_module_state(void) {
    return &state;
}

Module* module_manifest_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "module_manifest", &state, module_manifest_init, module_manifest_run, module_manifest_cleanup);
    }
    return &m;
}

