#include "improve.h"
#include <time.h>

void improve_init(void* state) {
    ImproveState* is = (ImproveState*)state;
    is->improvement_rate = 0.1f;
    is->skill_level = 0.0f;
    is->practice_count = 0;
    is->last_improvement = 0.0f;
}

void improve_run(void* state) {
    ImproveState* is = (ImproveState*)state;
    if (is->practice_count > 0) {
        is->improvement_rate *= 0.999f;
        if (is->improvement_rate < 0.01f) is->improvement_rate = 0.01f;
    }
}

void improve_cleanup(void* state) {
    (void)state;
}

void improve_practice(ImproveState* is) {
    if (!is) return;
    is->practice_count++;
    float gain = is->improvement_rate * (1.0f - is->skill_level);
    is->skill_level += gain;
    if (is->skill_level > 1.0f) is->skill_level = 1.0f;
    is->last_improvement = (float)time(NULL);
    is->improvement_rate *= 0.99f;
}

float improve_get_skill(ImproveState* is) {
    return is ? is->skill_level : 0.0f;
}

float improve_get_rate(ImproveState* is) {
    return is ? is->improvement_rate : 0.0f;
}

static ImproveState state = {0};

ImproveState* improve_module_state(void) {
    return &state;
}

Module* improve_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "improve", &state, improve_init, improve_run, improve_cleanup);
    }
    return &m;
}
