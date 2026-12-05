#ifndef MODULE_MANIFEST_H
#define MODULE_MANIFEST_H

#include "module.h"

#define MODULE_MANIFEST_MAX 256

typedef struct {
    char module_name[64];
    char tier[32];
    char capabilities[128];
    char dependencies[128];
    int enabled;
} ModuleManifestEntry;

typedef struct {
    ModuleManifestEntry entries[MODULE_MANIFEST_MAX];
    int entry_count;
} ModuleManifestState;

void module_manifest_init(void* state);
void module_manifest_run(void* state);
void module_manifest_cleanup(void* state);

int module_manifest_set(ModuleManifestState* mm, const char* module_name, const char* tier, const char* capabilities, const char* dependencies);
const ModuleManifestEntry* module_manifest_get(ModuleManifestState* mm, const char* module_name);
int module_manifest_count(ModuleManifestState* mm);

ModuleManifestState* module_manifest_module_state(void);
Module* module_manifest_module(void);

#endif

