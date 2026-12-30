#ifndef CAPABILITIES_H
#define CAPABILITIES_H

#include "module.h"
#include "registry.h"
#include <stdint.h>

/*
 * capabilities — the system's capability table.
 *
 * Split out of the former capability_registry module (2026-12-05
 * checkup): capabilities holds the capability entries — name, owning
 * module, risk level, enabled flag — and the capability vocabulary
 * (register/has/owner/set_enabled). Storage and the generic
 * register/lookup/enable mechanism live in registry (registry.h);
 * a capability's risk level is the registry entry's value.
 */

#define CAPABILITIES_MAX 128

typedef struct {
    char name[48];
    char module_name[32];
    int risk_level;
    int enabled;
} CapabilityEntry;

typedef struct {
    RegistryState registry;
} CapabilitiesState;

void capabilities_init(void* state);
void capabilities_run(void* state);
void capabilities_cleanup(void* state);

int capabilities_register(CapabilitiesState* c, const char* module_name, const char* capability, int risk_level);
int capabilities_has(CapabilitiesState* c, const char* capability);
const char* capabilities_owner(CapabilitiesState* c, const char* capability);
int capabilities_set_enabled(CapabilitiesState* c, const char* capability, int enabled);
int capabilities_count(CapabilitiesState* c);

/* Binary MSG_NOTIFY payload for capabilities_handle_message:
 * one producer-reported capability entry, appended exactly;
 * nothing is granted or enabled by message beyond the
 * report. name and module_name are nonempty zero-padded
 * text; risk_level is >= 0 as reported; enabled is exactly
 * 0 or 1. A duplicate capability name rejects. */
typedef struct {
    char name[48];        /* zero-padded */
    char module_name[32]; /* zero-padded */
    int32_t risk_level;   /* >= 0, as reported */
    int32_t enabled;      /* exactly 0 or 1 */
} CapabilitiesReportMsg;

/* Real handler (dummy-handler tranche 30): MSG_NOTIFY
 * CapabilitiesReportMsg appends the producer-reported entry
 * exactly. Unknown types and malformed payloads reject (-1)
 * with state untouched. */
#define CAPABILITIES_CMD_MAGIC 0x43415031u
typedef enum { CAPABILITIES_CMD_REGISTER=1, CAPABILITIES_CMD_SET_ENABLED=2, CAPABILITIES_CMD_QUERY=3 } CapabilitiesCmdOp;
typedef struct { uint32_t magic; int32_t op; char name[48]; char module_name[32]; int32_t risk_level; int32_t enabled; } CapabilitiesCmdMsg;
/* Tranche 6: MSG_REQUEST register/set-enabled/query invoking real APIs.
 * QUERY returns 0 only when present and enabled. Remote/bad reject. */
int capabilities_handle_message(const Message* msg);

CapabilitiesState* capabilities_module_state(void);
Module* capabilities_module(void);

#endif
