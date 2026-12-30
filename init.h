#ifndef INIT_H
#define INIT_H

/*
 * init.h — phased startup: bootstrap, memory, modules, network, ready.
 *
 * InitStep table (up to 32 steps) with per-step phase, completion,
 * and timing; init tracks the current phase and any failure. See
 * SYSTEM_MAP.md for where the phases run.
 */

#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#define INIT_PHASE_BOOTSTRAP 1
#define INIT_PHASE_MEMORY 2
#define INIT_PHASE_MODULES 3
#define INIT_PHASE_NETWORK 4
#define INIT_PHASE_READY 5

#define MAX_INIT_STEPS 32

typedef struct {
    const char* name;
    int (*init_fn)(void);
    int phase;
    bool completed;
    time_t start_time;
    long duration_ms;
} InitStep;

typedef struct {
    InitStep steps[MAX_INIT_STEPS];
    int step_count;
    int current_phase;
    bool initialized;
    bool failed;
    int last_error;
    time_t start_time;
    uint64_t total_duration_ms;
} InitState;

int init_run(void);
int init_add_step(const char* name, int (*init_fn)(void), int phase);
void init_reset(void);
const char* init_get_phase_name(int phase);
int init_get_phase(void);
bool init_is_ready(void);
InitState* init_get_state(void);

#endif
