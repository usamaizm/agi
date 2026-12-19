#ifndef MACROS_H
#define MACROS_H

#include "macro.h"

#define MACRO_STRINGIFY(x) #x
#define MACRO_CONCAT(a, b) a ## b

#define MACROS_TABLE_MAX 64

typedef struct {
    MacroState table[MACROS_TABLE_MAX];
    int count;
    int last_lookup; /* index of last hit; -1 = none/miss */
} MacrosState;

/* Appends exactly (same validation as macro_define);
 * a duplicate name and a full table reject (-1) instead
 * of silently shadowing. Returns the entry index. */
int macros_add(MacrosState* ms, const char* name, const char* params, const char* body);
/* Exact-name lookup; a miss returns NULL and leaves
 * last_lookup at -1, never pointing at an unrelated entry. */
MacroState* macros_lookup(MacrosState* ms, const char* name);
/* Expands whole identifier tokens that exactly match a
 * defined macro name (never a prefix of a longer token).
 * Input or result that does not fit leaves out untouched
 * and counts no expansion; never truncated. */
void macros_expand_all(MacrosState* ms, const char* input, char* out, int max_out);

void macros_init(void* state);
void macros_run(void* state);
void macros_cleanup(void* state);

/* Real handler (dummy-handler tranche 25): MSG_NOTIFY
 * MacroReportMsg appends the producer-reported defined
 * macro exactly and expands nothing; a duplicate name and
 * a full table reject. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int macros_handle_message(const Message* msg);

MacrosState* macros_module_state(void);
Module* macros_module(void);

#endif
