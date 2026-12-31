#include "spike_population.h"

#include <math.h>
#include <string.h>

void spike_pop_init(SpikePopulation *pop) {
    if (!pop) return;
    memset(pop, 0, sizeof(*pop));
}

SpikeStatus spike_pop_add_unit(SpikePopulation *pop, float threshold,
                               float decay_per_ms, int64_t refractory_ms,
                               int64_t now_ms, size_t *index_out) {
    if (!pop || !isfinite(threshold) || threshold <= 0.0f ||
        !isfinite(decay_per_ms) || decay_per_ms < 0.0f ||
        refractory_ms < 0) {
        return SPIKE_ERR_INVALID;
    }
    if (pop->unit_count >= SPIKE_POP_MAX_UNITS) return SPIKE_ERR_FULL;
    size_t index = pop->unit_count;
    neuron_reset(&pop->units[index], threshold, decay_per_ms,
                 refractory_ms, now_ms);
    pop->unit_count++;
    if (index_out) *index_out = index;
    return SPIKE_OK;
}

SpikeStatus spike_pop_add_channel(SpikePopulation *pop, size_t *index_out) {
    if (!pop) return SPIKE_ERR_INVALID;
    if (pop->channel_count >= SPIKE_POP_MAX_CHANNELS) return SPIKE_ERR_FULL;
    size_t index = pop->channel_count++;
    pop->channel_last[index] = 0.0f;
    pop->channel_primed[index] = false;
    if (index_out) *index_out = index;
    return SPIKE_OK;
}

SpikeStatus spike_pop_encode(SpikePopulation *pop, size_t channel,
                             float value, float deadband,
                             bool *emitted_out, float *amplitude_out) {
    if (!pop || !emitted_out || !amplitude_out) return SPIKE_ERR_INVALID;
    pop->work.samples_checked++;
    if (channel >= pop->channel_count) {
        pop->work.samples_rejected++;
        return SPIKE_ERR_RANGE;
    }
    if (!isfinite(value) || !isfinite(deadband) || deadband <= 0.0f) {
        pop->work.samples_rejected++;
        return SPIKE_ERR_INVALID;
    }
    if (!pop->channel_primed[channel]) {
        pop->channel_primed[channel] = true;
        pop->channel_last[channel] = value;
        pop->work.events_emitted++;
        *emitted_out = true;
        *amplitude_out = 1.0f; /* presence, not magnitude */
        return SPIKE_OK;
    }
    float delta = value - pop->channel_last[channel];
    if (fabsf(delta) >= deadband) {
        pop->channel_last[channel] = value;
        pop->work.events_emitted++;
        *emitted_out = true;
        *amplitude_out = delta / deadband;
        return SPIKE_OK;
    }
    /* Suppressed: last_emitted deliberately does not move, so slow
     * drift accumulates against the deadband. */
    pop->work.events_suppressed++;
    *emitted_out = false;
    *amplitude_out = 0.0f;
    return SPIKE_OK;
}

SpikeStatus spike_pop_deliver(SpikePopulation *pop, size_t unit,
                              float amplitude, int64_t now_ms,
                              bool *fired_out) {
    if (!pop) return SPIKE_ERR_INVALID;
    pop->work.events_offered++;
    if (unit >= pop->unit_count) {
        pop->work.deliveries_rejected++;
        return SPIKE_ERR_RANGE;
    }
    if (!isfinite(amplitude)) {
        pop->work.deliveries_rejected++;
        return SPIKE_ERR_INVALID;
    }
    bool fired = neuron_integrate(&pop->units[unit], amplitude, now_ms);
    pop->work.events_delivered++;
    pop->work.units_woken++;
    if (fired) {
        pop->work.fired++;
    } else {
        pop->work.absorbed++;
    }
    if (fired_out) *fired_out = fired;
    return SPIKE_OK;
}

size_t spike_pop_decay_all(SpikePopulation *pop, int64_t now_ms) {
    if (!pop) return 0;
    for (size_t i = 0; i < pop->unit_count; i++) {
        neuron_decay(&pop->units[i], now_ms);
    }
    pop->work.decay_ops += (uint64_t)pop->unit_count;
    return pop->unit_count;
}

SpikeWork spike_pop_work(const SpikePopulation *pop) {
    SpikeWork zero;
    memset(&zero, 0, sizeof(zero));
    return pop ? pop->work : zero;
}

uint32_t spike_pop_firing_permille(const SpikePopulation *pop) {
    if (!pop || pop->work.units_woken == 0) return 0;
    return (uint32_t)((pop->work.fired * 1000u) / pop->work.units_woken);
}

size_t spike_pop_active_units(const SpikePopulation *pop) {
    if (!pop) return 0;
    size_t active = 0;
    for (size_t i = 0; i < pop->unit_count; i++) {
        if (pop->units[i].firings > 0) active++;
    }
    return active;
}

void spike_pop_reset_work(SpikePopulation *pop) {
    if (!pop) return;
    memset(&pop->work, 0, sizeof(pop->work));
}
