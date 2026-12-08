#include "sleep.h"
#include <time.h>

void sleep_init(void* state) {
    SleepState* s = (SleepState*)state;
    s->sleep_depth = 0.0f;
    s->sleep_duration = 0.0f;
    s->rest_quality = 0.0f;
    s->is_asleep = 0;
    s->cycles_completed = 0;
}

void sleep_run(void* state) {
    SleepState* s = (SleepState*)state;
    if (!s->is_asleep) {
        s->sleep_depth *= 0.9f;
        return;
    }
    s->sleep_duration += 0.1f;
    if (s->sleep_duration < 90.0f) {
        s->sleep_depth += 0.01f;
        if (s->sleep_depth > 1.0f) s->sleep_depth = 1.0f;
    } else {
        s->sleep_depth -= 0.005f;
        if (s->sleep_depth < 0.3f) {
            s->cycles_completed++;
            s->sleep_duration = 0.0f;
        }
    }
    s->rest_quality += s->sleep_depth * 0.02f;
    if (s->rest_quality > 1.0f) s->rest_quality = 1.0f;
}

void sleep_cleanup(void* state) {
    (void)state;
}

void sleep_begin(SleepState* s) {
    if (!s) return;
    s->is_asleep = 1;
    s->sleep_depth = 0.1f;
    s->sleep_duration = 0.0f;
}

void sleep_end(SleepState* s) {
    if (!s) return;
    s->is_asleep = 0;
    s->sleep_depth = 0.0f;
}

float sleep_get_quality(SleepState* s) {
    return s ? s->rest_quality : 0.0f;
}

static SleepState state = {0};

SleepState* sleep_module_state(void) {
    return &state;
}

Module* sleep_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "sleep", &state, sleep_init, sleep_run, sleep_cleanup);
    }
    return &m;
}
