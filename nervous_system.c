#include "nervous_system.h"
#include <string.h>

static NervousSystemState state = {0};

static float nervous_clamp(float value) {
    if (value < 0.0f) return 0.0f;
    if (value > 1.0f) return 1.0f;
    return value;
}

void nervous_system_init(void* state_ptr) {
    NervousSystemState* ns = (NervousSystemState*)state_ptr;
    if (!ns) return;
    memset(ns, 0, sizeof(NervousSystemState));

    nervous_system_add_channel(ns, "vision", "cognition", NERVOUS_SIGNAL_SENSORY);
    nervous_system_add_channel(ns, "hearing", "cognition", NERVOUS_SIGNAL_SENSORY);
    nervous_system_add_channel(ns, "cognition", "motor", NERVOUS_SIGNAL_MOTOR);
    nervous_system_add_channel(ns, "evaluator", "cognition", NERVOUS_SIGNAL_FEEDBACK);
}

void nervous_system_run(void* state_ptr) {
    NervousSystemState* ns = (NervousSystemState*)state_ptr;
    if (!ns) return;
    ns->sensory_count = 0;
    ns->motor_count = 0;
    for (int i = 0; i < ns->channel_count; i++) {
        if (ns->channels[i].type == NERVOUS_SIGNAL_SENSORY) ns->sensory_count++;
        if (ns->channels[i].type == NERVOUS_SIGNAL_MOTOR) ns->motor_count++;
    }
    ns->last_signal_load = nervous_system_signal_load(ns);
}

void nervous_system_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int nervous_system_add_channel(NervousSystemState* ns, const char* source, const char* target, NervousSignalType type) {
    if (!ns || !source || !target || ns->channel_count >= NERVOUS_SYSTEM_MAX_CHANNELS) return -1;
    NervousChannel* ch = &ns->channels[ns->channel_count++];
    strncpy(ch->source, source, sizeof(ch->source) - 1);
    ch->source[sizeof(ch->source) - 1] = '\0';
    strncpy(ch->target, target, sizeof(ch->target) - 1);
    ch->target[sizeof(ch->target) - 1] = '\0';
    ch->type = type;
    ch->intensity = 0.0f;
    ch->enabled = 1;
    ch->weight = 1.0f;
    ch->reflex = 0;
    ch->last_pre_ms = 0;
    ch->last_post_ms = 0;
    ch->stdp_enabled = 0;
    return ns->channel_count - 1;
}

int nervous_system_signal(NervousSystemState* ns, const char* source, const char* target, float intensity) {
    if (!ns || !source || !target) return -1;
    for (int i = 0; i < ns->channel_count; i++) {
        if (strcmp(ns->channels[i].source, source) == 0 && strcmp(ns->channels[i].target, target) == 0) {
            ns->channels[i].intensity = nervous_clamp(intensity);
            return 0;
        }
    }
    return -1;
}

float nervous_system_signal_load(NervousSystemState* ns) {
    if (!ns || ns->channel_count == 0) return 0.0f;
    float total = 0.0f;
    for (int i = 0; i < ns->channel_count; i++) {
        if (ns->channels[i].enabled) total += ns->channels[i].intensity;
    }
    return total;
}

NervousSystemState* nervous_system_module_state(void) {
    return &state;
}

Module* nervous_system_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "nervous_system", &state, nervous_system_init, nervous_system_run, nervous_system_cleanup);
    }
    return &m;
}
