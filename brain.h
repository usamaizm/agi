#ifndef BRAIN_H
#define BRAIN_H

#include "module.h"
#include "port.h"
#include "ai.h"
#include <time.h>

#define MAX_BRAIN_REGIONS 8
#define MAX_BRAIN_CONNECTIONS 32

typedef struct {
    char name[32];
    float activity;
    float threshold;
} BrainRegion;

typedef struct {
    int from_region;
    int to_region;
    float strength;
} Connection;

typedef struct {
    BrainRegion regions[MAX_BRAIN_REGIONS];
    int region_count;
    Connection connections[MAX_BRAIN_CONNECTIONS];
    int connection_count;
    float global_activity;
    float processing_power;
    time_t last_thought;
} BrainState;

void brain_init(void* state);
void brain_run(void* state);
void brain_cleanup(void* state);

void brain_activate_region(BrainState* b, const char* name);
void brain_connect(BrainState* b, int from, int to, float strength);
const char* brain_get_active_region(BrainState* b);

/* Real handler (dummy-handler tranche 5): MSG_NOTIFY with exact
 * NUL-terminated region-name text explicitly activates that named
 * region (brain_activate_region). An unknown region is rejected,
 * never silently ignored or created. The handler derives no
 * processing power and moves no other region. Any other type or
 * malformed/overlong text is rejected (-1) with state untouched. */
int brain_handle_message(const Message* msg);

BrainState* brain_module_state(void);
Module* brain_module(void);

#endif