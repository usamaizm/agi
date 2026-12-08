#include "synapse.h"
#include "clock.h"
#include <math.h>
#include <string.h>

static SynapseState state = {0};

void synapse_init(void* state_ptr) {
    SynapseState* s = (SynapseState*)state_ptr;
    if (!s) return;
    memset(s, 0, sizeof(SynapseState));
}

void synapse_run(void* state_ptr) {
    SynapseState* s = (SynapseState*)state_ptr;
    if (!s) return;
    s->run_count++;
}

void synapse_cleanup(void* state_ptr) {
    (void)state_ptr;
}

NervousChannel* synapse_find(NervousSystemState* ns, const char* source, const char* target) {
    if (!ns || !source || !target) return NULL;
    for (int i = 0; i < ns->channel_count; i++) {
        if (strcmp(ns->channels[i].source, source) == 0 &&
            strcmp(ns->channels[i].target, target) == 0) {
            return &ns->channels[i];
        }
    }
    return NULL;
}

float synapse_transmit(Synapse* s, float pre_output) {
    if (!s) return 0.0f;
    s->last_pre_ms = clock_now_ms();
    state.transmit_count++;
    return s->weight * pre_output;
}

void synapse_stdp(Synapse* s, int64_t pre_ms, int64_t post_ms) {
    if (!s || !s->stdp_enabled) return;   /* disabled by default (research §1.2) */
    int64_t dt = post_ms - pre_ms;
    if (dt > 0 && dt <= SYNAPSE_STDP_WINDOW_MS) {
        /* Pre-before-post: strengthen. Multiplicative bound (van
         * Rossum et al. 2000): the step shrinks as w approaches
         * W_MAX, so weights asymptote instead of running away. */
        float dw = SYNAPSE_STDP_A_PLUS * expf(-(float)dt / SYNAPSE_STDP_TAU_MS)
                 * (SYNAPSE_W_MAX - s->weight);
        s->weight += dw;
    } else if (dt < 0 && -dt <= SYNAPSE_STDP_WINDOW_MS) {
        /* Post-before-pre: weaken, bounded toward W_MIN. */
        float dw = SYNAPSE_STDP_A_MINUS * expf((float)dt / SYNAPSE_STDP_TAU_MS)
                 * (s->weight - SYNAPSE_W_MIN);
        s->weight -= dw;
    } else {
        return;   /* outside the window: no change */
    }
    if (s->weight > SYNAPSE_W_MAX) s->weight = SYNAPSE_W_MAX;
    if (s->weight < SYNAPSE_W_MIN) s->weight = SYNAPSE_W_MIN;
    s->last_pre_ms = pre_ms;
    s->last_post_ms = post_ms;
    state.stdp_updates++;
}

void synapse_set_weight(Synapse* s, float weight) {
    if (!s) return;
    if (weight > SYNAPSE_W_MAX) weight = SYNAPSE_W_MAX;
    if (weight < SYNAPSE_W_MIN) weight = SYNAPSE_W_MIN;
    s->weight = weight;
}

void synapse_set_stdp_enabled(Synapse* s, int enabled) {
    if (!s) return;
    s->stdp_enabled = enabled ? 1 : 0;
}

int synapse_is_reflex(const Synapse* s) {
    return s ? s->reflex : 0;
}

SynapseState* synapse_module_state(void) {
    return &state;
}

Module* synapse_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "synapse", &state, synapse_init, synapse_run, synapse_cleanup);
    }
    return &m;
}
