#include "feature_flags.h"
#include <string.h>

static FeatureFlagsState state = {0};

static int feature_flags_padded_name(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int feature_flags_valid_descriptor(const FeatureFlagDescriptor* d) {
    return d && memchr(d->name, '\0', sizeof(d->name)) != NULL &&
           d->name[0] != '\0' &&
           (d->enabled == 0 || d->enabled == 1) &&
           (d->experimental == 0 || d->experimental == 1);
}

void feature_flags_init(void* state_ptr) {
    FeatureFlagsState* ffs = (FeatureFlagsState*)state_ptr;
    if (!ffs) return;
    memset(ffs, 0, sizeof(FeatureFlagsState));
}

void feature_flags_run(void* state_ptr) {
    /* Ticking defines and enables nothing; enabled_count is
     * maintained exactly by add/set_enabled, not by tick. */
    (void)state_ptr;
}

void feature_flags_cleanup(void* state_ptr) {
    feature_flags_init(state_ptr);
}

int feature_flags_add(FeatureFlagsState* ffs, const FeatureFlagDescriptor* descriptor) {
    if (!ffs || !feature_flags_valid_descriptor(descriptor) ||
        ffs->flag_count < 0 || ffs->flag_count >= FEATURE_FLAGS_MAX) {
        return -1;
    }
    for (int i = 0; i < ffs->flag_count; i++) {
        if (strcmp(ffs->entries[i].name, descriptor->name) == 0) {
            return -1; /* duplicate rejects, never silently replaces */
        }
    }
    FeatureFlagDescriptor* e = &ffs->entries[ffs->flag_count];
    memset(e, 0, sizeof(*e));
    memcpy(e->name, descriptor->name, strlen(descriptor->name) + 1);
    e->enabled = descriptor->enabled;
    e->experimental = descriptor->experimental;
    if (e->enabled) ffs->enabled_count++;
    return ffs->flag_count++;
}

int feature_flags_set_enabled(FeatureFlagsState* ffs, const char* name, int enabled) {
    if (!ffs || !name || (enabled != 0 && enabled != 1)) return -1;
    for (int i = 0; i < ffs->flag_count; i++) {
        if (strcmp(ffs->entries[i].name, name) == 0) {
            if (ffs->entries[i].enabled != enabled) {
                ffs->entries[i].enabled = enabled;
                ffs->enabled_count += enabled ? 1 : -1;
            }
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
    return 0; /* absent is not enabled */
}

int feature_flags_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(FeatureFlagsReportMsg)) {
        return -1;
    }
    FeatureFlagsReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!feature_flags_padded_name(payload.name, sizeof(payload.name)) ||
        (payload.enabled != 0 && payload.enabled != 1) ||
        (payload.experimental != 0 && payload.experimental != 1)) {
        return -1;
    }
    FeatureFlagDescriptor descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    memcpy(descriptor.name, payload.name, sizeof(descriptor.name));
    descriptor.enabled = payload.enabled;
    descriptor.experimental = payload.experimental;
    return feature_flags_add(&state, &descriptor) < 0 ? -1 : 0;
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
