#ifndef SPINE_H
#define SPINE_H

#include "module.h"

#define SPINE_MAX_MODULES 256
#define SPINE_MODULE_NAME_MAX 64

typedef enum {
    SPINE_TIER_UNKNOWN = 0,
    SPINE_TIER_CORE,
    SPINE_TIER_COGNITION,
    SPINE_TIER_SELF_IMPROVEMENT,
    SPINE_TIER_SUPPORT,
    SPINE_TIER_EXPERIMENTAL,
    SPINE_TIER_DEPRECATED
} SpineTier;

typedef struct {
    char module_name[SPINE_MODULE_NAME_MAX];
    SpineTier tier;
    int enabled;
    int advisory_only;
} SpineEntry;

typedef struct {
    SpineEntry entries[SPINE_MAX_MODULES];
    int entry_count;
    int core_count;
    int support_count;
    int experimental_count;
} SpineState;

void spine_init(void* state);
void spine_run(void* state);
void spine_cleanup(void* state);

int spine_set_tier(SpineState* sp, const char* module_name, SpineTier tier);
SpineTier spine_get_tier(SpineState* sp, const char* module_name);
int spine_set_enabled(SpineState* sp, const char* module_name, int enabled);
int spine_set_advisory_only(SpineState* sp, const char* module_name, int advisory_only);
const char* spine_tier_name(SpineTier tier);

SpineState* spine_module_state(void);
Module* spine_module(void);

#endif
