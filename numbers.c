#include "numbers.h"
#include <string.h>
#include <float.h>
#include "context.h"

void numbers_init(void* state) {
    NumbersState* ns = (NumbersState*)state;
    *ns = (NumbersState){
        .count = 0,
        .total = 0.0f
    };
    strncpy(ns->last_op, "none", sizeof(ns->last_op) - 1);
    ns->last_op[sizeof(ns->last_op) - 1] = '\0';
}

void numbers_run(void* state) {
    NumbersState* ns = (NumbersState*)state;
    if (!ns) return;
    if (ns->count > 0) {
        ns->total = 0.0f;
        for (int i = 0; i < ns->count; i++) {
            ns->total += ns->values[i];
        }
        context_add_reward(0.1f, 0);
    }
}

void numbers_cleanup(void* state) {
    (void)state;
}

int numbers_add(NumbersState* ns, float val) {
    if (!ns || ns->count >= MAX_NUMBERS) return -1;
    ns->values[ns->count] = val;
    ns->total += val;
    strncpy(ns->last_op, "add", sizeof(ns->last_op) - 1);
    ns->last_op[sizeof(ns->last_op) - 1] = '\0';
    return ns->count++;
}

float numbers_get(NumbersState* ns, int index) {
    if (!ns || index < 0 || index >= ns->count) return 0.0f;
    return ns->values[index];
}

float numbers_sum(NumbersState* ns) {
    if (!ns) return 0.0f;
    float s = 0.0f;
    for (int i = 0; i < ns->count; i++) {
        s += ns->values[i];
    }
    ns->total = s;
    strncpy(ns->last_op, "sum", sizeof(ns->last_op) - 1);
    ns->last_op[sizeof(ns->last_op) - 1] = '\0';
    return s;
}

float numbers_avg(NumbersState* ns) {
    if (!ns || ns->count == 0) return 0.0f;
    float s = numbers_sum(ns);
    strncpy(ns->last_op, "avg", sizeof(ns->last_op) - 1);
    ns->last_op[sizeof(ns->last_op) - 1] = '\0';
    return s / (float)ns->count;
}

float numbers_min(NumbersState* ns) {
    if (!ns || ns->count == 0) return 0.0f;
    float m = ns->values[0];
    for (int i = 1; i < ns->count; i++) {
        if (ns->values[i] < m) m = ns->values[i];
    }
    strncpy(ns->last_op, "min", sizeof(ns->last_op) - 1);
    ns->last_op[sizeof(ns->last_op) - 1] = '\0';
    return m;
}

float numbers_max(NumbersState* ns) {
    if (!ns || ns->count == 0) return 0.0f;
    float m = ns->values[0];
    for (int i = 1; i < ns->count; i++) {
        if (ns->values[i] > m) m = ns->values[i];
    }
    strncpy(ns->last_op, "max", sizeof(ns->last_op) - 1);
    ns->last_op[sizeof(ns->last_op) - 1] = '\0';
    return m;
}

void numbers_clear(NumbersState* ns) {
    if (!ns) return;
    memset(ns->values, 0, sizeof(ns->values));
    ns->count = 0;
    ns->total = 0.0f;
    strncpy(ns->last_op, "clear", sizeof(ns->last_op) - 1);
    ns->last_op[sizeof(ns->last_op) - 1] = '\0';
}

static NumbersState state = {0};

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
