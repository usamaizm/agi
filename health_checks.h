#ifndef HEALTH_CHECKS_H
#define HEALTH_CHECKS_H

#include "health_check.h"

#define HEALTH_CHECKS_MAX 256

typedef struct {
    HealthCheckDescriptor entries[HEALTH_CHECKS_MAX];
    int check_count;
    int ok_count;
    int fail_count;
} HealthChecksState;

void health_checks_init(void* state);
void health_checks_run(void* state);
void health_checks_cleanup(void* state);

/* Append a producer-reported check. Duplicate module names, a
 * full table, and malformed descriptors reject (-1) with state
 * untouched. ok/fail counts are exact immediately, not only
 * after a tick. Returns the entry index on success. */
int health_checks_add(HealthChecksState* hs, const HealthCheckDescriptor* descriptor);
int health_checks_ok_count(HealthChecksState* hs);

/* Real handler (dummy-handler tranche 8): MSG_NOTIFY
 * HealthCheckMsg appends the reported check exactly. Unknown
 * types, malformed payloads, duplicates, and a full table
 * reject (-1) with state untouched. */
int health_checks_handle_message(const Message* msg);

HealthChecksState* health_checks_module_state(void);
Module* health_checks_module(void);

#endif
