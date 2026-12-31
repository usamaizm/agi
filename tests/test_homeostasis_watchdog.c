#include "homeostasis_regulation.h"
#include "watchdog_monitor.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void test_homeostasis(void) {
    HomeostasisRegulationState s;
    homeostasis_regulation_init(&s);
    double correction = -999.0;

    /* Invalid contracts reject. */
    assert(homeostasis_regulation_configure(&s, "energy", 0.5, 0.6, 0.4,
                                            1.0, 0.0, 0.1, 1.0) == -1);
    assert(homeostasis_regulation_configure(&s, "energy", 0.5, 0.4, 0.6,
                                            0.0, 0.0, 0.1, 1.0) == -1);
    assert(homeostasis_regulation_configure(&s, "", 0.5, 0.4, 0.6, 1.0,
                                            0.0, 0.1, 1.0) == -1);
    assert(s.count == 0);

    assert(homeostasis_regulation_configure(&s, "energy", 0.5, 0.4, 0.6,
                                            1.0, 0.5, 0.1, 0.2) == 0);
    assert(s.count == 1 && s.unobserved_count == 1);
    assert(homeostasis_regulation_age_ms(&s, "energy", 100) == -1);

    /* In band: exactly zero correction. */
    assert(homeostasis_regulation_observe(&s, "energy", 0.55, 100,
                                          &correction) == 0);
    assert(correction == 0.0);
    assert(s.in_band_count == 1 && s.out_of_band_count == 0);
    assert(homeostasis_regulation_age_ms(&s, "energy", 250) == 150);

    /* Low: positive correction, capped at max_step. */
    assert(homeostasis_regulation_observe(&s, "energy", 0.0, 200,
                                          &correction) == 0);
    assert(correction == 0.1);
    assert(s.out_of_band_count == 1);
    assert(fabs(s.worst_normalized_deviation - 2.0) < 1e-9);

    /* High: negative correction, capped; integral anti-windup holds. */
    for (int i = 0; i < 50; i++) {
        assert(homeostasis_regulation_observe(&s, "energy", 1.0,
                                              300 + i, &correction) == 0);
        assert(correction >= -0.1 && correction <= 0.1);
    }
    const HomeostasisRegulationVariable* v =
        homeostasis_regulation_find(&s, "energy");
    assert(v && v->integral >= -0.2 && v->integral <= 0.2);
    assert(v->status == HOMEOSTASIS_REGULATION_HIGH);

    /* Recovery in band zeroes correction and integral. */
    assert(homeostasis_regulation_observe(&s, "energy", 0.5, 1000,
                                          &correction) == 0);
    assert(correction == 0.0 && v->integral == 0.0);

    /* Unknown / non-finite / backwards reject untouched. */
    int64_t before = s.total_observations;
    assert(homeostasis_regulation_observe(&s, "nope", 0.5, 1001,
                                          NULL) == -1);
    assert(homeostasis_regulation_observe(&s, "energy", NAN, 1001,
                                          NULL) == -1);
    assert(homeostasis_regulation_observe(&s, "energy", 0.5, 999,
                                          NULL) == -1);
    assert(s.total_observations == before);
    assert(s.rejected_observations == 3);

    /* Handler: configure + observe by message; malformed rejects. */
    homeostasis_regulation_init(homeostasis_regulation_module_state());
    HomeostasisRegulationCommandMsg cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.magic = HOMEOSTASIS_REGULATION_MAGIC;
    cmd.op = HOMEOSTASIS_REGULATION_OP_CONFIGURE;
    strcpy(cmd.name, "temperature");
    cmd.setpoint = 20.0;
    cmd.low = 18.0;
    cmd.high = 22.0;
    cmd.proportional_gain = 0.5;
    cmd.max_step = 2.0;
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = MSG_NOTIFY;
    msg.size = sizeof(cmd);
    memcpy(msg.data, &cmd, sizeof(cmd));
    assert(homeostasis_regulation_handle_message(&msg) == 0);
    cmd.op = HOMEOSTASIS_REGULATION_OP_OBSERVE;
    cmd.value = 30.0;
    cmd.now_ms = 10;
    memcpy(msg.data, &cmd, sizeof(cmd));
    assert(homeostasis_regulation_handle_message(&msg) == 0);
    v = homeostasis_regulation_find(
        homeostasis_regulation_module_state(), "temperature");
    assert(v && v->status == HOMEOSTASIS_REGULATION_HIGH);
    assert(v->correction == -2.0);
    msg.is_remote = 1;
    assert(homeostasis_regulation_handle_message(&msg) == -1);
    msg.is_remote = 0;
    msg.type = MSG_REQUEST;
    assert(homeostasis_regulation_handle_message(&msg) == -1);
    assert(homeostasis_regulation_handle_message(NULL) == -1);
}

