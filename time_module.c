#include "time_module.h"
#include <stdio.h>
#include <time.h>

static TimeState time_state = {0};

void time_module_init(void* state) {
    TimeState* t = (TimeState*)state;
    t->start_time = time(NULL);
    t->current_time = t->start_time;
    t->tick_count = 0;
    t->speed_factor = 1.0f;
}

void time_module_run(void* state) {
    TimeState* t = (TimeState*)state;
    if (!t) return;
    t->tick_count++;
    t->current_time = time(NULL);
}

void time_module_cleanup(void* state) {
    TimeState* t = (TimeState*)state;
    if (t) {
        printf("[Time] Ran %d ticks\n", t->tick_count);
    }
}

time_t time_module_get_time(TimeState* t) {
    return t ? t->current_time : 0;
}

void time_module_set_speed(TimeState* t, float factor) {
    if (t) t->speed_factor = factor;
}

TimeState* time_module_module_state(void) {
    return &time_state;
}

Module* time_module_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "time", &time_state,
                     time_module_init, time_module_run, time_module_cleanup);
    }
    return &m;
}
