#include "feature_flag.h"
#include "context.h"
#include <string.h>
#include <stdlib.h>

static FeatureFlagState state = {0};

void feature_flag_init(void* state_ptr) {
    FeatureFlagState* ff = (FeatureFlagState*)state_ptr;
    if (!ff) return;
    memset(ff, 0, sizeof(FeatureFlagState));
}

void feature_flag_run(void* state_ptr) {
    FeatureFlagState* ff = (FeatureFlagState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!ff || !ctx) return;
    if (ff->initialized && ff->current.enabled) {
        emit_action(ctx, ACTION_REWARD, 0.01f, 0);
    }
}

void feature_flag_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void feature_flag_define(FeatureFlagState* ff, const char* name, int enabled) {
    if (!ff || !name) return;
    strncpy(ff->current.name, name, sizeof(ff->current.name) - 1);
    ff->current.name[sizeof(ff->current.name) - 1] = '\0';
    ff->current.enabled = enabled ? 1 : 0;
    ff->initialized = 1;
}

void feature_flag_set_experimental(FeatureFlagState* ff, int experimental) {
    if (!ff) return;
    ff->current.experimental = experimental ? 1 : 0;
}

const FeatureFlagDescriptor* feature_flag_descriptor(FeatureFlagState* ff) {
    if (!ff || !ff->initialized) return NULL;
    return &ff->current;
}

FeatureFlagState* feature_flag_module_state(void) {
    return &state;
}

Module* feature_flag_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "feature_flag", &state, feature_flag_init, feature_flag_run, feature_flag_cleanup);
    }
    return &m;
}

