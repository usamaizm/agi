#include "nervous_system.h"
#include "memory_safety.h"
#include <math.h>
#include <string.h>

static NervousSystemState state = {0};

static int nervous_counts_valid(const NervousSystemState* ns) {
    return ns->channel_count >= 0 &&
           ns->channel_count <= NERVOUS_SYSTEM_MAX_CHANNELS;
}

static int nervous_name_field(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

/* Derived counts/load are exact after every recorded
 * change, not only after a tick. */
static void nervous_recount(NervousSystemState* ns) {
    ns->sensory_count = 0;
    ns->motor_count = 0;
    for (int i = 0; i < ns->channel_count; i++) {
        if (ns->channels[i].type == NERVOUS_SIGNAL_SENSORY) {
            ns->sensory_count++;
        }
        if (ns->channels[i].type == NERVOUS_SIGNAL_MOTOR) {
            ns->motor_count++;
        }
    }
    ns->last_signal_load = nervous_system_signal_load(ns);
}

void nervous_system_init(void* state_ptr) {
    NervousSystemState* ns = (NervousSystemState*)state_ptr;
    if (!ns) return;
    memset(ns, 0, sizeof(NervousSystemState));

    /* Declared routing classification only: channels are
     * seeded enabled at pass-through weight with no signal
     * recorded, and counts/load are exact on init. */
    nervous_system_add_channel(ns, "vision", "cognition", NERVOUS_SIGNAL_SENSORY);
    nervous_system_add_channel(ns, "hearing", "cognition", NERVOUS_SIGNAL_SENSORY);
    nervous_system_add_channel(ns, "cognition", "motor", NERVOUS_SIGNAL_MOTOR);
    nervous_system_add_channel(ns, "evaluator", "cognition", NERVOUS_SIGNAL_FEEDBACK);
}

void nervous_system_run(void* state_ptr) {
    /* Ticking signals nothing; derived counts/load are
     * recomputed exactly from the recorded channels. */
    NervousSystemState* ns = (NervousSystemState*)state_ptr;
    if (!ns || !nervous_counts_valid(ns)) return;
    nervous_recount(ns);
}

void nervous_system_cleanup(void* state_ptr) {
    nervous_system_init(state_ptr);
}

int nervous_system_add_channel(NervousSystemState* ns, const char* source, const char* target, NervousSignalType type) {
    if (!ns || !source || !target || source[0] == '\0' ||
        target[0] == '\0' ||
        strlen(source) >= sizeof(ns->channels[0].source) ||
        strlen(target) >= sizeof(ns->channels[0].target) ||
        type < NERVOUS_SIGNAL_UNKNOWN || type > NERVOUS_SIGNAL_FEEDBACK ||
        !nervous_counts_valid(ns) ||
        ns->channel_count >= NERVOUS_SYSTEM_MAX_CHANNELS) {
        return -1;
    }
    for (int i = 0; i < ns->channel_count; i++) {
        if (strcmp(ns->channels[i].source, source) == 0 &&
            strcmp(ns->channels[i].target, target) == 0) {
            return -1;
        }
    }
    NervousChannel* ch = &ns->channels[ns->channel_count];
    memset(ch, 0, sizeof(*ch));
    safe_strcpy(ch->source, source, sizeof(ch->source));
    safe_strcpy(ch->target, target, sizeof(ch->target));
    ch->type = type;
    ch->intensity = 0.0f;
    ch->enabled = 1;
    ch->weight = 1.0f;
    ch->reflex = 0;
    ch->last_pre_ms = 0;
    ch->last_post_ms = 0;
    ch->stdp_enabled = 0;
    ns->channel_count++;
    nervous_recount(ns);
    return ns->channel_count - 1;
}

int nervous_system_signal(NervousSystemState* ns, const char* source, const char* target, float intensity) {
    if (!ns || !source || !target || !nervous_counts_valid(ns) ||
        !isfinite(intensity) || intensity < 0.0f || intensity > 1.0f) {
        return -1;
    }
    for (int i = 0; i < ns->channel_count; i++) {
        if (strcmp(ns->channels[i].source, source) == 0 &&
            strcmp(ns->channels[i].target, target) == 0) {
            ns->channels[i].intensity = intensity;
            nervous_recount(ns);
            return 0;
        }
    }
    return -1;
}

float nervous_system_signal_load(NervousSystemState* ns) {
    if (!ns || !nervous_counts_valid(ns)) return -1.0f;
    float total = 0.0f;
    for (int i = 0; i < ns->channel_count; i++) {
        if (ns->channels[i].enabled) total += ns->channels[i].intensity;
    }
    return total;
}

int nervous_system_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(NervousSystemReportMsg)) {
        return -1;
    }
    NervousSystemReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    NervousSystemState* ns = &state;
    if (!nervous_name_field(payload.source, sizeof(payload.source)) ||
        !nervous_name_field(payload.target, sizeof(payload.target)) ||
        payload.type < NERVOUS_SIGNAL_UNKNOWN ||
        payload.type > NERVOUS_SIGNAL_FEEDBACK ||
        !isfinite(payload.intensity) || payload.intensity < 0.0f ||
        payload.intensity > 1.0f ||
        (payload.enabled != 0 && payload.enabled != 1) ||
        !isfinite(payload.weight) ||
        (payload.reflex != 0 && payload.reflex != 1) ||
        payload.last_pre_ms < 0 || payload.last_post_ms < 0 ||
        (payload.stdp_enabled != 0 && payload.stdp_enabled != 1) ||
        !nervous_counts_valid(ns) ||
        ns->channel_count >= NERVOUS_SYSTEM_MAX_CHANNELS) {
        return -1;
    }
    for (int i = 0; i < ns->channel_count; i++) {
        if (strcmp(ns->channels[i].source, payload.source) == 0 &&
            strcmp(ns->channels[i].target, payload.target) == 0) {
            return -1;
        }
    }
    NervousChannel* ch = &ns->channels[ns->channel_count];
    memset(ch, 0, sizeof(*ch));
    memcpy(ch->source, payload.source, sizeof(ch->source));
    memcpy(ch->target, payload.target, sizeof(ch->target));
    ch->type = (NervousSignalType)payload.type;
    ch->intensity = payload.intensity;
    ch->enabled = payload.enabled;
    ch->weight = payload.weight;
    ch->reflex = payload.reflex;
    ch->last_pre_ms = payload.last_pre_ms;
    ch->last_post_ms = payload.last_post_ms;
    ch->stdp_enabled = payload.stdp_enabled;
    ns->channel_count++;
    nervous_recount(ns);
    return 0;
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
