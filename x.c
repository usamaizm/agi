#include "x.h"
#include <stdio.h>
#include <string.h>

void x_init(void* state) {
    XState* xs = (XState*)state;
    xs->value = 0;
    xs->calls = 0;
    strncpy(xs->label, "x", sizeof(xs->label) - 1);
    xs->label[sizeof(xs->label) - 1] = '\0';
}

void x_run(void* state) {
    XState* xs = (XState*)state;
    xs->calls++;
}

void x_cleanup(void* state) {
    (void)state;
}

void x_set(XState* xs, int value) {
    if (xs) xs->value = value;
}

int x_get(XState* xs) {
    return xs ? xs->value : 0;
}

static XState x_state = {0};

XState* x_module_state(void) {
    return &x_state;
}

Module* x_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "x", &x_state, x_init, x_run, x_cleanup);
    }
    return &m;
}
