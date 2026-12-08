#include "integer.h"

#include "context.h"

#include <stdint.h>

void integer_init(void *state) {
    IntegerState *integer = state;
    if (!integer) {
        return;
    }

    *integer = (IntegerState){
        .value = 0,
        .min = INT64_MIN,
        .max = INT64_MAX,
        .precision = 0,
        .overflow_count = 0,
        .flags = 0,
    };
}

void integer_run(void *state) {
    IntegerState *integer = state;
    if (integer && integer->overflow_count > 0) {
        context_add_penalty(0.1f, 0);
    }
}

void integer_cleanup(void *state) {
    (void)state;
}

void integer_set(IntegerState *integer, int64_t value) {
    if (!integer) {
        return;
    }
    if (value < integer->min) {
        integer->overflow_count++;
        value = integer->min;
    } else if (value > integer->max) {
        integer->overflow_count++;
        value = integer->max;
    }
    integer->value = value;
}

int64_t integer_get(IntegerState *integer) {
    return integer ? integer->value : 0;
}

void integer_add(IntegerState *integer, int64_t delta) {
    if (!integer) {
        return;
    }

    if (delta > 0 && integer->value > integer->max - delta) {
        integer->overflow_count++;
        integer->value = integer->max;
    } else if (delta < 0 && integer->value < integer->min - delta) {
        integer->overflow_count++;
        integer->value = integer->min;
    } else {
        integer->value += delta;
    }
}

void integer_multiply(IntegerState *integer, int64_t factor) {
    if (!integer) {
        return;
    }
    if (factor == 0 || integer->value == 0) {
        integer->value = 0;
        return;
    }

    const int64_t value = integer->value;
    const int64_t minimum = integer->min;
    const int64_t maximum = integer->max;
    int overflow = 0;

    if ((value == -1 && factor == minimum) ||
        (factor == -1 && value == minimum)) {
        overflow = 1;
    } else if (value > 0) {
        overflow = factor > 0
                       ? value > maximum / factor
                       : factor < minimum / value;
    } else {
        overflow = factor > 0
                       ? value < minimum / factor
                       : value < maximum / factor;
    }

    if (overflow) {
        integer->overflow_count++;
        integer->value = ((value < 0) == (factor < 0)) ? maximum : minimum;
        return;
    }

    integer->value = value * factor;
}

static IntegerState state = {0};

IntegerState *integer_module_state(void) {
    return &state;
}

Module *integer_module(void) {
    static Module module = {0};
    if (!module.name[0]) {
        module_create(&module, "integer", &state, integer_init, integer_run,
                      integer_cleanup);
    }
    return &module;
}
