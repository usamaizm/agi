#include "counter.h"
#include <string.h>

static CounterState state = {0};

static int valid_counter(int count, int max, int wrap_enabled) {
    return max >= 0 && count >= 0 && count <= max &&
           (wrap_enabled == 0 || wrap_enabled == 1);
}

void counter_init(void* state_) {
    CounterState* c = (CounterState*)state_;
    /* No invented maximum or wrap policy: unreported is 0. */
    if (c) memset(c, 0, sizeof(*c));
}

void counter_run(void* state_) {
    (void)state_;
}

void counter_cleanup(void* state_) {
    CounterState* c = (CounterState*)state_;
    if (c) memset(c, 0, sizeof(*c));
}

void counter_increment(CounterState* cs) {
    if (!cs || !valid_counter(cs->count, cs->max, cs->wrap_enabled)) {
        return;
    }
    if (cs->count < cs->max) {
        cs->count++;
    } else if (cs->wrap_enabled) {
        cs->count = 0;
    }
}

void counter_decrement(CounterState* cs) {
    if (!cs || !valid_counter(cs->count, cs->max, cs->wrap_enabled)) {
        return;
    }
    if (cs->count > 0) {
        cs->count--;
    } else if (cs->wrap_enabled) {
        cs->count = cs->max;
    }
}

int counter_get(CounterState* cs) {
    return cs ? cs->count : 0;
}

int counter_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(CounterReportMsg)) {
        return -1;
    }
    CounterReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!valid_counter((int)payload.count, (int)payload.max,
                       (int)payload.wrap_enabled)) {
        return -1;
    }
    state.count = (int)payload.count;
    state.max = (int)payload.max;
    state.wrap_enabled = (int)payload.wrap_enabled;
    return 0;
}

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
