/* Dummy-handler tranche 8: observability-cluster handlers
 * (telemetry, health, health_check, health_checks, metric,
 * metrics). Pins each handler's contract: accepted signal records
 * exactly the producer-reported state; unknown type, malformed/
 * truncated payload, nonzero padding, unknown names, non-finite
 * or out-of-range values, duplicates, overflow, and full tables
 * are rejected (-1) with state untouched — fail-closed, never
 * absorbed. No health score, ok flag, count, or metric is
 * fabricated, and ticking drifts nothing. */

#include "telemetry.h"
#include "health.h"
#include "health_check.h"
#include "health_checks.h"
#include "metric.h"
#include "metrics.h"
#include "port.h"

#include <assert.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static Message binary_msg(MessageType type, const void* payload,
                          size_t size) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = type;
    msg.from_port = -1;
    msg.size = size;
    memcpy(msg.data, payload, size);
    return msg;
}

int main(void) {
    /* telemetry: delta applied exactly; overflow, full table,
     * truncation, padding, and type reject untouched. */
    TelemetryState* telemetry = telemetry_module_state();
    telemetry_init(telemetry);
    TelemetryCounterMsg counter = {0};
    strcpy(counter.name, "messages_sent");
    counter.delta = 3;
    Message m = binary_msg(MSG_NOTIFY, &counter, sizeof(counter));
    assert(telemetry_handle_message(&m) == 0);
    assert(telemetry_get(telemetry, "messages_sent") == 3);
    counter.delta = -1;
    m = binary_msg(MSG_NOTIFY, &counter, sizeof(counter));
    assert(telemetry_handle_message(&m) == 0);
    assert(telemetry_get(telemetry, "messages_sent") == 2);
    assert(telemetry_inc(telemetry, "big", LONG_MAX) == 0);
    assert(telemetry_inc(telemetry, "big", 1) == -1); /* overflow */
    assert(telemetry_get(telemetry, "big") == LONG_MAX);
    assert(telemetry_inc(telemetry, "small", LONG_MIN) == 0);
    assert(telemetry_inc(telemetry, "small", -1) == -1);
    assert(telemetry_get(telemetry, "small") == LONG_MIN);
    char long_name[80];
    memset(long_name, 'a', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    int counters_before = telemetry->counter_count;
    assert(telemetry_inc(telemetry, long_name, 1) == -1);
    assert(telemetry->counter_count == counters_before);
    memset(&counter, 0, sizeof(counter));
    strcpy(counter.name, "padded");
    counter.name[20] = 'x'; /* nonzero padding */
    counter.delta = 1;
    m = binary_msg(MSG_NOTIFY, &counter, sizeof(counter));
    assert(telemetry_handle_message(&m) == -1);
    memset(&counter, 0, sizeof(counter));
    strcpy(counter.name, "truncated");
    counter.delta = 1;
    m = binary_msg(MSG_NOTIFY, &counter, sizeof(counter) - 1);
    assert(telemetry_handle_message(&m) == -1);
    m = binary_msg(MSG_REQUEST, &counter, sizeof(counter));
    assert(telemetry_handle_message(&m) == -1);
    assert(telemetry_handle_message(NULL) == -1);
    assert(telemetry->counter_count == counters_before);
    telemetry->counter_count = TELEMETRY_MAX_COUNTERS;
    m = binary_msg(MSG_NOTIFY, &counter, sizeof(counter));
    assert(telemetry_handle_message(&m) == -1); /* full */
    telemetry_init(telemetry);
    for (int i = 0; i < 200; i++) telemetry_run(telemetry);
    assert(telemetry->counter_count == 0);

    /* health: unreported is NAN, overall is producer evidence
     * only, no weighted assessment, tick moves nothing. */
    HealthState* health = health_module_state();
    health_init(health);
    assert(isnan(health->overall_health));
    assert(isnan(health_get_metric(health, "cognitive_load")));
    assert(isnan(health_get_metric(health, "nonsense")));
    assert(health->system_uptime == 0);
    HealthMetricMsg metric_msg = {0};
    strcpy(metric_msg.name, "cognitive_load");
    metric_msg.value = 0.25f;
    m = binary_msg(MSG_NOTIFY, &metric_msg, sizeof(metric_msg));
    assert(health_handle_message(&m) == 0);
    assert(health->cognitive_load == 0.25f);
    assert(isnan(health->overall_health)); /* not derived */
    health_assess_overall(health);
    assert(isnan(health->overall_health));
    strcpy(metric_msg.name, "overall_health");
    metric_msg.value = 0.8f;
    m = binary_msg(MSG_NOTIFY, &metric_msg, sizeof(metric_msg));
    assert(health_handle_message(&m) == 0);
    assert(health->overall_health == 0.8f);
    strcpy(metric_msg.name, "system_uptime");
    metric_msg.value = 3600.0f;
    m = binary_msg(MSG_NOTIFY, &metric_msg, sizeof(metric_msg));
    assert(health_handle_message(&m) == 0);
    assert(health->system_uptime == 3600);
    const struct { const char* name; float value; } bad_health[] = {
        {"cognitive_load", NAN}, {"cognitive_load", INFINITY},
        {"cognitive_load", -0.1f}, {"cognitive_load", 1.1f},
        {"nonsense", 0.5f}, {"system_uptime", -1.0f},
        {"system_uptime", 1.5f}, {"system_uptime", 2147483648.0f},
    };
    for (unsigned int i = 0;
         i < sizeof(bad_health) / sizeof(bad_health[0]); i++) {
        memset(&metric_msg, 0, sizeof(metric_msg));
        strcpy(metric_msg.name, bad_health[i].name);
        metric_msg.value = bad_health[i].value;
        m = binary_msg(MSG_NOTIFY, &metric_msg, sizeof(metric_msg));
        assert(health_handle_message(&m) == -1);
    }
    memset(&metric_msg, 0, sizeof(metric_msg));
    strcpy(metric_msg.name, "learning_rate");
    metric_msg.name[20] = 'x'; /* nonzero padding */
    metric_msg.value = 0.5f;
    m = binary_msg(MSG_NOTIFY, &metric_msg, sizeof(metric_msg));
    assert(health_handle_message(&m) == -1);
    m = binary_msg(MSG_REQUEST, &metric_msg, sizeof(metric_msg));
    assert(health_handle_message(&m) == -1);
    assert(health->cognitive_load == 0.25f);
    assert(health->overall_health == 0.8f);
    assert(health->system_uptime == 3600);
    assert(isnan(health->learning_rate));
    for (int i = 0; i < 200; i++) health_run(health);
    assert(health->overall_health == 0.8f);
    assert(health->system_uptime == 3600);

    /* health_check: reported ok stands across ticks; malformed
     * reports reject untouched. */
    HealthCheckState* check = health_check_module_state();
    health_check_init(check);
    assert(health_check_descriptor(check) == NULL);
    HealthCheckMsg check_msg = {0};
    strcpy(check_msg.module_name, "cognition");
    check_msg.ok = 0;
    strcpy(check_msg.message, "degraded");
    m = binary_msg(MSG_NOTIFY, &check_msg, sizeof(check_msg));
    assert(health_check_handle_message(&m) == 0);
    assert(health_check_descriptor(check)->ok == 0);
    for (int i = 0; i < 200; i++) health_check_run(check);
    assert(health_check_descriptor(check)->ok == 0); /* not overwritten */
    check_msg.ok = 2;
    m = binary_msg(MSG_NOTIFY, &check_msg, sizeof(check_msg));
    assert(health_check_handle_message(&m) == -1);
    memset(&check_msg, 0, sizeof(check_msg));
    strcpy(check_msg.module_name, "memory");
    check_msg.ok = 1;
    check_msg.message[20] = 'x'; /* nonzero padding */
    m = binary_msg(MSG_NOTIFY, &check_msg, sizeof(check_msg));
    assert(health_check_handle_message(&m) == -1);
    m = binary_msg(MSG_NOTIFY, &check_msg, sizeof(check_msg) - 1);
    assert(health_check_handle_message(&m) == -1);
    assert(strcmp(health_check_descriptor(check)->module_name,
                  "cognition") == 0);
    assert(health_check_descriptor(check)->ok == 0);

    /* health_checks: counts exact on append; duplicates and a
     * full table reject untouched. */
    HealthChecksState* checks = health_checks_module_state();
    health_checks_init(checks);
    memset(&check_msg, 0, sizeof(check_msg));
    strcpy(check_msg.module_name, "cognition");
    check_msg.ok = 1;
    m = binary_msg(MSG_NOTIFY, &check_msg, sizeof(check_msg));
    assert(health_checks_handle_message(&m) == 0);
    assert(checks->check_count == 1);
    assert(checks->ok_count == 1); /* exact before any tick */
    assert(checks->fail_count == 0);
    assert(health_checks_ok_count(checks) == 1);
    assert(health_checks_handle_message(&m) == -1); /* duplicate */
    memset(&check_msg, 0, sizeof(check_msg));
    strcpy(check_msg.module_name, "memory");
    check_msg.ok = 0;
    strcpy(check_msg.message, "down");
    m = binary_msg(MSG_NOTIFY, &check_msg, sizeof(check_msg));
    assert(health_checks_handle_message(&m) == 0);
    assert(checks->ok_count == 1);
    assert(checks->fail_count == 1);
    memset(&check_msg, 0, sizeof(check_msg));
    check_msg.ok = -1;
    strcpy(check_msg.module_name, "sensors");
    m = binary_msg(MSG_NOTIFY, &check_msg, sizeof(check_msg));
    assert(health_checks_handle_message(&m) == -1);
    assert(checks->check_count == 2);
    for (int i = 0; i < 200; i++) health_checks_run(checks);
    assert(checks->ok_count == 1 && checks->fail_count == 1);
    checks->check_count = HEALTH_CHECKS_MAX;
    memset(&check_msg, 0, sizeof(check_msg));
    strcpy(check_msg.module_name, "extra");
    check_msg.ok = 1;
    m = binary_msg(MSG_NOTIFY, &check_msg, sizeof(check_msg));
    assert(health_checks_handle_message(&m) == -1); /* full */

    /* metric: recorded exactly; non-finite and negative-weight
     * reports reject untouched. */
    MetricState* metric = metric_module_state();
    metric_init(metric);
    assert(metric_descriptor(metric) == NULL);
    MetricMsg obs_msg = {0};
    strcpy(obs_msg.name, "latency");
    obs_msg.value = -2.5f; /* finite values may be negative */
    obs_msg.weight = 0.5f;
    m = binary_msg(MSG_NOTIFY, &obs_msg, sizeof(obs_msg));
    assert(metric_handle_message(&m) == 0);
    assert(metric_descriptor(metric)->value == -2.5f);
    assert(metric_descriptor(metric)->weight == 0.5f);
    const struct { float value; float weight; } bad_metric[] = {
        {NAN, 1.0f}, {INFINITY, 1.0f}, {1.0f, NAN},
        {1.0f, INFINITY}, {1.0f, -0.5f},
    };
    for (unsigned int i = 0;
         i < sizeof(bad_metric) / sizeof(bad_metric[0]); i++) {
        memset(&obs_msg, 0, sizeof(obs_msg));
        strcpy(obs_msg.name, "other");
        obs_msg.value = bad_metric[i].value;
        obs_msg.weight = bad_metric[i].weight;
        m = binary_msg(MSG_NOTIFY, &obs_msg, sizeof(obs_msg));
        assert(metric_handle_message(&m) == -1);
    }
    memset(&obs_msg, 0, sizeof(obs_msg));
    strcpy(obs_msg.name, "padded");
    obs_msg.name[20] = 'x'; /* nonzero padding */
    obs_msg.value = 1.0f;
    obs_msg.weight = 1.0f;
    m = binary_msg(MSG_NOTIFY, &obs_msg, sizeof(obs_msg));
    assert(metric_handle_message(&m) == -1);
    m = binary_msg(MSG_REQUEST, &obs_msg, sizeof(obs_msg));
    assert(metric_handle_message(&m) == -1);
    assert(strcmp(metric_descriptor(metric)->name, "latency") == 0);
    for (int i = 0; i < 200; i++) metric_run(metric);
    assert(metric_descriptor(metric)->value == -2.5f);

    /* metrics: appends exactly; duplicates never silently
     * replace; full table rejects. */
    MetricsState* metrics = metrics_module_state();
    metrics_init(metrics);
    memset(&obs_msg, 0, sizeof(obs_msg));
    strcpy(obs_msg.name, "latency");
    obs_msg.value = 1.0f;
    obs_msg.weight = 1.0f;
    m = binary_msg(MSG_NOTIFY, &obs_msg, sizeof(obs_msg));
    assert(metrics_handle_message(&m) == 0);
    assert(metrics_count(metrics) == 1);
    obs_msg.value = 9.0f;
    m = binary_msg(MSG_NOTIFY, &obs_msg, sizeof(obs_msg));
    assert(metrics_handle_message(&m) == -1); /* duplicate */
    assert(metrics_find(metrics, "latency")->value == 1.0f);
    strcpy(obs_msg.name, "throughput");
    obs_msg.weight = -1.0f;
    m = binary_msg(MSG_NOTIFY, &obs_msg, sizeof(obs_msg));
    assert(metrics_handle_message(&m) == -1);
    assert(metrics_count(metrics) == 1);
    assert(metrics_find(metrics, "throughput") == NULL);
    for (int i = 0; i < 200; i++) metrics_run(metrics);
    assert(metrics_count(metrics) == 1);
    metrics->metric_count = METRICS_MAX;
    memset(&obs_msg, 0, sizeof(obs_msg));
    strcpy(obs_msg.name, "extra");
    obs_msg.value = 1.0f;
    obs_msg.weight = 1.0f;
    m = binary_msg(MSG_NOTIFY, &obs_msg, sizeof(obs_msg));
    assert(metrics_handle_message(&m) == -1); /* full */

    printf("test_observability_handlers: all assertions passed\n");
    return 0;
}
