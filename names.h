#ifndef NAMES_H
#define NAMES_H

#include "module.h"
#include "port.h"

#define NAMES_MAX 32

typedef struct {
    char name[64];
    int value;
} NameEntry;

typedef struct {
    NameEntry entries[NAMES_MAX];
    int count;
    int last_found;
} NamesState;

void names_init(void* state);
void names_run(void* state);
void names_cleanup(void* state);

/* Append a name/value entry exactly. Empty or over-long names,
 * duplicates, and a full table reject (-1) with state
 * untouched; nothing is truncated or silently replaced. */
int names_add(NamesState* ns, const char* name, int value);
int names_find(NamesState* ns, const char* name);
int names_remove(NamesState* ns, const char* name);
void names_list(NamesState* ns, char* out, int max);

/* Binary MSG_NOTIFY payload for names_handle_message. */
typedef struct {
    char name[64]; /* nonempty, zero-padded */
    int value;     /* as reported */
} NamesMsg;

/* Real handler (dummy-handler tranche 9): MSG_NOTIFY NamesMsg
 * appends the entry exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int names_handle_message(const Message* msg);

NamesState* names_module_state(void);
Module* names_module(void);

#endif
