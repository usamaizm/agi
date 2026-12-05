#ifndef FEATURE_FLAG_H
#define FEATURE_FLAG_H

#include "module.h"

#define FEATURE_FLAG_NAME_MAX 64

typedef struct {
    char name[FEATURE_FLAG_NAME_MAX];
    int enabled;
    int experimental;
} FeatureFlagDescriptor;

typedef struct {
    FeatureFlagDescriptor current;
    int initialized;
} FeatureFlagState;

void feature_flag_init(void* state);
void feature_flag_run(void* state);
void feature_flag_cleanup(void* state);

void feature_flag_define(FeatureFlagState* ff, const char* name, int enabled);
void feature_flag_set_experimental(FeatureFlagState* ff, int experimental);
const FeatureFlagDescriptor* feature_flag_descriptor(FeatureFlagState* ff);

FeatureFlagState* feature_flag_module_state(void);
Module* feature_flag_module(void);

#endif

