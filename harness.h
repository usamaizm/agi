#ifndef HARNESS_H
#define HARNESS_H

/*
 * harness.h — central runtime integration and wiring layer.
 *
 * Connects the implemented sensor → working-memory → event-bus →
 * episodic-memory path and declares the current fabric topology.
 * It composes existing services; it owns no transport, queue, or module state.
 * See docs/PROTOCOLS.md for the behavior and its current limits.
 */

typedef struct {
    int initialized;
    int connected;
    int handlers_installed;
    int sensor_subscriptions;
    int fabric_links;
    int event_subscriptions;
    int errors;
} HarnessState;

/* Reset the wiring report and fabric topology. Call after module init. */
void harness_init(void);

/* Install handlers, subscriptions, and declared routes. Idempotent.
 * Returns 0 when all configured links are wired, -1 if any failed. */
int harness_connect(void);

/* Reinstall the sensor handler after a supervised module restart. */
int harness_restore_sensor_handler(void);

/* Arm/cancel the reactor-mode periodic sensor timer. The interval is read
 * from AGI_SENSOR_INTERVAL_MS, defaulting to 1000 ms. */
int harness_start_periodic_sensors(void);
void harness_stop_periodic_sensors(void);

/* Read-only diagnostic snapshot of the most recent wiring attempt. */
const HarnessState* harness_state(void);

#endif
