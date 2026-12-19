#ifndef ID_H
#define ID_H

#include "module.h"
#include "port.h"

#define MAX_ID 2147483647

typedef struct {
    int next_id;
    int last_issued;
    char prefix[16];
    int issued_count;
} IdState;

void id_init(void* state);
void id_run(void* state);
void id_cleanup(void* state);

/* Issue the next id, or -1 when the id space is exhausted.
 * Issuing never wraps into a reused or negative id. */
int id_next(IdState* is);
int id_peek(IdState* is);
void id_reset(IdState* is);
/* Record a producer-reported prefix exactly. Empty or over-long
 * prefixes leave state untouched (never truncated). */
void id_set_prefix(IdState* is, const char* prefix);

/* Binary MSG_NOTIFY payload for id_handle_message. */
typedef struct {
    char prefix[16]; /* nonempty, zero-padded */
} IdPrefixMsg;

/* Real handler (dummy-handler tranche 9): MSG_NOTIFY IdPrefixMsg
 * records the prefix exactly; it issues no id. Unknown types and
 * malformed payloads reject (-1) with state untouched. */
int id_handle_message(const Message* msg);

IdState* id_module_state(void);
Module* id_module(void);

#endif
