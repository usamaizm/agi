#ifndef X_MACROS_MODULE_H
#define X_MACROS_MODULE_H

/*
 * x_macros_module.h — the x_macros module's own API.
 *
 * x_macros.h is the MODULE_ENTRY registry list, so the
 * module state and handler declarations live here
 * instead. The module reports the declared module list;
 * it registers nothing itself.
 */

#include "module.h"
#include "port.h"
#include <stdint.h>

/* Sized for the full declared list (269 entries), so a
 * generated list is never silently truncated. */
#define X_MACROS_LAST_LIST_MAX 16384

typedef struct {
    int module_count;
    int list_generated;
    char last_list[X_MACROS_LAST_LIST_MAX];
} XMacrosState;

void x_macros_init(void* state);
void x_macros_run(void* state);
void x_macros_cleanup(void* state);

/* Binary MSG_NOTIFY payload: a totals-only assertion
 * against the live x_macros state. module_count and
 * declared_count (the compiled MODULE_ENTRY count),
 * list_generated (exactly 0/1), and last_list_len must
 * match current state exactly; a report claiming a
 * different declared total rejects untouched. Nothing
 * is generated or registered by message: generating the
 * list stays the explicit x_macros_run path. */
typedef struct {
    int64_t module_count;
    int64_t declared_count;
    int64_t last_list_len;
    int32_t list_generated;
} XMacrosReportMsg;

/* Real handler (dummy-handler tranche 43): MSG_NOTIFY
 * XMacrosReportMsg validates the producer-reported
 * totals. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
#define X_MACROS_CMD_MAGIC 0x584d4331u
typedef enum { X_MACROS_CMD_GENERATE=1 } XMacrosCmdOp;
typedef struct { uint32_t magic; int32_t op; } XMacrosCmdMsg;
/* MSG_REQUEST command payload (handler tranche 1): typed, magic-checked,
 * fail-closed; invokes the real API, state untouched on reject.
 * MSG_NOTIFY report-sync above is retained as consistency check. */
int x_macros_handle_message(const Message* msg);

XMacrosState* x_macros_module_state(void);
Module* x_macros_module(void);

#endif
