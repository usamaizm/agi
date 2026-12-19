#include "feature_flag.h"
#include <string.h>

static FeatureFlagState state = {0};

static int feature_flag_padded_name(const char* field, size_t size,
                                    int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

void feature_flag_init(void* state_ptr) {
    FeatureFlagState* ff = (FeatureFlagState*)state_ptr;
    if (!ff) return;
    memset(ff, 0, sizeof(FeatureFlagState));
}

void feature_flag_run(void* state_ptr) {
    /* Ticking defines and enables nothing. */
    (void)state_ptr;
}

void feature_flag_cleanup(void* state_ptr) {
    feature_flag_init(state_ptr);
}

void feature_flag_define(FeatureFlagState* ff, const char* name, int enabled) {
    if (!ff || !name || !name[0] ||
        strlen(name) >= sizeof(ff->current.name) ||
        (enabled != 0 && enabled != 1)) {
        return;
    }
    /* Redefinition carries no stale experimental flag. */
    memset(&ff->current, 0, sizeof(ff->current));
    memcpy(ff->current.name, name, strlen(name) + 1);
    ff->current.enabled = enabled;
    ff->initialized = 1;
}

void feature_flag_set_experimental(FeatureFlagState* ff, int experimental) {
    if (!ff || !ff->initialized ||
        (experimental != 0 && experimental != 1)) {
        return;
    }
    ff->current.experimental = experimental;
}

const FeatureFlagDescriptor* feature_flag_descriptor(FeatureFlagState* ff) {
    if (!ff || !ff->initialized) return NULL;
    return &ff->current;
}

int feature_flag_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(FeatureFlagReportMsg)) {
        return -1;
    }
    FeatureFlagReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if ((payload.enabled != 0 && payload.enabled != 1) ||
        (payload.experimental != 0 && payload.experimental != 1) ||
        !feature_flag_padded_name(payload.name, sizeof(payload.name), 1) ||
        (payload.name[0] == '\0' &&
         (payload.enabled != 0 || payload.experimental != 0))) {
        return -1;
    }
    memset(&state, 0, sizeof(state));
    if (payload.name[0] != '\0') {
        memcpy(state.current.name, payload.name, sizeof(state.current.name));
        state.current.enabled = payload.enabled;
        state.current.experimental = payload.experimental;
        state.initialized = 1;
    }
    return 0;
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
