#ifndef X_MACRO_H
#define X_MACRO_H

#include "module.h"
#include "port.h"

#define MAX_GENERATED_ENTRIES 32
#define MAX_ENTRY_TEXT 128

typedef struct {
    char entries[MAX_GENERATED_ENTRIES][MAX_ENTRY_TEXT];
    int entry_count;
    int expansion_count;
    char current_macro[64];
    char current_list[512];
} XMacroState;

void x_macro_init(void* state);
void x_macro_run(void* state);
void x_macro_cleanup(void* state);

/* Defines the entry list exactly: the macro name and
 * every entry must be nonempty and fit whole (never
 * truncated into a collision), and count must be in
 * 1..MAX_GENERATED_ENTRIES (never clamped). Any
 * rejection leaves state untouched. Ticking defines and
 * expands nothing. */
int x_macro_define(XMacroState* xs, const char* macro_name,
                   const char* entries[], int count);
/* Writes every entry plus the optional args suffix and a
 * newline, only when the whole expansion fits; a
 * too-small output is left untouched and uncounted, and
 * expanding with nothing defined rejects. */
int x_macro_expand(XMacroState* xs, const char* args, char* out,
                   int max_out);
/* -1 on NULL instead of inventing a count. */
int x_macro_count(XMacroState* xs);

/* Binary MSG_NOTIFY payload: one producer-reported entry,
 * appended exactly; nothing is defined or expanded by
 * message. macro_name/entry are nonempty zero-padded, a
 * report for a different macro than the recorded one
 * rejects, and a duplicate entry rejects instead of
 * double-counting. */
typedef struct {
    char macro_name[64];
    char entry[MAX_ENTRY_TEXT];
} XMacroReportMsg;

/* Real handler (dummy-handler tranche 34): MSG_NOTIFY
 * XMacroReportMsg appends the producer-reported entry
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int x_macro_handle_message(const Message* msg);

XMacroState* x_macro_module_state(void);
Module* x_macro_module(void);

#endif
