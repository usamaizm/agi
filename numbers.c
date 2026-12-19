#include "numbers.h"
#include <math.h>
#include <string.h>

static NumbersState state = {0};

static void set_op(NumbersState* ns, const char* op) {
    memset(ns->last_op, 0, sizeof(ns->last_op));
    memcpy(ns->last_op, op, strlen(op) + 1);
}

static int valid_state(const NumbersState* ns) {
    return ns && ns->count >= 0 && ns->count <= MAX_NUMBERS &&
           isfinite(ns->total);
}

void numbers_init(void* state_) {
    NumbersState* ns = (NumbersState*)state_;
    if (!ns) return;
    memset(ns, 0, sizeof(*ns));
    set_op(ns, "none");
}

void numbers_run(void* state_) {
    (void)state_;
}

void numbers_cleanup(void* state_) {
    NumbersState* ns = (NumbersState*)state_;
    if (ns) memset(ns, 0, sizeof(*ns));
}

int numbers_add(NumbersState* ns, float val) {
    if (!valid_state(ns) || ns->count >= MAX_NUMBERS ||
        !isfinite(val) || !isfinite(ns->total + val)) {
        return -1;
    }
    ns->values[ns->count] = val;
    ns->total += val;
    set_op(ns, "add");
    return ns->count++;
}

float numbers_get(NumbersState* ns, int index) {
    if (!valid_state(ns) || index < 0 || index >= ns->count) {
        return NAN;
    }
    return ns->values[index];
}

float numbers_sum(NumbersState* ns) {
    if (!valid_state(ns)) return NAN;
    float s = 0.0f;
    for (int i = 0; i < ns->count; i++) {
        s += ns->values[i];
    }
    ns->total = s;
    set_op(ns, "sum");
    return s;
}

float numbers_avg(NumbersState* ns) {
    if (!valid_state(ns) || ns->count == 0) return NAN;
    float avg = numbers_sum(ns) / (float)ns->count;
    set_op(ns, "avg");
    return avg;
}

float numbers_min(NumbersState* ns) {
    if (!valid_state(ns) || ns->count == 0) return NAN;
    float m = ns->values[0];
    for (int i = 1; i < ns->count; i++) {
        if (ns->values[i] < m) m = ns->values[i];
    }
    set_op(ns, "min");
    return m;
}

float numbers_max(NumbersState* ns) {
    if (!valid_state(ns) || ns->count == 0) return NAN;
    float m = ns->values[0];
    for (int i = 1; i < ns->count; i++) {
        if (ns->values[i] > m) m = ns->values[i];
    }
    set_op(ns, "max");
    return m;
}

void numbers_clear(NumbersState* ns) {
    if (!ns) return;
    memset(ns->values, 0, sizeof(ns->values));
    ns->count = 0;
    ns->total = 0.0f;
    set_op(ns, "clear");
}

int numbers_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(NumbersAppendMsg)) {
        return -1;
    }
    NumbersAppendMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    return numbers_add(&state, payload.value) >= 0 ? 0 : -1;
}

NumbersState* numbers_module_state(void) {
    return &state;
}

Module* numbers_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "numbers", &state, numbers_init, numbers_run, numbers_cleanup);
    }
    return &m;
}
