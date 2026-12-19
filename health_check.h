#ifndef HEALTH_CHECK_H
#define HEALTH_CHECK_H

#include "module.h"
#include "port.h"
#include <stdint.h>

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

/* Record a producer-reported check exactly. Empty or over-long
 * module names and over-long messages leave state untouched
 * (never truncated); ok is stored as reported (0/1). */
void health_check_define(HealthCheckState* hs, const char* module_name, int ok, const char* message);
const HealthCheckDescriptor* health_check_descriptor(HealthCheckState* hs);

/* Binary MSG_NOTIFY payload for health_check_handle_message and
 * health_checks_handle_message. */
typedef struct {
    char module_name[64]; /* nonempty, zero-padded */
    int32_t ok;           /* exactly 0 or 1, as reported */
    char message[128];    /* zero-padded; may be empty */
} HealthCheckMsg;

/* Real handler (dummy-handler tranche 8): MSG_NOTIFY
 * HealthCheckMsg records the descriptor exactly. Unknown types
 * and malformed payloads reject (-1) with state untouched;
 * ticking never overwrites the reported ok flag. */
int health_check_handle_message(const Message* msg);

HealthCheckState* health_check_module_state(void);
Module* health_check_module(void);

#endif
