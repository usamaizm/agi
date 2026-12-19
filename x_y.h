#ifndef X_Y_H
#define X_Y_H

#include "module.h"
#include "port.h"
#include <stdint.h>

typedef struct {
    int x;
    int y;
    int sum;
    int product;
    int updates;
} XYState;

void x_y_init(void* state);
void x_y_run(void* state);
void x_y_cleanup(void* state);

/* Records x/y exactly and derives sum/product exactly on
 * set, not only after a tick; a sum, product, or update
 * count that would overflow is refused (state untouched)
 * rather than wrapped. Ticking updates nothing. */
void x_y_set(XYState* xys, int x, int y);
/* -1 on NULL instead of inventing a result. */
int x_y_sum(XYState* xys);
int x_y_product(XYState* xys);

/* Binary MSG_NOTIFY payload: producer-reported state,
 * recorded exactly; nothing is updated by message.
 * sum/product must be the exact derived values and
 * updates >= 0. */
typedef struct {
    int32_t x;
    int32_t y;
    int32_t sum;
    int32_t product;
    int32_t updates;
} XYReportMsg;

/* Real handler (dummy-handler tranche 34): MSG_NOTIFY
 * XYReportMsg records the producer-reported state exactly.
 * Unknown types and malformed payloads reject (-1) with
 * state untouched. */
int x_y_handle_message(const Message* msg);

XYState* x_y_module_state(void);
Module* x_y_module(void);

#endif