static void test_watchdog(void) {
    WatchdogMonitorState s;
    watchdog_monitor_init(&s);

    assert(watchdog_monitor_register(&s, "lane", 0, 0) == -1);
    assert(watchdog_monitor_register(&s, "", 100, 0) == -1);
    assert(watchdog_monitor_register(&s, "lane", 100, 1000) == 0);
    assert(s.count == 1 && s.unknown_count == 1);
    assert(watchdog_monitor_time_to_deadline_ms(&s, "lane", 1000) == 100);
    assert(watchdog_monitor_time_to_deadline_ms(&s, "nope", 0) ==
           INT64_MIN);

    /* Never beaten: expires from registration, episode counted once. */
    assert(watchdog_monitor_check(&s, 1100) == 0);
    assert(watchdog_monitor_check(&s, 1101) == 1);
    assert(watchdog_monitor_check(&s, 5000) == 1);
    const WatchdogMonitorWatch* w = watchdog_monitor_find(&s, "lane");
    assert(w && w->expiry_episodes == 1);
    assert(s.total_expiry_episodes == 1);

    /* Beat revives; silence expires again as a second episode. */
    assert(watchdog_monitor_beat(&s, "lane", 5100) == 0);
    assert(s.alive_count == 1 && s.expired_count == 0);
    assert(watchdog_monitor_check(&s, 5200) == 0);
    assert(watchdog_monitor_check(&s, 5201) == 1);
    assert(w->expiry_episodes == 2 && w->beats == 1);

    /* Backwards time and unknown names fail closed. */
    assert(watchdog_monitor_beat(&s, "lane", 5099) == -1);
    assert(watchdog_monitor_beat(&s, "nope", 5300) == -1);
    assert(watchdog_monitor_check(&s, 5200) == -1);
    assert(w->beats == 1);

    /* Handler: register/beat/check by message. */
    watchdog_monitor_init(watchdog_monitor_module_state());
    WatchdogMonitorCommandMsg cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.magic = WATCHDOG_MONITOR_MAGIC;
    cmd.op = WATCHDOG_MONITOR_OP_REGISTER;
    strcpy(cmd.name, "producer");
    cmd.interval_ms = 50;
    cmd.now_ms = 0;
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = MSG_NOTIFY;
    msg.size = sizeof(cmd);
    memcpy(msg.data, &cmd, sizeof(cmd));
    assert(watchdog_monitor_handle_message(&msg) == 0);
    cmd.op = WATCHDOG_MONITOR_OP_BEAT;
    cmd.now_ms = 10;
    memcpy(msg.data, &cmd, sizeof(cmd));
    assert(watchdog_monitor_handle_message(&msg) == 0);
    cmd.op = WATCHDOG_MONITOR_OP_CHECK;
    cmd.now_ms = 100;
    memcpy(msg.data, &cmd, sizeof(cmd));
    assert(watchdog_monitor_handle_message(&msg) == 0);
    w = watchdog_monitor_find(watchdog_monitor_module_state(), "producer");
    assert(w && w->status == WATCHDOG_MONITOR_EXPIRED);
    msg.is_remote = 1;
    assert(watchdog_monitor_handle_message(&msg) == -1);
    assert(watchdog_monitor_handle_message(NULL) == -1);
}

int main(void) {
    test_homeostasis();
    test_watchdog();
    printf("test_homeostasis_watchdog: OK\n");
    return 0;
}
