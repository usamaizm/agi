/*
 * health_checks.c — producer-reported checks, recorded exactly.
 * Counts are exact on append, not only after a tick; duplicates
 * reject instead of stacking.
 */
#include "health_checks.h"
#include "memory_safety.h"
#include <string.h>

static HealthChecksState state = {0};

void health_checks_init(void* state_ptr) {
    HealthChecksState* hs = (HealthChecksState*)state_ptr;
    if (!hs) return;
    memset(hs, 0, sizeof(HealthChecksState));
}

static int health_checks_count_valid(const HealthChecksState* hs) {
    return hs && hs->check_count >= 0 &&
           hs->check_count <= HEALTH_CHECKS_MAX;
}

static void health_checks_recount(HealthChecksState* hs) {
    hs->ok_count = 0;
    hs->fail_count = 0;
    for (int i = 0; i < hs->check_count; i++) {
        if (hs->entries[i].ok) hs->ok_count++;
        else hs->fail_count++;
    }
}

void health_checks_run(void* state_ptr) {
    HealthChecksState* hs = (HealthChecksState*)state_ptr;
    if (!health_checks_count_valid(hs)) return;
    /* Exact recount of reported entries; nothing is inferred. */
    health_checks_recount(hs);
}

void health_checks_cleanup(void* state_ptr) {
    (void)state_ptr;
}

/* Terminated within its field; nonempty where stated. */
static int health_checks_field_valid(const char* field, size_t size,
                                     int allow_empty) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    return len < size && (allow_empty || len > 0);
}

int health_checks_add(HealthChecksState* hs, const HealthCheckDescriptor* descriptor) {
    if (!health_checks_count_valid(hs) || !descriptor ||
        hs->check_count >= HEALTH_CHECKS_MAX ||
        !health_checks_field_valid(descriptor->module_name,
                                   sizeof(descriptor->module_name), 0) ||
        !health_checks_field_valid(descriptor->message,
                                   sizeof(descriptor->message), 1) ||
        (descriptor->ok != 0 && descriptor->ok != 1)) {
        return -1;
    }
    for (int i = 0; i < hs->check_count; i++) {
        if (strcmp(hs->entries[i].module_name,
                   descriptor->module_name) == 0) {
            return -1; /* duplicate: state untouched */
        }
    }
    int index = hs->check_count;
    memset(&hs->entries[index], 0, sizeof(hs->entries[index]));
    safe_strcpy(hs->entries[index].module_name, descriptor->module_name,
                sizeof(hs->entries[index].module_name));
    hs->entries[index].ok = descriptor->ok;
    safe_strcpy(hs->entries[index].message, descriptor->message,
                sizeof(hs->entries[index].message));
    hs->check_count++;
    health_checks_recount(hs);
    return index;
}

int health_checks_ok_count(HealthChecksState* hs) {
    if (!health_checks_count_valid(hs)) return 0;
    int ok = 0;
    for (int i = 0; i < hs->check_count; i++) {
        if (hs->entries[i].ok) ok++;
    }
    return ok;
}

/* Zero-padded fixed field: NUL-terminated, all padding after the
 * terminator is zero; empty allowed only where stated. */
static int health_checks_padded_field(const char* field, size_t size,
                                      int allow_empty) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == size || (len == 0 && !allow_empty)) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

int health_checks_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(HealthCheckMsg)) {
        return -1;
    }
    HealthCheckMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!health_checks_padded_field(payload.module_name,
                                    sizeof(payload.module_name), 0) ||
        !health_checks_padded_field(payload.message,
                                    sizeof(payload.message), 1) ||
        (payload.ok != 0 && payload.ok != 1)) {
        return -1;
    }
    HealthCheckDescriptor descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    safe_strcpy(descriptor.module_name, payload.module_name,
                sizeof(descriptor.module_name));
    descriptor.ok = (int)payload.ok;
    safe_strcpy(descriptor.message, payload.message, sizeof(descriptor.message));
    return health_checks_add(&state, &descriptor) >= 0 ? 0 : -1;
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
