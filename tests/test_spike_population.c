#include "spike_population.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int failures = 0;

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__,     \
                    #cond);                                             \
            failures++;                                                 \
        }                                                               \
    } while (0)

static void check_invariants(const SpikePopulation *pop) {
    SpikeWork w = spike_pop_work(pop);
    CHECK(w.samples_checked ==
          w.events_emitted + w.events_suppressed + w.samples_rejected);
    CHECK(w.events_delivered == w.units_woken);
    CHECK(w.units_woken == w.absorbed + w.fired);
    CHECK(w.events_offered == w.events_delivered + w.deliveries_rejected);
}

int main(void) {
    SpikePopulation pop;
    spike_pop_init(&pop);
    CHECK(spike_pop_firing_permille(&pop) == 0);
    CHECK(spike_pop_active_units(&pop) == 0);
    check_invariants(&pop);

    /* Unit admission fails closed on bad parameters. */
    size_t u0 = 99, u1 = 99;
    CHECK(spike_pop_add_unit(&pop, 0.0f, 0.0f, 0, 0, &u0) ==
          SPIKE_ERR_INVALID);
    CHECK(spike_pop_add_unit(&pop, 1.0f, -1.0f, 0, 0, &u0) ==
          SPIKE_ERR_INVALID);
    CHECK(spike_pop_add_unit(&pop, NAN, 0.0f, 0, 0, &u0) ==
          SPIKE_ERR_INVALID);
    CHECK(pop.unit_count == 0);
    CHECK(spike_pop_add_unit(&pop, 1.0f, 0.0f, 50, 0, &u0) == SPIKE_OK);
    CHECK(spike_pop_add_unit(&pop, 1.0f, 0.0f, 50, 0, &u1) == SPIKE_OK);
    CHECK(u0 == 0 && u1 == 1);

    /* Delta encoding: prime emits, quiet suppresses, drift
     * accumulates against the deadband, crossing emits signed
     * amplitude in deadband units. */
    size_t ch = 99;
    CHECK(spike_pop_add_channel(&pop, &ch) == SPIKE_OK && ch == 0);
    bool emitted = false;
    float amplitude = 0.0f;
    CHECK(spike_pop_encode(&pop, ch, 10.0f, 0.5f, &emitted, &amplitude) ==
          SPIKE_OK);
    CHECK(emitted && amplitude == 1.0f); /* priming: presence */
    CHECK(spike_pop_encode(&pop, ch, 10.2f, 0.5f, &emitted, &amplitude) ==
          SPIKE_OK);
    CHECK(!emitted && amplitude == 0.0f);
    CHECK(spike_pop_encode(&pop, ch, 10.4f, 0.5f, &emitted, &amplitude) ==
          SPIKE_OK);
    CHECK(!emitted); /* 0.4 from last emitted, still quiet */
    CHECK(spike_pop_encode(&pop, ch, 10.6f, 0.5f, &emitted, &amplitude) ==
          SPIKE_OK);
    CHECK(emitted); /* drift accumulated: 0.6 >= deadband */
    CHECK(fabsf(amplitude - 1.2f) < 1e-6f);
    CHECK(spike_pop_encode(&pop, ch, 9.6f, 0.5f, &emitted, &amplitude) ==
          SPIKE_OK);
    CHECK(emitted && fabsf(amplitude - (-2.0f)) < 1e-6f);

    /* Encoder rejects fail-closed, outputs untouched. */
    emitted = true;
    amplitude = 7.0f;
    CHECK(spike_pop_encode(&pop, ch, NAN, 0.5f, &emitted, &amplitude) ==
          SPIKE_ERR_INVALID);
    CHECK(emitted && amplitude == 7.0f);
    CHECK(spike_pop_encode(&pop, 42, 1.0f, 0.5f, &emitted, &amplitude) ==
          SPIKE_ERR_RANGE);
    CHECK(spike_pop_encode(&pop, ch, 1.0f, 0.0f, &emitted, &amplitude) ==
          SPIKE_ERR_INVALID);
    check_invariants(&pop);
    SpikeWork w = spike_pop_work(&pop);
    CHECK(w.samples_checked == 8);
    CHECK(w.events_emitted == 3);
    CHECK(w.events_suppressed == 2);
    CHECK(w.samples_rejected == 3);

    /* Delivery: threshold input fires, small input absorbs,
     * refractory absorbs an immediate second threshold input. */
    bool fired = false;
    CHECK(spike_pop_deliver(&pop, u0, 1.0f, 1000, &fired) == SPIKE_OK);
    CHECK(fired);
    CHECK(spike_pop_deliver(&pop, u0, 1.0f, 1010, &fired) == SPIKE_OK);
    CHECK(!fired); /* refractory 50 ms */
    CHECK(spike_pop_deliver(&pop, u1, 0.1f, 1000, &fired) == SPIKE_OK);
    CHECK(!fired);
    /* Rejected deliveries change no unit state. */
    long firings_before = pop.units[u0].firings;
    CHECK(spike_pop_deliver(&pop, 42, 1.0f, 2000, &fired) ==
          SPIKE_ERR_RANGE);
    CHECK(spike_pop_deliver(&pop, u0, INFINITY, 2000, &fired) ==
          SPIKE_ERR_INVALID);
    CHECK(pop.units[u0].firings == firings_before);
    check_invariants(&pop);
    w = spike_pop_work(&pop);
    CHECK(w.events_offered == 5);
    CHECK(w.events_delivered == 3);
    CHECK(w.deliveries_rejected == 2);
    CHECK(w.units_woken == 3);
    CHECK(w.fired == 1 && w.absorbed == 2);
    CHECK(spike_pop_firing_permille(&pop) == 333);
    CHECK(spike_pop_active_units(&pop) == 1);

    /* Decay sweep counts one op per unit. */
    CHECK(spike_pop_decay_all(&pop, 5000) == 2);
    CHECK(spike_pop_work(&pop).decay_ops == 2);

    /* Reset zeroes counters, keeps units and encoder state:
     * the channel is still primed at 9.6, so 9.7 stays quiet. */
    spike_pop_reset_work(&pop);
    w = spike_pop_work(&pop);
    CHECK(w.samples_checked == 0 && w.units_woken == 0);
    CHECK(spike_pop_encode(&pop, ch, 9.7f, 0.5f, &emitted, &amplitude) ==
          SPIKE_OK);
    CHECK(!emitted);
    check_invariants(&pop);

    /* Capacity fails closed. */
    SpikePopulation big;
    spike_pop_init(&big);
    for (size_t i = 0; i < SPIKE_POP_MAX_UNITS; i++) {
        CHECK(spike_pop_add_unit(&big, 1.0f, 0.0f, 0, 0, NULL) == SPIKE_OK);
    }
    CHECK(spike_pop_add_unit(&big, 1.0f, 0.0f, 0, 0, NULL) ==
          SPIKE_ERR_FULL);
    for (size_t i = 0; i < SPIKE_POP_MAX_CHANNELS; i++) {
        CHECK(spike_pop_add_channel(&big, NULL) == SPIKE_OK);
    }
    CHECK(spike_pop_add_channel(&big, NULL) == SPIKE_ERR_FULL);

    /* Null population is safe everywhere. */
    spike_pop_init(NULL);
    spike_pop_reset_work(NULL);
    CHECK(spike_pop_decay_all(NULL, 0) == 0);
    CHECK(spike_pop_work(NULL).fired == 0);
    CHECK(spike_pop_deliver(NULL, 0, 1.0f, 0, NULL) == SPIKE_ERR_INVALID);

    if (failures) {
        fprintf(stderr, "test_spike_population: %d failure(s)\n", failures);
        return 1;
    }
    printf("test_spike_population: OK\n");
    return 0;
}
