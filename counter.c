#include "counter.h"
#include "context.h"
#include <stdlib.h>

void counter_init(void* state) {
    CounterState* c = (CounterState*)state;
    c->count = 0;
    c->max = 100;
    c->wrap_enabled = 1;
}

void counter_run(void* state) {
    CounterState* c = (CounterState*)state;
    SystemContext* ctx = agi_context();
    if (!c || !ctx) return;
    if (rand() % 100 < 20) {
        counter_increment(c);
    }
    if (c->count > 0) {
        context_add_reward(0.03f, 0);
    }
}

void counter_cleanup(void* state) {
    (void)state;
}

void counter_increment(CounterState* cs) {
    if (!cs) return;
    if (cs->wrap_enabled && cs->count >= cs->max) {
        cs->count = 0;
    } else if (cs->count < cs->max) {
        cs->count++;
    }
}

void counter_decrement(CounterState* cs) {
    if (!cs) return;
    if (cs->wrap_enabled && cs->count <= 0) {
        cs->count = cs->max;
    } else if (cs->count > 0) {
        cs->count--;
    }
}

int counter_get(CounterState* cs) {
    return cs ? cs->count : 0;
}

static CounterState state = {0};

CounterState* counter_module_state(void) {
    return &state;
}

Module* counter_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "counter", &state, counter_init, counter_run, counter_cleanup);
    }
    return &m;
}
