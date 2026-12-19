#ifndef MODULE_MANIFEST_H
#define MODULE_MANIFEST_H

#include "module.h"
#include "port.h"
#include <stdint.h>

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

/* Binary MSG_NOTIFY payload for module_manifest_handle_message:
 * one producer-reported manifest entry, appended exactly;
 * nothing is enabled by message. module_name and tier are
 * nonempty zero-padded text; capabilities/dependencies are
 * zero-padded text (empty = unreported) bounded by the
 * message size — longer text remains recordable via the
 * explicit API. enabled is exactly 0 or 1. A duplicate
 * module_name rejects. */
typedef struct {
    char module_name[64];   /* zero-padded */
    char tier[32];          /* zero-padded */
    char capabilities[64];  /* zero-padded */
    char dependencies[64];  /* zero-padded */
    int32_t enabled;        /* exactly 0 or 1 */
} ModuleManifestReportMsg;

/* Real handler (dummy-handler tranche 30): MSG_NOTIFY
 * ModuleManifestReportMsg appends the producer-reported
 * entry exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int module_manifest_handle_message(const Message* msg);

ModuleManifestState* module_manifest_module_state(void);
Module* module_manifest_module(void);

#endif

