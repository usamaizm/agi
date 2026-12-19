#ifndef NAME_H
#define NAME_H

#include "module.h"
#include "port.h"

typedef struct {
    char text[64];
    int length;
    int hash;
    int flags;
} NameState;

void name_init(void* state);
void name_run(void* state);
void name_cleanup(void* state);

/* Record a name exactly. Empty or over-long text leaves state
 * untouched (never truncated into a collision). Length and
 * hash are computed from the recorded text. */
void name_set(NameState* n, const char* text);
void name_get(NameState* n, char* out, int max);
int name_compare(NameState* a, NameState* b);
int name_hash(NameState* n);

/* Binary MSG_NOTIFY payload for name_handle_message. */
typedef struct {
    char text[64]; /* nonempty, zero-padded */
    int flags;     /* >= 0, as reported */
} NameMsg;

/* Real handler (dummy-handler tranche 9): MSG_NOTIFY NameMsg
 * records the name and flags exactly. Unknown types and
 * malformed payloads reject (-1) with state untouched. */
int name_handle_message(const Message* msg);

NameState* name_module_state(void);
Module* name_module(void);

#endif
