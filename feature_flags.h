#ifndef FEATURE_FLAGS_H
#define FEATURE_FLAGS_H

#include "feature_flag.h"

#define FEATURE_FLAGS_MAX 256

typedef struct {
    FeatureFlagDescriptor entries[FEATURE_FLAGS_MAX];
    int flag_count;
    int enabled_count;
} FeatureFlagsState;

void feature_flags_init(void* state);
void feature_flags_run(void* state);
void feature_flags_cleanup(void* state);

int feature_flags_add(FeatureFlagsState* ffs, const FeatureFlagDescriptor* descriptor);
int feature_flags_set_enabled(FeatureFlagsState* ffs, const char* name, int enabled);
int feature_flags_is_enabled(FeatureFlagsState* ffs, const char* name);

FeatureFlagsState* feature_flags_module_state(void);
Module* feature_flags_module(void);

#endif

