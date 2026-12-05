#include "feature_flags.h"
#include <string.h>

static FeatureFlagsState state = {0};

void feature_flags_init(void* state_ptr) {
    FeatureFlagsState* ffs = (FeatureFlagsState*)state_ptr;
    if (!ffs) return;
    memset(ffs, 0, sizeof(FeatureFlagsState));
}

void feature_flags_run(void* state_ptr) {
    FeatureFlagsState* ffs = (FeatureFlagsState*)state_ptr;
    if (!ffs) return;
    ffs->enabled_count = 0;
    for (int i = 0; i < ffs->flag_count; i++) {
        if (ffs->entries[i].enabled) ffs->enabled_count++;
    }
}

void feature_flags_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int feature_flags_add(FeatureFlagsState* ffs, const FeatureFlagDescriptor* descriptor) {
    if (!ffs || !descriptor || ffs->flag_count >= FEATURE_FLAGS_MAX) return -1;
    for (int i = 0; i < ffs->flag_count; i++) {
        if (strcmp(ffs->entries[i].name, descriptor->name) == 0) {
            ffs->entries[i] = *descriptor;
            return i;
        }
    }
    ffs->entries[ffs->flag_count] = *descriptor;
    return ffs->flag_count++;
}

int feature_flags_set_enabled(FeatureFlagsState* ffs, const char* name, int enabled) {
    if (!ffs || !name) return -1;
    for (int i = 0; i < ffs->flag_count; i++) {
        if (strcmp(ffs->entries[i].name, name) == 0) {
            ffs->entries[i].enabled = enabled ? 1 : 0;
            return 0;
        }
    }
    return -1;
}

int feature_flags_is_enabled(FeatureFlagsState* ffs, const char* name) {
    if (!ffs || !name) return 0;
    for (int i = 0; i < ffs->flag_count; i++) {
        if (strcmp(ffs->entries[i].name, name) == 0) return ffs->entries[i].enabled;
    }
    return 0;
}

FeatureFlagsState* feature_flags_module_state(void) {
    return &state;
}

Module* feature_flags_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "feature_flags", &state, feature_flags_init, feature_flags_run, feature_flags_cleanup);
    }
    return &m;
}

