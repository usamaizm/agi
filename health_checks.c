#include "health_checks.h"
#include <string.h>

static HealthChecksState state = {0};

void health_checks_init(void* state_ptr) {
    HealthChecksState* hs = (HealthChecksState*)state_ptr;
    if (!hs) return;
    memset(hs, 0, sizeof(HealthChecksState));
}

void health_checks_run(void* state_ptr) {
    HealthChecksState* hs = (HealthChecksState*)state_ptr;
    if (!hs) return;
    hs->ok_count = 0;
    hs->fail_count = 0;
    for (int i = 0; i < hs->check_count; i++) {
        if (hs->entries[i].ok) hs->ok_count++;
        else hs->fail_count++;
    }
}

void health_checks_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int health_checks_add(HealthChecksState* hs, const HealthCheckDescriptor* descriptor) {
    if (!hs || !descriptor || hs->check_count >= HEALTH_CHECKS_MAX) return -1;
    hs->entries[hs->check_count] = *descriptor;
    return hs->check_count++;
}

int health_checks_ok_count(HealthChecksState* hs) {
    return hs ? hs->ok_count : 0;
}

HealthChecksState* health_checks_module_state(void) {
    return &state;
}

Module* health_checks_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "health_checks", &state, health_checks_init, health_checks_run, health_checks_cleanup);
    }
    return &m;
}

