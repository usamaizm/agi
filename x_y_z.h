#ifndef X_Y_Z_H
#define X_Y_Z_H

#include "module.h"
#include "port.h"
#include <stdint.h>

typedef struct {
    int x;
    int y;
    int z;
    int magnitude;
    int updates;
} XYZState;

void x_y_z_init(void* state);
void x_y_z_run(void* state);
void x_y_z_cleanup(void* state);

/* Records x/y/z exactly and derives magnitude exactly
 * (floor of the Euclidean norm) on set, not only after a
 * tick; a magnitude or update count that would overflow
 * is refused (state untouched) rather than wrapped.
 * Ticking updates nothing. */
void x_y_z_set(XYZState* xyzs, int x, int y, int z);
/* -1 on NULL instead of inventing a magnitude. */
int x_y_z_magnitude(XYZState* xyzs);

/* Binary MSG_NOTIFY payload: producer-reported state,
 * recorded exactly; nothing is updated by message.
 * magnitude must be the exact derived value and
 * updates >= 0. */
typedef struct {
    int32_t x;
    int32_t y;
    int32_t z;
    int32_t magnitude;
    int32_t updates;
} XYZReportMsg;

/* Real handler (dummy-handler tranche 34): MSG_NOTIFY
 * XYZReportMsg records the producer-reported state
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int x_y_z_handle_message(const Message* msg);

XYZState* x_y_z_module_state(void);
Module* x_y_z_module(void);

#endif
