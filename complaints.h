#ifndef COMPLAINTS_H
#define COMPLAINTS_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_COMPLAINTS 32
#define MAX_COMPLAINT_LENGTH 256

typedef struct {
    char text[MAX_COMPLAINT_LENGTH];
    int severity; /* 1-5 scale, as reported */
    time_t timestamp;
    int resolved;
} Complaint;

typedef struct {
    Complaint complaints[MAX_COMPLAINTS];
    int complaint_count;
    int unresolved_count;
} ComplaintsState;

void complaints_init(void* state);
void complaints_run(void* state);
void complaints_cleanup(void* state);

/* Append one complaint exactly, unresolved; returns its index
 * or -1. Severity outside 1..5 rejects instead of clamping to
 * a different severity; empty/over-long text and a full table
 * reject with state untouched. */
int complaints_add(ComplaintsState* cs, const char* text, int severity);
int complaints_resolve(ComplaintsState* cs, int index);
const Complaint* complaints_get_latest(ComplaintsState* cs);
void complaints_list_unresolved(ComplaintsState* cs);

/* Binary MSG_NOTIFY payload for complaints_handle_message. */
typedef struct {
    char text[232];     /* nonempty, zero-padded */
    int severity;       /* 1..5, as reported */
    int64_t timestamp;  /* >= 0, producer-reported seconds */
} ComplaintMsg;

/* Real handler (dummy-handler tranche 10): MSG_NOTIFY
 * ComplaintMsg appends the complaint exactly and unresolved —
 * nothing is resolved by message. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int complaints_handle_message(const Message* msg);

ComplaintsState* complaints_module_state(void);
Module* complaints_module(void);

#endif
