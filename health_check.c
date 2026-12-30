/*
 * health_check.c — one producer-reported check, recorded exactly.
 * Ticking never overwrites the reported ok flag.
 */
#include "health_check.h"
#include "memory_safety.h"
#include <string.h>

static HealthCheckState state = {0};

void health_check_init(void* state_ptr) {
    HealthCheckState* hs = (HealthCheckState*)state_ptr;
    if (!hs) return;
    memset(hs, 0, sizeof(HealthCheckState));
}

void health_check_run(void* state_ptr) {
    /* The reported descriptor stands until a producer replaces it. */
    (void)state_ptr;
}

void health_check_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void health_check_define(HealthCheckState* hs, const char* module_name, int ok, const char* message) {
    if (!hs || !module_name || !module_name[0] ||
        strlen(module_name) >= sizeof(hs->current.module_name) ||
        (message && strlen(message) >= sizeof(hs->current.message))) {
        return; /* never truncated into a different check */
    }
    memset(&hs->current, 0, sizeof(hs->current));
    safe_strcpy(hs->current.module_name, module_name,
                sizeof(hs->current.module_name));
    hs->current.ok = ok ? 1 : 0;
    if (message) safe_strcpy(hs->current.message, message,
                             sizeof(hs->current.message));
    hs->initialized = 1;
}

const HealthCheckDescriptor* health_check_descriptor(HealthCheckState* hs) {
    if (!hs || !hs->initialized) return NULL;
    return &hs->current;
}

/* Zero-padded fixed field: NUL-terminated, all padding after the
 * terminator is zero; empty allowed only where stated. */
static int health_check_padded_field(const char* field, size_t size,
                                     int allow_empty) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == size || (len == 0 && !allow_empty)) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

int health_check_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(HealthCheckMsg)) {
        return -1;
    }
    HealthCheckMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!health_check_padded_field(payload.module_name,
                                   sizeof(payload.module_name), 0) ||
        !health_check_padded_field(payload.message,
                                   sizeof(payload.message), 1) ||
        (payload.ok != 0 && payload.ok != 1)) {
        return -1;
    }
    health_check_define(&state, payload.module_name, (int)payload.ok,
                        payload.message);
    const HealthCheckDescriptor* current = health_check_descriptor(&state);
    return current &&
                   strcmp(current->module_name, payload.module_name) == 0 &&
                   current->ok == (int)payload.ok &&
                   strcmp(current->message, payload.message) == 0
               ? 0 : -1;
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
