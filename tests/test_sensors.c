#include "sensors.h"
#include "accumulators.h"
#include "port.h"
#include <assert.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

static float fake_value = 0.0f;
static float fake_read(void* ctx) {
    (void)ctx;
    return fake_value;
}

static int feq(float a, float b, float eps) { return fabsf(a - b) <= eps; }

int main(void) {
    PortManager* pm = get_port_manager();
    port_manager_init(pm);
    int port = port_create(pm, "test_sensor_target");
    assert(port >= 0);

    accumulators_init(accumulators_module_state());
    sensors_init(sensors_module_state());
    SensorsState* ss = sensors_module_state();
    /* 3 legacy seeds (no source) + port_queue_depth + process_rss_kb
     * + port_drops_total */
    assert(ss->count == 6);

    /* unattached legacy sensor: honest staleness, no fabricated value */
    float v;
    int64_t ts;
    float precision;
    assert(sensor_read(1, &v, &ts, &precision) == AGI_ERR_STATE);
    assert(v == 0.0f && ts == 0 && precision == 0.0f);

    /* register a real (test) source */
    assert(sensor_register("fake", 200, fake_read, NULL) == AGI_OK);
    assert(ss->count == 7);
    int fake_id = ss->sensors[6].id;
    fake_value = 0.42f;
    assert(sensor_read(fake_id, &v, &ts, &precision) == AGI_OK);
    assert(feq(v, 0.42f, 0.001f));
    assert(ts > 0);
    assert(feq(precision, 1.0f, 0.001f));

    /* unknown id */
    assert(sensor_read(9999, &v, &ts, &precision) == AGI_ERR_NOT_FOUND);

    /* Non-finite thresholds silently disable notifications because the
     * change comparison can never succeed. Reject them without consuming
     * a subscription slot. */
    assert(sensor_subscribe(fake_id, port, NAN) == AGI_ERR_INVALID);
    assert(sensor_subscribe(fake_id, port, INFINITY) == AGI_ERR_INVALID);
    assert(sensor_subscribe(fake_id, port, -INFINITY) == AGI_ERR_INVALID);
    assert(sensor_subscribe(fake_id, port, -0.1f) == AGI_ERR_INVALID);

    /* subscription: notify only past the change threshold */
    assert(sensor_subscribe(fake_id, port, 0.1f) == AGI_OK);
    fake_value = 0.45f;   /* change 0.03 < 0.1: no message */
    sensors_run(sensors_module_state());
    assert(port_available(pm, port) == 0);
    fake_value = 0.60f;   /* change 0.18 >= 0.1: notify */
    sensors_run(sensors_module_state());
    assert(port_available(pm, port) == 1);
    Message msg;
    assert(port_receive(pm, port, &msg) == 0);
    assert(msg.type == MSG_NOTIFY);
    assert(msg.size == sizeof(float));
    float delivered;
    memcpy(&delivered, msg.data, sizeof(delivered));
    assert(feq(delivered, 0.60f, 0.001f));

    /* value tracks the source, not rand() */
    fake_value = 0.60f;
    sensors_run(sensors_module_state());
    assert(sensor_read(fake_id, &v, &ts, &precision) == AGI_OK);
    assert(feq(v, 0.60f, 0.001f));

    /* built-in queue-depth sensor reports the real queue */
    int qid = -1;
    for (int i = 0; i < ss->count; i++) {
        if (strcmp(ss->sensors[i].name, "port_queue_depth") == 0) qid = ss->sensors[i].id;
    }
    assert(qid > 0);
    assert(sensor_read(qid, &v, &ts, &precision) == AGI_OK);
    assert(v >= 0.0f);

    /* homeostatic twin: the fake sensor's accumulator tracks its
     * reading after a run (leak over ~0ms is negligible here) */
    assert(accumulator_find("fake") != NULL);
    fake_value = 0.60f;
    sensors_run(sensors_module_state());
    assert(feq(accumulator_get("fake"), 0.60f, 0.01f));

    /* port_drops_total: force a drop on the target port, then the
     * built-in reports it */
    int did = -1;
    for (int i = 0; i < ss->count; i++) {
        if (strcmp(ss->sensors[i].name, "port_drops_total") == 0) did = ss->sensors[i].id;
    }
    assert(did > 0);
    float one = 1.0f;
    for (int i = 0; i < MAX_MESSAGES + 1; i++) {
        port_send(pm, -1, port, &one, sizeof(one), MSG_NOTIFY);
    }
    assert(port_dropped(pm, port) >= 1);
    sensors_run(sensors_module_state());
    assert(sensor_read(did, &v, &ts, &precision) == AGI_OK);
    assert(v >= 1.0f);

    /* --- Perception conditioning (lane AF) --- */
    SensorStats stats;
    SensorHealth health;
    SensorConditioning cfg;
    assert(sensor_stats(9999, &stats) == AGI_ERR_NOT_FOUND);
    assert(sensor_stats(fake_id, NULL) == AGI_ERR_INVALID);
    assert(sensor_health(1, 1000, 100, &health) == AGI_OK);
    assert(health == SENSOR_HEALTH_UNKNOWN); /* legacy, no source */
    assert(sensor_health(fake_id, 1000, 0, &health) == AGI_ERR_INVALID);

    /* calibration + range: raw 10 -> 10*2+1 = 21, inside [0,25] */
    memset(&cfg, 0, sizeof(cfg));
    cfg.has_range = 1; cfg.range_min = 0.0f; cfg.range_max = 25.0f;
    cfg.scale = 2.0f; cfg.offset = 1.0f;
    assert(sensor_configure(fake_id, &cfg) == AGI_OK);
    SensorConditioning got;
    assert(sensor_conditioning(fake_id, &got) == AGI_OK);
    assert(got.has_range == 1 && feq(got.scale, 2.0f, 0.001f));
    fake_value = 10.0f;
    assert(sensor_read(fake_id, &v, &ts, &precision) == AGI_OK);
    assert(feq(v, 21.0f, 0.001f));
    int64_t good_ts = ts;

    /* out of range (raw 20 -> 41): rejected, last good preserved */
    fake_value = 20.0f;
    assert(sensor_read(fake_id, &v, &ts, &precision) == AGI_ERR_STATE);
    assert(feq(v, 21.0f, 0.001f) && ts == good_ts);

    /* non-finite: rejected, never delivered, counted separately */
    fake_value = NAN;
    assert(sensor_read(fake_id, &v, &ts, &precision) == AGI_ERR_STATE);
    assert(feq(v, 21.0f, 0.001f));
    fake_value = INFINITY;
    sensors_run(sensors_module_state());
    assert(sensor_stats(fake_id, &stats) == AGI_OK);
    assert(stats.rejected_range == 1);
    assert(stats.rejected_nonfinite == 2);
    assert(stats.consecutive_rejects == 3);

    /* Finite double calibration can overflow when narrowed to float. */
    memset(&cfg, 0, sizeof(cfg));
    cfg.scale = FLT_MAX;
    assert(sensor_configure(fake_id, &cfg) == AGI_OK);
    fake_value = FLT_MAX;
    assert(sensor_read(fake_id, &v, &ts, &precision) == AGI_ERR_STATE);
    assert(feq(v, 21.0f, 0.001f)); /* last accepted sample is preserved */
    assert(sensor_stats(fake_id, &stats) == AGI_OK);
    assert(stats.rejected_nonfinite == 3);
    assert(stats.consecutive_rejects == 4);

    /* Restore the original calibration for the remaining recovery checks. */
    memset(&cfg, 0, sizeof(cfg));
    cfg.has_range = 1; cfg.range_min = 0.0f; cfg.range_max = 25.0f;
    cfg.scale = 2.0f; cfg.offset = 1.0f;
    assert(sensor_configure(fake_id, &cfg) == AGI_OK);

    assert(sensor_health(fake_id, stats.last_accepted_ms, 100000, &health) == AGI_OK);
    assert(health == SENSOR_HEALTH_FAULT);

    /* invalid conditioning is rejected with config untouched */
    cfg.scale = 0.0f;
    assert(sensor_configure(fake_id, &cfg) == AGI_ERR_INVALID);
    cfg.scale = 2.0f; cfg.range_min = 30.0f; /* min > max */
    assert(sensor_configure(fake_id, &cfg) == AGI_ERR_INVALID);
    assert(sensor_conditioning(fake_id, &got) == AGI_OK);
    assert(feq(got.range_min, 0.0f, 0.001f) && feq(got.scale, 2.0f, 0.001f));
    assert(sensor_set_precision(fake_id, NAN) == AGI_ERR_INVALID);

    /* recovery clears consecutive rejects; health fresh then stale */
    fake_value = 5.0f; /* -> 11 */
    assert(sensor_read(fake_id, &v, &ts, &precision) == AGI_OK);
    assert(feq(v, 11.0f, 0.001f));
    assert(sensor_stats(fake_id, &stats) == AGI_OK);
    assert(stats.consecutive_rejects == 0);
    assert(stats.min_value <= 11.0f && stats.max_value >= 21.0f);
    assert(sensor_health(fake_id, stats.last_accepted_ms, 1000, &health) == AGI_OK);
    assert(health == SENSOR_HEALTH_FRESH);
    assert(sensor_health(fake_id, stats.last_accepted_ms + 1001, 1000,
                         &health) == AGI_OK);
    assert(health == SENSOR_HEALTH_STALE);
    assert(sensor_health(fake_id, stats.last_accepted_ms - 1, 1000,
                         &health) == AGI_ERR_INVALID);

    /* median-of-3 suppresses a single spike */
    memset(&cfg, 0, sizeof(cfg));
    cfg.scale = 1.0f; cfg.median_filter = 1;
    assert(sensor_configure(fake_id, &cfg) == AGI_OK);
    fake_value = 1.0f;
    assert(sensor_read(fake_id, &v, NULL, NULL) == AGI_OK && feq(v, 1.0f, 0.001f));
    fake_value = 2.0f;
    assert(sensor_read(fake_id, &v, NULL, NULL) == AGI_OK && feq(v, 2.0f, 0.001f));
    fake_value = 100.0f; /* spike: median(1,2,100) = 2 */
    assert(sensor_read(fake_id, &v, NULL, NULL) == AGI_OK && feq(v, 2.0f, 0.001f));
    fake_value = 3.0f;   /* median(2,100,3) = 3 */
    assert(sensor_read(fake_id, &v, NULL, NULL) == AGI_OK && feq(v, 3.0f, 0.001f));

    /* built-ins carry a non-negative range */
    assert(sensor_conditioning(qid, &got) == AGI_OK);
    assert(got.has_range == 1 && got.range_min == 0.0f);

    /* re-registering resets conditioning and statistics */
    assert(sensor_register("fake", 200, fake_read, NULL) == AGI_OK);
    assert(sensor_conditioning(fake_id, &got) == AGI_OK);
    assert(got.has_range == 0 && got.median_filter == 0 &&
           feq(got.scale, 1.0f, 0.001f));
    assert(sensor_stats(fake_id, &stats) == AGI_OK);
    assert(stats.accepted == 0 && stats.rejected_nonfinite == 0);
    assert(sensor_health(fake_id, 1000, 100, &health) == AGI_OK);
    assert(health == SENSOR_HEALTH_UNKNOWN);


    /* --- Handler tranche 3: timer/command sampling + publish --- */
    while (port_available(pm, port) > 0) {
        assert(port_receive(pm, port, &msg) == 0);
    }
    SensorsSampleSummary summary;
    SensorsSampleSummary summary_before;
    sensors_last_sample_summary(&summary_before);
    assert(sensor_stats(fake_id, &stats) == AGI_OK && stats.accepted == 0);

    /* Malformed messages fail closed and sample nothing. */
    Message hmsg;
    uint32_t bad_magic = 0;
    memset(&hmsg, 0, sizeof(hmsg));
    hmsg.type = MSG_TIMER;
    hmsg.size = sizeof(bad_magic);
    memcpy(hmsg.data, &bad_magic, sizeof(bad_magic));
    assert(sensors_handle_message(&hmsg) == -1);
    hmsg.size = sizeof(bad_magic) - 1;
    assert(sensors_handle_message(&hmsg) == -1);
    hmsg.type = MSG_NOTIFY;
    hmsg.size = sizeof(bad_magic);
    assert(sensors_handle_message(&hmsg) == -1);
    assert(sensors_handle_message(NULL) == -1);
    SensorsCommand cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.magic = SENSORS_COMMAND_MAGIC;
    cmd.op = 99;
    memset(&hmsg, 0, sizeof(hmsg));
    hmsg.type = MSG_REQUEST;
    hmsg.from_port = -1;  /* system: no reply port */
    hmsg.size = sizeof(cmd);
    memcpy(hmsg.data, &cmd, sizeof(cmd));
    assert(sensors_handle_message(&hmsg) == -1);
    cmd.op = SENSORS_OP_SAMPLE_ONE;
    cmd.sensor_id = 9999;               /* unknown id */
    memcpy(hmsg.data, &cmd, sizeof(cmd));
    assert(sensors_handle_message(&hmsg) == -1);
    cmd.sensor_id = 1;                  /* legacy seed, no source */
    memcpy(hmsg.data, &cmd, sizeof(cmd));
    assert(sensors_handle_message(&hmsg) == -1);
    assert(sensor_stats(fake_id, &stats) == AGI_OK && stats.accepted == 0);
    sensors_last_sample_summary(&summary);
    assert(summary.sampled == summary_before.sampled &&
           summary.accepted == summary_before.accepted);

    /* Timer handler samples through conditioning and publishes:
     * fake 0.9 crosses the 0.1 subscription threshold from 0.60. */
    fake_value = 0.9f;
    uint32_t timer_magic = SENSORS_TIMER_MAGIC;
    memset(&hmsg, 0, sizeof(hmsg));
    hmsg.type = MSG_TIMER;
    hmsg.size = sizeof(timer_magic);
    memcpy(hmsg.data, &timer_magic, sizeof(timer_magic));
    assert(sensors_handle_message(&hmsg) == 0);
    assert(sensor_stats(fake_id, &stats) == AGI_OK && stats.accepted == 1);
    sensors_last_sample_summary(&summary);
    assert(summary.sampled == 4);       /* 3 built-ins + fake */
    assert(summary.accepted == 4 && summary.rejected == 0);
    assert(summary.notified >= 1);
    assert(port_available(pm, port) == 1);
    assert(port_receive(pm, port, &msg) == 0);
    assert(msg.type == MSG_NOTIFY && msg.size == sizeof(float));
    memcpy(&delivered, msg.data, sizeof(delivered));
    assert(feq(delivered, 0.9f, 0.001f));

    /* The kernel's post-activation run is coalesced: no double
     * sample. The next direct run samples normally again. */
    sensors_run(sensors_module_state());
    assert(sensor_stats(fake_id, &stats) == AGI_OK && stats.accepted == 1);
    sensors_run(sensors_module_state());
    assert(sensor_stats(fake_id, &stats) == AGI_OK && stats.accepted == 2);

    /* SAMPLE_ONE publishes just that sensor. */
    fake_value = 1.3f;
    cmd.op = SENSORS_OP_SAMPLE_ONE;
    cmd.sensor_id = fake_id;
    memset(&hmsg, 0, sizeof(hmsg));
    hmsg.type = MSG_REQUEST;
    hmsg.from_port = -1;  /* system: no reply port */
    hmsg.size = sizeof(cmd);
    memcpy(hmsg.data, &cmd, sizeof(cmd));
    assert(sensors_handle_message(&hmsg) == 0);
    assert(sensor_stats(fake_id, &stats) == AGI_OK && stats.accepted == 3);
    sensors_last_sample_summary(&summary);
    assert(summary.sampled == 1 && summary.accepted == 1 &&
           summary.rejected == 0 && summary.notified == 1);
    assert(port_available(pm, port) == 1);
    assert(port_receive(pm, port, &msg) == 0);
    memcpy(&delivered, msg.data, sizeof(delivered));
    assert(feq(delivered, 1.3f, 0.001f));
    sensors_run(sensors_module_state());   /* coalesced */
    assert(sensor_stats(fake_id, &stats) == AGI_OK && stats.accepted == 3);

    /* Conditioning reject via handler: counted, never published,
     * last accepted preserved, and a later direct run still runs. */
    memset(&cfg, 0, sizeof(cfg));
    cfg.has_range = 1; cfg.range_min = 0.0f; cfg.range_max = 1.0f;
    cfg.scale = 1.0f;
    assert(sensor_configure(fake_id, &cfg) == AGI_OK);
    fake_value = 5.0f;
    assert(sensors_handle_message(&hmsg) == -1);
    assert(sensor_stats(fake_id, &stats) == AGI_OK);
    assert(stats.accepted == 3 && stats.rejected_range == 1 &&
           stats.consecutive_rejects == 1);
    sensors_last_sample_summary(&summary);
    assert(summary.sampled == 1 && summary.accepted == 0 &&
           summary.rejected == 1 && summary.notified == 0);
    assert(port_available(pm, port) == 0);
    sensors_run(sensors_module_state());   /* not suppressed */
    assert(sensor_stats(fake_id, &stats) == AGI_OK &&
           stats.rejected_range == 2 && stats.consecutive_rejects == 2);
    assert(sensors_handle_message(&hmsg) == -1);
    assert(sensor_stats(fake_id, &stats) == AGI_OK &&
           stats.consecutive_rejects == 3);
    /* Fault health observable from handler-driven samples alone. */
    assert(sensor_health(fake_id, stats.last_accepted_ms, 100000,
                         &health) == AGI_OK);
    assert(health == SENSOR_HEALTH_FAULT);

    /* Recovery via SAMPLE_ALL; fresh then stale health. */
    memset(&cfg, 0, sizeof(cfg));
    cfg.scale = 1.0f;
    assert(sensor_configure(fake_id, &cfg) == AGI_OK);
    fake_value = 0.5f;
    cmd.op = SENSORS_OP_SAMPLE_ALL;
    cmd.sensor_id = 0;
    memcpy(hmsg.data, &cmd, sizeof(cmd));
    assert(sensors_handle_message(&hmsg) == 0);
    assert(sensor_stats(fake_id, &stats) == AGI_OK &&
           stats.consecutive_rejects == 0);
    assert(sensor_health(fake_id, stats.last_accepted_ms, 1000,
                         &health) == AGI_OK);
    assert(health == SENSOR_HEALTH_FRESH);
    assert(sensor_health(fake_id, stats.last_accepted_ms + 1001, 1000,
                         &health) == AGI_OK);
    assert(health == SENSOR_HEALTH_STALE);
    sensors_run(sensors_module_state());   /* coalesced */

    port_manager_destroy(pm);
    printf("test_sensors: OK\n");
    return 0;
}
