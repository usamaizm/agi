#ifndef SYMBOLS_H
#define SYMBOLS_H

#include "symbol.h"

#define SYMBOLS_MAX 512

typedef struct {
    SymbolDescriptor entries[SYMBOLS_MAX];
    int symbol_count;
    int unresolved_count;
} SymbolsState;

void symbols_init(void* state);
void symbols_run(void* state);
void symbols_cleanup(void* state);

/* Appends exactly: an invalid descriptor, a duplicate
 * name, and a full table reject (-1) instead of silently
 * replacing an entry; unresolved_count is exact on
 * append. */
int symbols_add(SymbolsState* ss, const SymbolDescriptor* descriptor);
const SymbolDescriptor* symbols_find(SymbolsState* ss, const char* name);
/* Exactly 0/1 on a recorded symbol; an unknown name or a
 * non-0/1 flag rejects (-1), never coerced, and
 * unresolved_count stays exact. */
int symbols_set_resolved(SymbolsState* ss, const char* name, int resolved);
int symbols_count(SymbolsState* ss);

/* Real handler (dummy-handler tranche 22): MSG_NOTIFY
 * SymbolReportMsg appends the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int symbols_handle_message(const Message* msg);

SymbolsState* symbols_module_state(void);
Module* symbols_module(void);

#endif
