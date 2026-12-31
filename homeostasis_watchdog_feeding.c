#include "homeostasis_watchdog_feeding.h"

#include "sensors.h"

#include <math.h>
#include <string.h>

#define FEED_QUEUE "queue_depth"
#define FEED_DROPS "drops_total"
#define FEED_RSS "process_rss"
#define WATCH_QUEUE "sensor_queue_depth"
#define WATCH_DROPS "sensor_drops_total"
#define WATCH_RSS "sensor_process_rss"

void homeostasis_watchdog_feeding_default_config(
    HomeostasisWatchdogFeedingConfig* config) {
    if (!config) return;
    config->queue_high = 64.0;
    config->drops_high = 1.0;
    config->rss_high = 0.0; /* units are OS-defined; caller opts in */
    config->watch_interval_ms = 5000;
}

static int config_valid(const HomeostasisWatchdogFeedingConfig* c) {
    return c && isfinite(c->queue_high) && c->queue_high > 0.0 &&
           isfinite(c->drops_high) && c->drops_high > 0.0 &&
           isfinite(c->rss_high) && c->watch_interval_ms > 0;
}

int homeostasis_watchdog_feeding_init(
    HomeostasisWatchdogFeeder* feeder,
    const HomeostasisWatchdogFeedingConfig* config, int64_t now_ms) {
    if (!feeder || !config_valid(config) || now_ms < 0) return -1;
    HomeostasisWatchdogFeeder candidate;
    memset(&candidate, 0, sizeof(candidate));
    candidate.config = *config;
    /* Setpoint 0: an empty queue and no drops are the aim; the band
     * is the tolerated excursion. Gains are bounded recommendations,
     * capped per step so one sample cannot demand a huge correction. */
    if (homeostasis_regulation_configure(&candidate.homeostasis, FEED_QUEUE,
                                         0.0, 0.0, config->queue_high,
                                         0.5, 0.0, 32.0, 0.0) != 0 ||
        homeostasis_regulation_configure(&candidate.homeostasis, FEED_DROPS,
                                         0.0, 0.0, config->drops_high,
                                         0.5, 0.0, 16.0, 0.0) != 0)
        return -1;
    if (config->rss_high > 0.0 &&
        homeostasis_regulation_configure(&candidate.homeostasis, FEED_RSS,
                                         0.0, 0.0, config->rss_high,
                                         0.5, 0.0, config->rss_high / 4.0,
                                         0.0) != 0)
        return -1;
    if (watchdog_monitor_register(&candidate.watchdog, WATCH_QUEUE,
                                  config->watch_interval_ms, now_ms) != 0 ||
        watchdog_monitor_register(&candidate.watchdog, WATCH_DROPS,
                                  config->watch_interval_ms, now_ms) != 0)
        return -1;
    if (config->rss_high > 0.0 &&
        watchdog_monitor_register(&candidate.watchdog, WATCH_RSS,
                                  config->watch_interval_ms, now_ms) != 0)
        return -1;
    candidate.configured = 1;
    *feeder = candidate;
    return 0;
}

static void feed_one(HomeostasisWatchdogFeeder* feeder, const char* variable,
                     const char* watch, double value, int64_t now_ms,
                     int* fed, double* value_out, double* correction_out,
                     HomeostasisWatchdogFeedReport* report) {
    *fed = 0;
    *value_out = 0.0;
    *correction_out = 0.0;
    if (value < 0.0) { /* caller-declared unavailable */
        report->unavailable++;
        feeder->unavailable++;
        return;
    }
    if (!isfinite(value)) {
        report->rejected++;
        feeder->rejected++;
        return;
    }
    double correction = 0.0;
    if (homeostasis_regulation_observe(&feeder->homeostasis, variable, value,
                                       now_ms, &correction) != 0) {
        report->rejected++;
        feeder->rejected++;
        return;
    }
    /* Heartbeat only on an accepted measured sample. */
    if (watchdog_monitor_beat(&feeder->watchdog, watch, now_ms) != 0) {
        report->rejected++;
        feeder->rejected++;
        return;
    }
    *fed = 1;
    *value_out = value;
    *correction_out = correction;
}

int homeostasis_watchdog_feeding_feed_values(
    HomeostasisWatchdogFeeder* feeder, double queue_depth,
    double drops_total, double rss, int64_t now_ms,
    HomeostasisWatchdogFeedReport* report) {
    if (!feeder || !feeder->configured || !report || now_ms < 0) return -1;
    memset(report, 0, sizeof(*report));
    feed_one(feeder, FEED_QUEUE, WATCH_QUEUE, queue_depth, now_ms,
             &report->fed_queue, &report->queue_value,
             &report->queue_correction, report);
    feed_one(feeder, FEED_DROPS, WATCH_DROPS, drops_total, now_ms,
             &report->fed_drops, &report->drops_value,
             &report->drops_correction, report);
    if (feeder->config.rss_high > 0.0) {
        feed_one(feeder, FEED_RSS, WATCH_RSS, rss, now_ms, &report->fed_rss,
                 &report->rss_value, &report->rss_correction, report);
    } else if (rss >= 0.0) {
        /* Measured but no cap configured: counted unavailable for
         * regulation, never fed against an invented limit. */
        report->unavailable++;
        feeder->unavailable++;
    }
    feeder->fed_queue += report->fed_queue;
    feeder->fed_drops += report->fed_drops;
    feeder->fed_rss += report->fed_rss;
    feeder->feeds++;
    report->expired_watches =
        watchdog_monitor_check(&feeder->watchdog, now_ms);
    return 0;
}

static double read_builtin(const char* name) {
    int id = sensor_id_by_name(name);
    if (id < 0) return -1.0;
    float value = 0.0f;
    int64_t timestamp_ms = 0;
    float precision = 0.0f;
    if (sensor_read(id, &value, &timestamp_ms, &precision) != AGI_OK)
        return -1.0;
    /* Precision 0 means unmeasured on this host; timestamp 0 means
     * never accepted. Neither is a measurement to feed. */
    if (precision <= 0.0f || timestamp_ms <= 0 || !isfinite(value) ||
        value < 0.0f)
        return -1.0;
    return (double)value;
}

int homeostasis_watchdog_feeding_sample_builtin_sensors(
    HomeostasisWatchdogFeeder* feeder, int64_t now_ms,
    HomeostasisWatchdogFeedReport* report) {
    if (!feeder || !feeder->configured || !report) return -1;
    double queue = read_builtin("port_queue_depth");
    double drops = read_builtin("port_drops_total");
    double rss = feeder->config.rss_high > 0.0
                     ? read_builtin("process_rss_kb")
                     : -1.0;
    return homeostasis_watchdog_feeding_feed_values(feeder, queue, drops, rss,
                                                    now_ms, report);
}
