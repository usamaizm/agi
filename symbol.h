#ifndef SYMBOL_H
#define SYMBOL_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define SYMBOL_NAME_MAX 64
#define SYMBOL_KIND_MAX 32
#define SYMBOL_OWNER_MAX 32

typedef struct {
    char name[SYMBOL_NAME_MAX];
    char kind[SYMBOL_KIND_MAX];
    char owner_module[SYMBOL_OWNER_MAX];
    int exported;
    int resolved;
} SymbolDescriptor;

typedef struct {
    SymbolDescriptor current;
    int initialized;
} SymbolState;

void symbol_init(void* state);
void symbol_run(void* state);
void symbol_cleanup(void* state);

/* Records exactly: an empty/over-long name, kind, or owner
 * module is a no-op (never truncated into a collision).
 * The exported/resolved flags reset instead of carrying
 * over stale: defining a symbol neither exports nor
 * resolves it. */
void symbol_define(SymbolState* ss, const char* name, const char* kind, const char* owner_module);
/* Exactly 0/1 on a defined symbol; never coerced. */
void symbol_set_exported(SymbolState* ss, int exported);
void symbol_set_resolved(SymbolState* ss, int resolved);
const SymbolDescriptor* symbol_descriptor(SymbolState* ss);

/* Binary MSG_NOTIFY payload for symbol_handle_message
 * and symbols_handle_message: one producer-reported
 * symbol descriptor, recorded exactly; export and
 * resolution are the producer's assertions only. */
typedef struct {
    char name[SYMBOL_NAME_MAX];         /* nonempty, zero-padded */
    char kind[SYMBOL_KIND_MAX];         /* nonempty, zero-padded */
    char owner_module[SYMBOL_OWNER_MAX]; /* nonempty, zero-padded */
    int32_t exported;                   /* exactly 0/1 */
    int32_t resolved;                   /* exactly 0/1 */
} SymbolReportMsg;

/* Real handler (dummy-handler tranche 22): MSG_NOTIFY
 * SymbolReportMsg records the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int symbol_handle_message(const Message* msg);

SymbolState* symbol_module_state(void);
Module* symbol_module(void);

#endif
