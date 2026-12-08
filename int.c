#include "int.h"
#include <limits.h>
#include <string.h>
#include "context.h"

void int_init(void* state) {
    IntState* is = (IntState*)state;
    *is = (IntState){
        .value = 0,
        .min = INT_MIN,
        .max = INT_MAX,
        .overflow_count = 0
    };
    strncpy(is->label, "int", sizeof(is->label) - 1);
    is->label[sizeof(is->label) - 1] = '\0';
}

void int_run(void* state) {
    IntState* is = (IntState*)state;
    if (!is) return;
    if (is->overflow_count > 0) {
        context_add_penalty(0.1f, 0);
    }
}

void int_cleanup(void* state) {
    (void)state;
}

void int_set(IntState* is, int val) {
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

int int_get(IntState* is) {
    return is ? is->value : 0;
}

void int_add(IntState* is, int delta) {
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

void int_sub(IntState* is, int delta) {
    int_add(is, -delta);
}

void int_set_range(IntState* is, int min, int max) {
    if (!is || min > max) return;
    is->min = min;
    is->max = max;
    if (is->value < min) is->value = min;
    if (is->value > max) is->value = max;
}

static IntState int_state = {0};

IntState* int_module_state(void) {
    return &int_state;
}

Module* int_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "int", &int_state, int_init, int_run, int_cleanup);
    }
    return &m;
}
