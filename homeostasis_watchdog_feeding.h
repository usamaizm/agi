#ifndef HOMEOSTASIS_WATCHDOG_FEEDING_H
#define HOMEOSTASIS_WATCHDOG_FEEDING_H

/*
 * homeostasis_watchdog_feeding — measured feeding for the
 * homeostasis_regulation and watchdog_monitor substrates.
 *
 * Those modules deliberately fabricate nothing: homeostasis needs
 * caller-measured values, watchdog needs real heartbeats. This
 * feeder is that caller for the built-in sensors that actually
 * exist on this host: port_queue_depth, port_drops_total, and
 * (when the caller configures a cap in OS units) process_rss_kb.
 *
 * Discipline:
 *  - A value is fed only from an accepted sensor_read() with
 *    precision > 0 and a nonzero timestamp. Unavailable, rejected,
 *    or unmeasured (precision 0) readings are counted and fed to
 *    neither module; a stale last value is never re-fed as fresh.
 *  - A watchdog heartbeat is beaten only when that sensor's
 *    measured sample was accepted in this feed. Silence therefore
 *    stays visible: a sensor that stops producing accepted samples
 *    expires instead of being kept alive by the feeder itself.
 *  - Homeostasis corrections are recommendations recorded in the
 *    report; nothing here actuates, throttles, or restarts
 *    anything. Expiry records a fact; response is the caller's.
 *  - RSS units are OS-defined (KB on Linux, bytes on macOS), so no
 *    default cap is invented: RSS feeding is off until the caller
 *    enables it with a cap in the host's units.
 *
 * Unregistered substrate (like action_gateway): the registry count
 * is unchanged until the integrated module set lands, at which
 * point the carried homeostasis_regulation/watchdog_monitor copies
 * here should be dropped in favour of the registered modules.
 */

#include "homeostasis_regulation.h"
#include "watchdog_monitor.h"
#include <stdint.h>

typedef struct {
    double queue_high;   /* queue depth band is [0, queue_high] */
    double drops_high;   /* drops band is [0, drops_high] */
    double rss_high;     /* <= 0: RSS feeding disabled (default) */
    int64_t watch_interval_ms; /* heartbeat expectation per sensor */
} HomeostasisWatchdogFeedingConfig;

typedef struct {
    HomeostasisRegulationState homeostasis;
    WatchdogMonitorState watchdog;
    HomeostasisWatchdogFeedingConfig config;
    int configured;
    int64_t feeds;
    int64_t fed_queue;
    int64_t fed_drops;
    int64_t fed_rss;
    int64_t unavailable;
    int64_t rejected;
} HomeostasisWatchdogFeeder;

typedef struct {
    int fed_queue;
    int fed_drops;
    int fed_rss;
    int unavailable;
    int rejected;
    double queue_value;
    double queue_correction;
    double drops_value;
    double drops_correction;
    double rss_value;
    double rss_correction;
    int expired_watches; /* after the check at now_ms; -1 if refused */
} HomeostasisWatchdogFeedReport;

/* Defaults: queue band [0,64], drops band [0,1], RSS disabled,
 * watch interval 5000 ms. */
void homeostasis_watchdog_feeding_default_config(
    HomeostasisWatchdogFeedingConfig* config);

/* Configure variables and watches. now_ms is the registration
 * instant for the watches. Returns 0, or -1 fail-closed with the
 * feeder untouched on invalid config. */
int homeostasis_watchdog_feeding_init(
    HomeostasisWatchdogFeeder* feeder,
    const HomeostasisWatchdogFeedingConfig* config, int64_t now_ms);

/* Feed one set of caller-measured values. A negative value means
 * "unavailable this round" for that sensor (counted, not fed, no
 * heartbeat); non-finite values are rejected counted. now_ms must
 * not go backwards. Returns 0, or -1 on invalid feeder/time. */
int homeostasis_watchdog_feeding_feed_values(
    HomeostasisWatchdogFeeder* feeder, double queue_depth,
    double drops_total, double rss, int64_t now_ms,
    HomeostasisWatchdogFeedReport* report);

/* Production sample: read the built-in sensors (sensors_init must
 * have run) and feed only accepted, precision > 0, timestamped
 * readings. now_ms is the caller's monotonic clock for the
 * watchdog check. Returns 0, or -1 fail-closed. */
int homeostasis_watchdog_feeding_sample_builtin_sensors(
    HomeostasisWatchdogFeeder* feeder, int64_t now_ms,
    HomeostasisWatchdogFeedReport* report);

#endif
