#ifndef X_Y_Z_T_H
#define X_Y_Z_T_H

#include "module.h"
#include "port.h"
#include <stdint.h>

typedef struct {
    int x;
    int y;
    int z;
    int t;
    int sum;
    int updates;
} XYZTState;

void x_y_z_t_init(void* state);
void x_y_z_t_run(void* state);
void x_y_z_t_cleanup(void* state);

/* Records x/y/z/t exactly and derives sum exactly on
 * set, not only after a tick; a sum or update count that
 * would overflow is refused (state untouched) rather
 * than wrapped. Ticking updates nothing. */
void x_y_z_t_set(XYZTState* xyzts, int x, int y, int z, int t);
/* -1 on NULL instead of inventing a sum. */
int x_y_z_t_sum(XYZTState* xyzts);

/* Binary MSG_NOTIFY payload: producer-reported state,
 * recorded exactly; nothing is updated by message. sum
 * must be the exact derived value and updates >= 0. */
typedef struct {
    int32_t x;
    int32_t y;
    int32_t z;
    int32_t t;
    int32_t sum;
    int32_t updates;
} XYZTReportMsg;

/* Real handler (dummy-handler tranche 34): MSG_NOTIFY
 * XYZTReportMsg records the producer-reported state
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int x_y_z_t_handle_message(const Message* msg);

XYZTState* x_y_z_t_module_state(void);
Module* x_y_z_t_module(void);

#endif
