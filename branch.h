#ifndef BRANCH_H
#define BRANCH_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#ifdef __GNUC__
#define likely(x) __builtin_expect(!!(x), 1)
#define unlikely(x) __builtin_expect(!!(x), 0)
#else
#define likely(x) (x)
#define unlikely(x) (x)
#endif

typedef struct {
    int taken_count;
    int not_taken_count;
    /* Taken fraction of recorded outcomes, exact after
     * every record; -1 while no outcome is reported. */
    float prediction_accuracy;
    int last_hint; /* -1 unreported, 1 taken, 0 not taken */
} BranchState;

void branch_init(void* state);
void branch_run(void* state);
void branch_cleanup(void* state);

void branch_taken(BranchState* bs);
void branch_not_taken(BranchState* bs);
/* Taken fraction, or -1 when unreported (no outcomes). */
float branch_accuracy(BranchState* bs);

/* Binary MSG_NOTIFY payload for branch_handle_message:
 * producer-reported outcome counts, recorded exactly;
 * no branch is predicted or taken by message. */
typedef struct {
    int32_t taken_count;     /* >= 0, as reported */
    int32_t not_taken_count; /* >= 0, as reported */
    int32_t last_hint;       /* -1 none, 1 taken, 0 not taken */
} BranchReportMsg;

/* Real handler (dummy-handler tranche 27): MSG_NOTIFY
 * BranchReportMsg records the producer-reported counts
 * exactly and derives the taken fraction from them.
 * Unknown types and malformed payloads reject (-1) with
 * state untouched. */
int branch_handle_message(const Message* msg);

BranchState* branch_module_state(void);
Module* branch_module(void);

#endif
