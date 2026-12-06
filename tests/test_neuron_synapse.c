#include "neuron.h"
#include "synapse.h"
#include "nervous_system.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static int feq(float a, float b, float eps) { return fabsf(a - b) <= eps; }

int main(void) {
    /* Hill response shape (n=3, scaled so hill(K)=K, saturates 2K):
     * hill(K/2)=0.222K, hill(K)=K, hill(2K)=1.778K. */
    assert(feq(neuron_hill(1.0f, 1.0f), 1.0f, 0.001f));
    assert(feq(neuron_hill(0.5f, 1.0f), 0.2222f, 0.01f));
    assert(feq(neuron_hill(2.0f, 1.0f), 1.7778f, 0.01f));
    assert(feq(neuron_hill(-1.0f, 1.0f), -1.0f, 0.001f));   /* sign-preserving */
    assert(neuron_hill(0.5f, 1.0f) < neuron_hill(1.0f, 1.0f));
    assert(neuron_hill(1.0f, 1.0f) < neuron_hill(2.0f, 1.0f));

    LifNeuron n;
    neuron_reset(&n, 1.0f, 0.01f, 50, 1000);   /* threshold 1, tau 100 ms, refractory 50 ms */

    /* subthreshold input decays away */
    assert(neuron_integrate(&n, 0.5f, 1000) == false);
    assert(n.potential > 0.0f && n.potential < 1.0f);
    neuron_decay(&n, 2000);   /* 1 s at tau=100 ms -> ~e^-10 */
    assert(n.potential < 0.001f);

    /* suprathreshold input fires once and resets */
    assert(neuron_integrate(&n, 2.0f, 2000) == true);
    assert(n.firings == 1);
    assert(n.potential == 0.0f);

    /* refractory period blocks an immediate refire */
    assert(neuron_integrate(&n, 2.0f, 2010) == false);
    assert(n.firings == 1);

    /* after refractory, fires again */
    assert(neuron_integrate(&n, 2.0f, 2100) == true);
    assert(n.firings == 2);

    /* synapse transmit = weight * pre_output, stamps last_pre_ms */
    NervousChannel ch;
    memset(&ch, 0, sizeof(ch));
    strcpy(ch.source, "vision");
    strcpy(ch.target, "cognition");
    ch.weight = 0.5f;
    ch.enabled = 1;
    assert(feq(synapse_transmit(&ch, 2.0f), 1.0f, 0.001f));
    assert(ch.last_pre_ms > 0);

    /* STDP disabled by default: weight unchanged */
    float w0 = ch.weight;
    synapse_stdp(&ch, 1000, 1010);
    assert(ch.weight == w0);

    /* enabled: pre-before-post strengthens, bounded */
    synapse_set_stdp_enabled(&ch, 1);
    synapse_stdp(&ch, 1000, 1010);
    assert(ch.weight > w0 && ch.weight <= SYNAPSE_W_MAX);
    float w1 = ch.weight;

    /* post-before-pre weakens */
    synapse_stdp(&ch, 2000, 1990);
    assert(ch.weight < w1);

    /* outside the window: no change */
    float w2 = ch.weight;
    synapse_stdp(&ch, 3000, 3000 + SYNAPSE_STDP_WINDOW_MS + 50);
    assert(ch.weight == w2);

    /* multiplicative bound: repeated strengthening never exceeds W_MAX */
    for (int i = 0; i < 1000; i++) synapse_stdp(&ch, 5000, 5001);
    assert(ch.weight <= SYNAPSE_W_MAX);

    /* weight clamp on direct set */
    synapse_set_weight(&ch, 100.0f);
    assert(ch.weight == SYNAPSE_W_MAX);
    synapse_set_weight(&ch, -100.0f);
    assert(ch.weight == SYNAPSE_W_MIN);

    printf("test_neuron_synapse: OK\n");
    return 0;
}
