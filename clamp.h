#ifndef CLAMP_H
#define CLAMP_H

#include "module.h"

typedef struct {
    int clamp_count;
    int last_lo;
    int last_hi;
    int last_val;
} ClampState;

void clamp_init(void* state);
void clamp_run(void* state);
void clamp_cleanup(void* state);

int clamp_int(int x, int lo, int hi);
float clamp_float(float x, float lo, float hi);

#define CLAMP(x, lo, hi) ({ \
    typeof(x) _x = (x); \
    typeof(lo) _lo = (lo); \
    typeof(hi) _hi = (hi); \
    _x < _lo ? _lo : _x > _hi ? _hi : _x; \
})

ClampState* clamp_module_state(void);
Module* clamp_module(void);

#endif
