#include "neuron.h"
#include "clock.h"
#include <math.h>
#include <string.h>

static NeuronState state = {0};

void neuron_init(void* state_ptr) {
    NeuronState* s = (NeuronState*)state_ptr;
    if (!s) return;
    memset(s, 0, sizeof(NeuronState));
    s->default_threshold = 1.0f;
    s->default_decay_per_ms = 0.001f;   /* tau = 1 s */
    s->default_refractory_ms = 50;
}

void neuron_run(void* state_ptr) {
    NeuronState* s = (NeuronState*)state_ptr;
    if (!s) return;
    s->run_count++;
}

void neuron_cleanup(void* state_ptr) {
    neuron_init(state_ptr);
}

void neuron_reset(LifNeuron* n, float threshold, float decay_per_ms, int64_t refractory_ms, int64_t now_ms) {
    /* Invalid parameters record nothing: the integrator is
     * left exactly as it was. */
    if (!n || !isfinite(threshold) || threshold <= 0.0f ||
        !isfinite(decay_per_ms) || decay_per_ms < 0.0f ||
        refractory_ms < 0) return;
    memset(n, 0, sizeof(*n));
    n->threshold = threshold;
    n->decay_per_ms = decay_per_ms;
    n->refractory_ms = refractory_ms;
    n->last_fired_ms = -1;
    n->last_update_ms = now_ms;
}

float neuron_hill(float x, float K) {
    if (!isfinite(x) || !isfinite(K)) return NAN;
    if (K <= 0.0f) return x;   /* degenerate threshold: pass input through */
    float ax = fabsf(x);
    float xn = powf(ax, NEURON_HILL_N);
    float kn = powf(K, NEURON_HILL_N);
    float r = 2.0f * K * xn / (kn + xn);
    return x < 0.0f ? -r : r;
}

void neuron_decay(LifNeuron* n, int64_t now_ms) {
    if (!n) return;
    int64_t dt = now_ms - n->last_update_ms;
    if (dt <= 0) return;
    if (n->decay_per_ms > 0.0f && n->potential != 0.0f) {
        n->potential *= expf(-n->decay_per_ms * (float)dt);
        if (fabsf(n->potential) < 1e-6f) n->potential = 0.0f;
    }
    n->last_update_ms = now_ms;
}

bool neuron_integrate(LifNeuron* n, float input, int64_t now_ms) {
    /* A non-finite input integrates nothing and counts as
     * neither a firing nor an absorption. */
    if (!n || !isfinite(input) || !isfinite(n->threshold) ||
        n->threshold <= 0.0f) return false;
    neuron_decay(n, now_ms);
    n->potential += neuron_hill(input, n->threshold);
    if (n->potential >= n->threshold &&
        (n->last_fired_ms < 0 || now_ms - n->last_fired_ms >= n->refractory_ms)) {
        n->potential = 0.0f;
        n->last_fired_ms = now_ms;
        n->firings++;
        return true;
    }
    n->absorbed++;
    return false;
}

void neuron_defaults(LifNeuron* n, int64_t now_ms) {
    neuron_reset(n, state.default_threshold, state.default_decay_per_ms,
                 state.default_refractory_ms, now_ms);
}

int neuron_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(NeuronReportMsg)) {
        return -1;
    }
    NeuronReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!isfinite(payload.default_threshold) ||
        payload.default_threshold <= 0.0f ||
        !isfinite(payload.default_decay_per_ms) ||
        payload.default_decay_per_ms < 0.0f ||
        payload.default_refractory_ms < 0 ||
        payload.run_count < 0) {
        return -1;
    }
    state.default_threshold = payload.default_threshold;
    state.default_decay_per_ms = payload.default_decay_per_ms;
    state.default_refractory_ms = payload.default_refractory_ms;
    state.run_count = (long)payload.run_count;
    return 0;
}

NeuronState* neuron_module_state(void) {
    return &state;
}

Module* neuron_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "neuron", &state, neuron_init, neuron_run, neuron_cleanup);
    }
    return &m;
}
