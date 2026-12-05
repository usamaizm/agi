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

int health_checks_add(HealthChecksState* hs, const HealthCheckDescriptor* descriptor);
int health_checks_ok_count(HealthChecksState* hs);

HealthChecksState* health_checks_module_state(void);
Module* health_checks_module(void);

#endif

