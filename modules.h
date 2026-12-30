#ifndef MODULES_H
#define MODULES_H

#include "module.h"
#include "module_registry.h"
#include "port.h"
#include <stdint.h>

#define MAX_MODULES 128

typedef enum {
    MOD_STATE_INIT,
    MOD_STATE_RUNNING,
    MOD_STATE_IDLE,
    MOD_STATE_ERROR,
    MOD_STATE_CLEANUP
} ModuleState;

typedef struct {
    char name[32];
    ModuleState state;
    long last_run;
    long run_count;
    float cpu_time;
    int priority;
} RegisteredModule;

typedef struct {
    RegisteredModule modules[MAX_MODULES];
    int module_count;
    char last_loaded[32];
    int auto_discovery;
} ModulesState;

void modules_init(void* state);
void modules_run(void* state);
void modules_cleanup(void* state);

int modules_register(ModulesState* m, const char* name, int priority);
int modules_unregister(ModulesState* m, const char* name);
ModuleState modules_get_state(ModulesState* m, const char* name);
void modules_list_all(ModulesState* m);

void modules_register_all(void);

/* Binary MSG_NOTIFY payload: a totals-only assertion
 * against the live modules table. Every field, including
 * last_loaded (zero-padded) and auto_discovery (exactly
 * 0/1), must match current state exactly; a report
 * claiming different registry totals rejects untouched.
 * No registration is ever accepted by message:
 * registering and unregistering stay the explicit
 * modules_* paths, and the kernel registry is never
 * touched here. */
typedef struct {
    int64_t module_count;
    int32_t auto_discovery;
    char last_loaded[32];
} ModulesReportMsg;

/* Real handler (dummy-handler tranche 43): MSG_NOTIFY
 * ModulesReportMsg validates the producer-reported
 * totals. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
#define MODULES_CMD_MAGIC 0x4d4f4431u
typedef enum { MODULES_CMD_REGISTER=1, MODULES_CMD_UNREGISTER=2 } ModulesCmdOp;
typedef struct { uint32_t magic; int32_t op; char name[32]; int32_t priority; } ModulesCmdMsg;
/* MSG_REQUEST command payload (handler tranche 1): typed, magic-checked,
 * fail-closed; invokes the real API, state untouched on reject.
 * MSG_NOTIFY report-sync above is retained as consistency check. */
int modules_handle_message(const Message* msg);

ModulesState* modules_module_state(void);
Module* modules_get_module(void);

#endif
