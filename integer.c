#include "integer.h"

#include <limits.h>
#include <stdint.h>
#include <string.h>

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
    (void)state;
}

void integer_cleanup(void *state) {
    IntegerState *integer = state;
    if (integer) {
        memset(integer, 0, sizeof(*integer));
    }
}

static int valid_state(const IntegerState *integer) {
    return integer && integer->min <= integer->max &&
           integer->value >= integer->min &&
           integer->value <= integer->max &&
           integer->precision >= 0 && integer->overflow_count >= 0;
}

static void count_overflow(IntegerState *integer) {
    if (integer->overflow_count < INT_MAX) {
        integer->overflow_count++;
    }
}

void integer_set(IntegerState *integer, int64_t value) {
    if (!valid_state(integer)) {
        return;
    }
    if (value < integer->min) {
        count_overflow(integer);
        value = integer->min;
    } else if (value > integer->max) {
        count_overflow(integer);
        value = integer->max;
    }
    integer->value = value;
}

int64_t integer_get(IntegerState *integer) {
    return integer ? integer->value : 0;
}

void integer_add(IntegerState *integer, int64_t delta) {
    if (!valid_state(integer)) {
        return;
    }

    if (delta > 0 && integer->value > integer->max - delta) {
        count_overflow(integer);
        integer->value = integer->max;
    } else if (delta < 0 && integer->value < integer->min - delta) {
        count_overflow(integer);
        integer->value = integer->min;
    } else {
        integer->value += delta;
    }
}

void integer_multiply(IntegerState *integer, int64_t factor) {
    if (!valid_state(integer)) {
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
        count_overflow(integer);
        integer->value = ((value < 0) == (factor < 0)) ? maximum : minimum;
        return;
    }

    integer->value = value * factor;
}

static IntegerState state = {0};

int integer_handle_message(const Message *msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(IntegerReportMsg)) {
        return -1;
    }
    IntegerReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.min > payload.max || payload.value < payload.min ||
        payload.value > payload.max || payload.precision < 0 ||
        payload.overflow_count < 0) {
        return -1;
    }
    state.value = payload.value;
    state.min = payload.min;
    state.max = payload.max;
    state.precision = (int)payload.precision;
    state.overflow_count = (int)payload.overflow_count;
    state.flags = (int)payload.flags;
    return 0;
}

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
