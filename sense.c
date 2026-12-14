#include "sense.h"
#include "module.h"
#include <stdio.h>
#include <time.h>

static SenseState sense_state = {0};
static Module m = {0};

void sense_init(void* state) {
    SenseState* s = (SenseState*)state;
    if (!s) return;
    s->value = 0.0f;
    s->timestamp = time(NULL);
}

void sense_run(void* state) {
    (void)state;
}

void sense_cleanup(void* state) {
    (void)state;
}

void sense_update_value(float value) {
    SenseState* s = sense_module_state();
    if (!s) return;
    s->value = value;
    s->timestamp = time(NULL);
}

SenseState* sense_module_state(void) {
    return &sense_state;
}

Module* sense_module(void) {
    static int initialized = 0;
    if (!initialized) {
        module_create(&m, "sense", &sense_state, sense_init, sense_run, sense_cleanup);
        initialized = 1;
    }
    return &m;
}
