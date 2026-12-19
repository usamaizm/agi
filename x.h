#ifndef X_H
#define X_H

#include "module.h"
#include "port.h"
#include <stdint.h>

typedef struct {
    int value;
    int calls;
    char label[32];
} XState;

void x_init(void* state);
void x_run(void* state);
void x_cleanup(void* state);

/* Records value exactly and counts the set exactly; a
 * count that would overflow is refused (state untouched)
 * rather than wrapped. Ticking counts nothing. */
void x_set(XState* xs, int value);
/* -1 on NULL instead of inventing a value. */
int x_get(XState* xs);

/* Binary MSG_NOTIFY payload: producer-reported state,
 * recorded exactly; nothing is set by message. calls
 * >= 0 and label is zero-padded (empty = unreported). */
typedef struct {
    int32_t value;
    int32_t calls;
    char label[32];
} XReportMsg;

/* Real handler (dummy-handler tranche 34): MSG_NOTIFY
 * XReportMsg records the producer-reported state exactly.
 * Unknown types and malformed payloads reject (-1) with
 * state untouched. */
int x_handle_message(const Message* msg);

XState* x_module_state(void);
Module* x_module(void);

#endif
