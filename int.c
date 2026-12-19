#include "int.h"
#include <limits.h>
#include <string.h>

static IntState int_state = {0};

static int valid_label(const char* label, size_t size) {
    size_t i = 0;
    while (i < size && label[i] != '\0') i++;
    if (i == 0 || i == size) return 0;
    for (i++; i < size; i++) {
        if (label[i] != '\0') return 0;
    }
    return 1;
}

void int_init(void* state) {
    IntState* is = (IntState*)state;
    if (!is) return;
    *is = (IntState){
        .value = 0,
        .min = INT_MIN,
        .max = INT_MAX,
        .overflow_count = 0
    };
    memcpy(is->label, "int", sizeof("int"));
}

void int_run(void* state) {
    (void)state;
}

void int_cleanup(void* state) {
    IntState* is = (IntState*)state;
    if (is) memset(is, 0, sizeof(*is));
}

static int valid_state(const IntState* is) {
    return is && is->min <= is->max && is->value >= is->min &&
           is->value <= is->max && is->overflow_count >= 0;
}

static void count_overflow(IntState* is) {
    if (is->overflow_count < INT_MAX) is->overflow_count++;
}

void int_set(IntState* is, int val) {
    if (!valid_state(is)) return;
    if (val < is->min) {
        count_overflow(is);
        val = is->min;
    } else if (val > is->max) {
        count_overflow(is);
        val = is->max;
    }
    is->value = val;
}

int int_get(IntState* is) {
    return is ? is->value : 0;
}

void int_add(IntState* is, int delta) {
    if (!valid_state(is)) return;
    int64_t result = (int64_t)is->value + (int64_t)delta;
    if (result > is->max) {
        count_overflow(is);
        is->value = is->max;
    } else if (result < is->min) {
        count_overflow(is);
        is->value = is->min;
    } else {
        is->value = (int)result;
    }
}

void int_sub(IntState* is, int delta) {
    if (!valid_state(is)) return;
    /* int64 math: subtracting INT_MIN must not negate it. */
    int64_t result = (int64_t)is->value - (int64_t)delta;
    if (result > is->max) {
        count_overflow(is);
        is->value = is->max;
    } else if (result < is->min) {
        count_overflow(is);
        is->value = is->min;
    } else {
        is->value = (int)result;
    }
}

void int_set_range(IntState* is, int min, int max) {
    if (!valid_state(is) || min > max) return;
    if (is->value < min || is->value > max) return;
    is->min = min;
    is->max = max;
}

int int_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(IntReportMsg)) {
        return -1;
    }
    IntReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.min > payload.max || payload.value < payload.min ||
        payload.value > payload.max || payload.overflow_count < 0 ||
        !valid_label(payload.label, sizeof(payload.label))) {
        return -1;
    }
    int_state.value = (int)payload.value;
    int_state.min = (int)payload.min;
    int_state.max = (int)payload.max;
    int_state.overflow_count = (int)payload.overflow_count;
    memcpy(int_state.label, payload.label, sizeof(int_state.label));
    return 0;
}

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
