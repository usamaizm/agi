#ifndef REGISTRY_H
#define REGISTRY_H

#include "module.h"
#include "port.h"
#include <stdint.h>

/*
 * registry — generic named-entry registry mechanism.
 *
 * A flat table of named entries, each with an owner string, an integer
 * value, and an enabled flag. This is the generic register/lookup/enable
 * mechanism split out of the former capability_registry module
 * (2026-12-05 checkup): domain modules such as capabilities keep their
 * own policy and vocabulary on top of this mechanism. module_registry
 * keeps its separate, module-specific job and is not built on this.
 */

#define REGISTRY_MAX_ENTRIES 128
#define REGISTRY_NAME_MAX 48
#define REGISTRY_OWNER_MAX 32

typedef struct {
    char name[REGISTRY_NAME_MAX];
    char owner[REGISTRY_OWNER_MAX];
    int value;
    int enabled;
} RegistryEntry;

typedef struct {
    RegistryEntry entries[REGISTRY_MAX_ENTRIES];
    int entry_count;
    int duplicate_count;
} RegistryState;

void registry_init(void* state);
void registry_run(void* state);
void registry_cleanup(void* state);

/* Register name+owner with a value. Re-registering the same name+owner
 * returns the existing index and counts as a duplicate. Returns the
 * entry index, or -1 on bad input / full table. */
int registry_register(RegistryState* r, const char* name, const char* owner, int value);
const RegistryEntry* registry_lookup(RegistryState* r, const char* name);
int registry_has(RegistryState* r, const char* name);          /* 1 if present and enabled */
const char* registry_owner(RegistryState* r, const char* name);
int registry_set_enabled(RegistryState* r, const char* name, int enabled);
int registry_count(RegistryState* r);

/* Binary MSG_NOTIFY payload for registry_handle_message: one
 * producer-reported entry, appended exactly; nothing is
 * registered or enabled by message beyond the report. name
 * and owner are nonempty zero-padded text; enabled is
 * exactly 0 or 1. A duplicate name+owner rejects (the
 * explicit API's documented duplicate counting is not
 * invoked by message). */
typedef struct {
    char name[REGISTRY_NAME_MAX];   /* zero-padded */
    char owner[REGISTRY_OWNER_MAX]; /* zero-padded */
    int32_t value;                  /* as reported */
    int32_t enabled;                /* exactly 0 or 1 */
} RegistryReportMsg;

/* Real handler (dummy-handler tranche 30): MSG_NOTIFY
 * RegistryReportMsg appends the producer-reported entry
 * exactly. Unknown types and malformed payloads reject (-1)
 * with state untouched. */
#define REGISTRY_CMD_MAGIC 0x52454731u
typedef enum { REGISTRY_CMD_REGISTER=1, REGISTRY_CMD_SET_ENABLED=2, REGISTRY_CMD_QUERY=3 } RegistryCmdOp;
typedef struct { uint32_t magic; int32_t op; char name[48]; char owner[32]; int32_t value; int32_t enabled; } RegistryCmdMsg;
/* Tranche 6: MSG_REQUEST register/set-enabled/query; QUERY 0 only present+enabled. */
int registry_handle_message(const Message* msg);

RegistryState* registry_module_state(void);
Module* registry_module(void);

#endif
