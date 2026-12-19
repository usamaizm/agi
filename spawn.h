#ifndef SPAWN_H
#define SPAWN_H

#include "module.h"
#include "port.h"
#include <time.h>

#define MAX_SPAWN_CONFIG 32

typedef struct {
    float energy;
    float maturity;
    int spawn_ready;
    time_t last_maturity_check;
    int generation_count;
} SpawnState;

/* Init leaves energy/maturity unreported (-1) and the
 * maturity-check time unset (0). Cleanup resets via init. */
void spawn_init(void* state);
void spawn_run(void* state);
void spawn_cleanup(void* state);

/* Explicit attempt only: succeeds (1) only when ready with
 * reported energy >= 0.5 and reported maturity; spends
 * 0.5 energy, clears readiness, maturity back to
 * unreported. Otherwise returns 0 untouched. Nothing
 * spawns by message or tick. */
int spawn_attempt(SpawnState* s);
/* NULL returns 0 (established contract); a valid state
 * returns its maturity exactly, -1 while unreported. */
float spawn_get_maturity(SpawnState* s);

/* Binary MSG_NOTIFY payload: records the producer-reported
 * totals exactly. Energy/maturity are -1 (unreported) or
 * finite in [0,1], never clamped; spawn_ready is exactly
 * 0/1 and requires both reported. */
typedef struct {
    float energy;
    float maturity;
    int32_t spawn_ready;
    int64_t last_maturity_check;
    int32_t generation_count;
} SpawnReportMsg;

/* Real handler (dummy-handler tranche 41): MSG_NOTIFY
 * SpawnReportMsg records producer-reported totals.
 * Unknown types and malformed payloads reject (-1) with
 * state untouched. */
int spawn_handle_message(const Message* msg);

SpawnState* spawn_module_state(void);
Module* spawn_module(void);

#endif
