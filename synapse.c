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
    synapse_init(state_ptr);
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
    /* A non-finite input or weight transmits nothing: no
     * stamp, no count, NaN out. */
    if (!s || !isfinite(pre_output) || !isfinite(s->weight)) {
        return NAN;
    }
    s->last_pre_ms = clock_now_ms();
    state.transmit_count++;
    return s->weight * pre_output;
}

void synapse_stdp(Synapse* s, int64_t pre_ms, int64_t post_ms) {
    if (!s || !s->stdp_enabled || !isfinite(s->weight)) return;   /* disabled by default (research §1.2) */
    /* Unsigned differences: exact even at int64 extremes. */
    uint64_t fwd = (uint64_t)post_ms - (uint64_t)pre_ms;
    uint64_t back = (uint64_t)pre_ms - (uint64_t)post_ms;
    int64_t dt = post_ms > pre_ms ? (int64_t)fwd
               : pre_ms > post_ms ? -(int64_t)back : 0;
    if (post_ms > pre_ms && fwd <= (uint64_t)SYNAPSE_STDP_WINDOW_MS) {
        /* Pre-before-post: strengthen. Multiplicative bound (van
         * Rossum et al. 2000): the step shrinks as w approaches
         * W_MAX, so weights asymptote instead of running away. */
        float dw = SYNAPSE_STDP_A_PLUS * expf(-(float)dt / SYNAPSE_STDP_TAU_MS)
                 * (SYNAPSE_W_MAX - s->weight);
        s->weight += dw;
    } else if (pre_ms > post_ms && back <= (uint64_t)SYNAPSE_STDP_WINDOW_MS) {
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
    if (!s || !isfinite(weight)) return;
    if (weight > SYNAPSE_W_MAX) weight = SYNAPSE_W_MAX;
    if (weight < SYNAPSE_W_MIN) weight = SYNAPSE_W_MIN;
    s->weight = weight;
}

void synapse_set_stdp_enabled(Synapse* s, int enabled) {
    if (!s || (enabled != 0 && enabled != 1)) return;
    s->stdp_enabled = enabled;
}

int synapse_is_reflex(const Synapse* s) {
    return s ? s->reflex : -1;
}

int synapse_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(SynapseReportMsg)) {
        return -1;
    }
    SynapseReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.transmit_count < 0 || payload.stdp_updates < 0 ||
        payload.run_count < 0) {
        return -1;
    }
    state.transmit_count = (long)payload.transmit_count;
    state.stdp_updates = (long)payload.stdp_updates;
    state.run_count = (long)payload.run_count;
    return 0;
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
