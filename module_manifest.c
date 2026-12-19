#include "module_manifest.h"
#include <string.h>

static ModuleManifestState state = {0};

static int module_manifest_padded(const char* field, size_t size,
                                  int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int module_manifest_fits(const char* s, size_t size, int allow_empty) {
    return s && (allow_empty || s[0] != '\0') && strlen(s) < size;
}

void module_manifest_init(void* state_ptr) {
    ModuleManifestState* mm = (ModuleManifestState*)state_ptr;
    if (!mm) return;
    memset(mm, 0, sizeof(ModuleManifestState));
}

void module_manifest_run(void* state_ptr) {
    /* A populated inventory is not a task result and must not earn reward. */
    (void)state_ptr;
}

void module_manifest_cleanup(void* state_ptr) {
    module_manifest_init(state_ptr);
}

int module_manifest_set(ModuleManifestState* mm, const char* module_name, const char* tier, const char* capabilities, const char* dependencies) {
    if (!mm || mm->entry_count < 0 ||
        mm->entry_count > MODULE_MANIFEST_MAX ||
        !module_manifest_fits(module_name, 64, 0) ||
        !module_manifest_fits(tier, 32, 0) ||
        !module_manifest_fits(capabilities, 128, 1) ||
        !module_manifest_fits(dependencies, 128, 1)) {
        return -1; /* never truncates into a collision */
    }
    ModuleManifestEntry* e = NULL;
    for (int i = 0; i < mm->entry_count; i++) {
        if (strcmp(mm->entries[i].module_name, module_name) == 0) {
            e = &mm->entries[i];
            break;
        }
    }
    if (!e) {
        if (mm->entry_count >= MODULE_MANIFEST_MAX) return -1;
        e = &mm->entries[mm->entry_count++];
        memset(e, 0, sizeof(*e));
        memcpy(e->module_name, module_name, strlen(module_name) + 1);
        /* Explicitly setting a new manifest entry enables it;
         * updating an entry preserves its reported enabled. */
        e->enabled = 1;
    }
    memset(e->tier, 0, sizeof(e->tier));
    memcpy(e->tier, tier, strlen(tier) + 1);
    memset(e->capabilities, 0, sizeof(e->capabilities));
    memcpy(e->capabilities, capabilities, strlen(capabilities) + 1);
    memset(e->dependencies, 0, sizeof(e->dependencies));
    memcpy(e->dependencies, dependencies, strlen(dependencies) + 1);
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
    return mm ? mm->entry_count : -1;
}

int module_manifest_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ModuleManifestReportMsg)) {
        return -1;
    }
    ModuleManifestReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!module_manifest_padded(payload.module_name,
                                sizeof(payload.module_name), 0) ||
        !module_manifest_padded(payload.tier, sizeof(payload.tier), 0) ||
        !module_manifest_padded(payload.capabilities,
                                sizeof(payload.capabilities), 1) ||
        !module_manifest_padded(payload.dependencies,
                                sizeof(payload.dependencies), 1) ||
        (payload.enabled != 0 && payload.enabled != 1) ||
        state.entry_count < 0 ||
        state.entry_count >= MODULE_MANIFEST_MAX ||
        module_manifest_get(&state, payload.module_name) != NULL) {
        return -1;
    }
    ModuleManifestEntry* e = &state.entries[state.entry_count++];
    memset(e, 0, sizeof(*e));
    memcpy(e->module_name, payload.module_name, sizeof(e->module_name));
    memcpy(e->tier, payload.tier, sizeof(e->tier));
    memcpy(e->capabilities, payload.capabilities,
           strlen(payload.capabilities) + 1);
    memcpy(e->dependencies, payload.dependencies,
           strlen(payload.dependencies) + 1);
    e->enabled = payload.enabled;
    return 0;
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
