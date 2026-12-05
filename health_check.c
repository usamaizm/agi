#include "health_check.h"
#include "context.h"
#include "memory_safety.h"
#include <string.h>
#include <time.h>

static HealthCheckState state = {0};

void health_check_init(void* state_ptr) {
    HealthCheckState* hs = (HealthCheckState*)state_ptr;
    if (!hs) return;
    memset(hs, 0, sizeof(HealthCheckState));
}

void health_check_run(void* state_ptr) {
    HealthCheckState* hs = (HealthCheckState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!hs || !ctx) return;

    if (!hs->initialized) return;

    int was_ok = hs->current.ok;

    hs->current.ok = (hs->current.module_name[0] != '\0') ? 1 : 0;

    if (was_ok && !hs->current.ok) {
        emit_action(ctx, 2, 0.3f, 10);
    } else if (!was_ok && hs->current.ok) {
        emit_action(ctx, 1, 0.4f, 10);
    }

    if (hs->current.ok) {
        if (time(NULL) % 10 == 0) {
            emit_action(ctx, 1, 0.1f, 10);
        }
    }
}

void health_check_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void health_check_define(HealthCheckState* hs, const char* module_name, int ok, const char* message) {
    if (!hs || !module_name) return;
    strncpy(hs->current.module_name, module_name, sizeof(hs->current.module_name) - 1);
    hs->current.module_name[sizeof(hs->current.module_name) - 1] = '\0';
    hs->current.ok = ok ? 1 : 0;
    if (message) {
        strncpy(hs->current.message, message, sizeof(hs->current.message) - 1);
        hs->current.message[sizeof(hs->current.message) - 1] = '\0';
    } else {
        hs->current.message[0] = '\0';
    }
    hs->initialized = 1;
}

const HealthCheckDescriptor* health_check_descriptor(HealthCheckState* hs) {
    if (!hs || !hs->initialized) return NULL;
    return &hs->current;
}

HealthCheckState* health_check_module_state(void) {
    return &state;
}

Module* health_check_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "health_check", &state, health_check_init, health_check_run, health_check_cleanup);
    }
    return &m;
}

