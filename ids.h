#ifndef IDS_H
#define IDS_H

#include "module.h"
#include "port.h"

#define MAX_IDS 128

typedef struct {
    int issued_ids[MAX_IDS];
    int count;
    int max;
    int recycled_count;
} IdsState;

void ids_init(void* state);
void ids_run(void* state);
void ids_cleanup(void* state);

/* Issue the smallest positive id not currently recorded, or -1
 * when the table is full. A recycled id may be reissued only
 * after ids_recycle removed it. */
int ids_issue(IdsState* is);
void ids_recycle(IdsState* is, int id);
int ids_is_valid(IdsState* is, int id);
/* Number of ids currently recorded (recycled slots excluded). */
int ids_count(IdsState* is);

/* Binary MSG_NOTIFY payload for ids_handle_message: a
 * producer-reported id to record exactly. */
typedef struct {
    int id; /* > 0, not already recorded */
} IdsRecordMsg;

/* Real handler (dummy-handler tranche 9): MSG_NOTIFY
 * IdsRecordMsg records the reported id exactly. Duplicates, a
 * full table, unknown types, and malformed payloads reject (-1)
 * with state untouched. */
int ids_handle_message(const Message* msg);

IdsState* ids_module_state(void);
Module* ids_module(void);

#endif
