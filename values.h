#ifndef VALUES_H
#define VALUES_H

#include "module.h"
#include "port.h"
#include <stdint.h>

/* Standard C11 named views over the same two integer slots. */
typedef struct {
    union {
        struct { int a; int b; } ab;
        struct { int x; int y; } xy;
        int raw[2];
    } value;
    int last_access; /* -1 none, 0 ab, 1 xy */
} ValuesState;

void values_init(void* state);
void values_run(void* state);
void values_cleanup(void* state);
int values_set_ab(ValuesState* as, int a, int b);
int values_set_xy(ValuesState* as, int x, int y);
/* -1 on NULL/bad index, indistinguishable from a
 * stored -1 (signature has no error channel). */
int values_get_raw(ValuesState* as, int index);

/* Binary MSG_NOTIFY payload for values_handle_message:
 * producer-reported slots, recorded exactly; nothing
 * is set by message. last_access -1 carries a == b
 * == 0. */
typedef struct {
    int32_t a;           /* as reported */
    int32_t b;           /* as reported */
    int32_t last_access; /* -1 none, 0 ab, 1 xy */
} ValuesReportMsg;

/* Real handler (dummy-handler tranche 28): MSG_NOTIFY
 * ValuesReportMsg records the producer-reported slots
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int values_handle_message(const Message* msg);

ValuesState* values_module_state(void);
Module* values_module(void);

#endif
