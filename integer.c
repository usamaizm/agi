#include "integer.h"
#include "context.h"

void integer_init(void* state) {
    IntegerState* is = (IntegerState*)state;
    *is = (IntegerState){
        .value = 0L,
        .min = -9223372036854775807L - 1L,
        .max = 9223372036854775807L,
        .precision = 0,
        .overflow_count = 0,
        .flags = 0
    };
}

void integer_run(void* state) {
    IntegerState* is = (IntegerState*)state;
    if (!is) return;
    if (is->overflow_count > 0) {
        context_add_penalty(0.1f, 0);
    }
}

void integer_cleanup(void* state) {
    (void)state;
}

void integer_set(IntegerState* is, long val) {
    if (!is) return;
    if (val < is->min) {
        is->overflow_count++;
        val = is->min;
    } else if (val > is->max) {
        is->overflow_count++;
        val = is->max;
    }
    is->value = val;
}

long integer_get(IntegerState* is) {
    return is ? is->value : 0L;
}

void integer_add(IntegerState* is, long delta) {
    if (!is) return;
    if (delta > 0 && is->value > is->max - delta) {
        is->overflow_count++;
        is->value = is->max;
    } else if (delta < 0 && is->value < is->min - delta) {
        is->overflow_count++;
        is->value = is->min;
    } else {
        is->value += delta;
    }
}

void integer_multiply(IntegerState* is, long factor) {
    if (!is) return;
    if (factor == 0) {
        is->value = 0;
    } else if (is->value > is->max / factor) {
        is->overflow_count++;
        is->value = is->max;
    } else if (is->value < is->min / factor) {
        is->overflow_count++;
        is->value = is->min;
    } else {
        is->value *= factor;
    }
}

static IntegerState state = {0};

IntegerState* integer_module_state(void) {
    return &state;
}

Module* integer_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "integer", &state, integer_init, integer_run, integer_cleanup);
    }
    return &m;
}
