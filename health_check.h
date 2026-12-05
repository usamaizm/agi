#ifndef HEALTH_CHECK_H
#define HEALTH_CHECK_H

#include "module.h"

typedef struct {
    char module_name[64];
    int ok;
    char message[128];
} HealthCheckDescriptor;

typedef struct {
    HealthCheckDescriptor current;
    int initialized;
} HealthCheckState;

void health_check_init(void* state);
void health_check_run(void* state);
void health_check_cleanup(void* state);

void health_check_define(HealthCheckState* hs, const char* module_name, int ok, const char* message);
const HealthCheckDescriptor* health_check_descriptor(HealthCheckState* hs);

HealthCheckState* health_check_module_state(void);
Module* health_check_module(void);

#endif

