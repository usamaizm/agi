#ifndef UNUSED_H
#define UNUSED_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#ifdef __GNUC__
#define UNUSED __attribute__((unused))
#define USED   __attribute__((used))
#else
#define UNUSED
#define USED
#endif

typedef struct {
    int unreferenced_count;
    int referenced_count;
    /* Exact sum of the two counts above. */
    int total_decls;
    /* Last reported declaration label; empty while
     * total_decls is 0. */
    char last_label[64];
} UnusedState;

void unused_init(void* state);
void unused_run(void* state);
void unused_cleanup(void* state);

/* Pure doubling, saturated at INT_MAX/INT_MIN instead
 * of overflowing. Counts nothing. */
int unused_referenced_fn(int x);

/* Binary MSG_NOTIFY payload for unused_handle_message:
 * producer-reported declaration totals, recorded
 * exactly; nothing is declared or referenced by
 * message. Counts are >= 0 with total_decls the exact
 * sum; last_label is nonempty zero-padded text, empty
 * only while total_decls is 0. */
typedef struct {
    int32_t unreferenced_count; /* >= 0, as reported */
    int32_t referenced_count;   /* >= 0, as reported */
    int32_t total_decls;        /* exact sum */
    char last_label[64];        /* zero-padded */
} UnusedReportMsg;

/* Real handler (dummy-handler tranche 29): MSG_NOTIFY
 * UnusedReportMsg records the producer-reported state
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int unused_handle_message(const Message* msg);

UnusedState* unused_module_state(void);
Module* unused_module(void);

#endif
