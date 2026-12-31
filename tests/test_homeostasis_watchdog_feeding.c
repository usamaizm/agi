#include "homeostasis_watchdog_feeding.h"
#include "clock.h"
#include "sensors.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int failures = 0;
#define CHECK(cond) do { \
    if (!(cond)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
                   failures++; } \
} while (0)

int main(void) {
    HomeostasisWatchdogFeedingConfig config;
    homeostasis_watchdog_feeding_default_config(&config);
    CHECK(config.rss_high <= 0.0); /* no invented RSS cap */

    static HomeostasisWatchdogFeeder feeder;
    CHECK(homeostasis_watchdog_feeding_init(&feeder, &config, 1000) == 0);

    HomeostasisWatchdogFeedReport report;
    /* In-band measured values feed and beat; correction exactly 0. */
    CHECK(homeostasis_watchdog_feeding_feed_values(
              &feeder, 10.0, 0.0, -1.0, 1000, &report) == 0);
    CHECK(report.fed_queue == 1 && report.fed_drops == 1);
    CHECK(report.queue_correction == 0.0);
    CHECK(report.expired_watches == 0);
    CHECK(feeder.watchdog.alive_count == 2);

    /* Out-of-band queue: bounded negative correction recommendation. */
    CHECK(homeostasis_watchdog_feeding_feed_values(
              &feeder, 200.0, 5.0, -1.0, 2000, &report) == 0);
    CHECK(report.queue_correction < 0.0 && report.queue_correction >= -32.0);
    CHECK(report.drops_correction < 0.0);
    const HomeostasisRegulationVariable* queue =
        homeostasis_regulation_find(&feeder.homeostasis, "queue_depth");
    CHECK(queue && queue->status == HOMEOSTASIS_REGULATION_HIGH);

    /* Unavailable + non-finite: counted, not fed, no heartbeat. */
    int64_t beats_before = feeder.watchdog.total_beats;
    CHECK(homeostasis_watchdog_feeding_feed_values(
              &feeder, -1.0, NAN, -1.0, 3000, &report) == 0);
    CHECK(report.fed_queue == 0 && report.fed_drops == 0);
    CHECK(report.unavailable == 1 && report.rejected == 1);
    CHECK(feeder.watchdog.total_beats == beats_before);

    /* Silence expires: last beats at 2000, interval 5000. */
    CHECK(homeostasis_watchdog_feeding_feed_values(
              &feeder, -1.0, -1.0, -1.0, 8000, &report) == 0);
    CHECK(report.expired_watches == 2);
    CHECK(feeder.watchdog.total_expiry_episodes == 2);
    /* A later measured sample revives only its own watch. */
    CHECK(homeostasis_watchdog_feeding_feed_values(
              &feeder, 1.0, -1.0, -1.0, 9000, &report) == 0);
    CHECK(report.expired_watches == 1);

    /* Backwards time refused by the substrates, counted rejected. */
    CHECK(homeostasis_watchdog_feeding_feed_values(
              &feeder, 1.0, 0.0, -1.0, 500, &report) == 0);
    CHECK(report.fed_queue == 0 && report.rejected >= 1);

    /* RSS: measured but unconfigured is unavailable, never fed
     * against an invented cap; configured cap feeds it. */
    static HomeostasisWatchdogFeeder rss_feeder;
    CHECK(homeostasis_watchdog_feeding_init(&rss_feeder, &config, 0) == 0);
    CHECK(homeostasis_watchdog_feeding_feed_values(
              &rss_feeder, 0.0, 0.0, 12345.0, 0, &report) == 0);
    CHECK(report.fed_rss == 0 && report.unavailable == 1);
    config.rss_high = 100000.0;
    CHECK(homeostasis_watchdog_feeding_init(&rss_feeder, &config, 0) == 0);
    CHECK(homeostasis_watchdog_feeding_feed_values(
              &rss_feeder, 0.0, 0.0, 12345.0, 0, &report) == 0);
    CHECK(report.fed_rss == 1 && report.rss_value == 12345.0);

    /* Invalid config fail-closed, feeder untouched. */
    config.queue_high = -1.0;
    static HomeostasisWatchdogFeeder untouched;
    memset(&untouched, 0x5a, sizeof(untouched));
    CHECK(homeostasis_watchdog_feeding_init(&untouched, &config, 0) == -1);
    CHECK(((unsigned char*)&untouched)[0] == 0x5a);

    /* Production sample over the real built-in sensors. */
    sensors_init(sensors_module_state());
    homeostasis_watchdog_feeding_default_config(&config);
    static HomeostasisWatchdogFeeder live;
    int64_t now = clock_now_ms();
    CHECK(homeostasis_watchdog_feeding_init(&live, &config, now) == 0);
    CHECK(homeostasis_watchdog_feeding_sample_builtin_sensors(
              &live, now, &report) == 0);
    CHECK(report.fed_queue == 1 && report.fed_drops == 1);
    CHECK(report.queue_value >= 0.0 && report.drops_value >= 0.0);
    CHECK(report.expired_watches == 0);

    if (failures) { printf("%d failures\n", failures); return 1; }
    printf("test_homeostasis_watchdog_feeding: OK\n");
    return 0;
}
