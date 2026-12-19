#ifndef CLAMP_H
#define CLAMP_H

#include "module.h"
#include "port.h"
#include <stdint.h>

typedef struct {
    int clamp_count;
    int last_lo;
    int last_hi;
    int last_val;
    float last_lo_f;
    float last_hi_f;
    float last_val_f;
} ClampState;

void clamp_init(void* state);
void clamp_run(void* state);
void clamp_cleanup(void* state);

/* Clamp exactly into lo..hi and record the operation.
 * An invalid range (lo > hi) or a non-finite float input
 * is not clamped and not recorded: x returns unchanged. */
int clamp_int(int x, int lo, int hi);
float clamp_float(float x, float lo, float hi);

#define CLAMP(x, lo, hi) ({ \
    typeof(x) _x = (x); \
    typeof(lo) _lo = (lo); \
    typeof(hi) _hi = (hi); \
    _x < _lo ? _lo : _x > _hi ? _hi : _x; \
})

/* Binary MSG_NOTIFY payload for clamp_handle_message:
 * one producer-reported clamp operation. */
typedef struct {
    int32_t lo;     /* <= hi */
    int32_t hi;
    int32_t val;
    int32_t result; /* exactly clamp(val, lo, hi) */
} ClampReportMsg;

/* Real handler (dummy-handler tranche 16): MSG_NOTIFY
 * ClampReportMsg records one producer-reported clamp
 * operation exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int clamp_handle_message(const Message* msg);

ClampState* clamp_module_state(void);
Module* clamp_module(void);

#endif
