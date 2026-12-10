#include "vitals.h"
#include "telemetry.h"
#include "audit.h"
#include "ports.h"
#include "ipc.h"
#include "log.h"
#include "logs.h"
#include "logging.h"
#include "metrics.h"
#include "snapshot.h"
#include "module_manifest.h"
#include "context.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void) {
    VitalsState vitals = {0};
    assert(isnan(vitals_get_health_score(&vitals)));
    vitals_init(&vitals);
    assert(isnan(vitals.cpu_load));
    assert(isnan(vitals.memory_usage));
    assert(isnan(vitals.temperature));
    assert(isnan(vitals.uptime_hours));
    assert(isnan(vitals_get_health_score(&vitals)));
    vitals.cpu_load = 0.2f;
    vitals.memory_usage = 0.4f;
    vitals.temperature = 0.6f;
    assert(fabsf(vitals_get_health_score(&vitals) - 0.6f) < 0.0001f);
    vitals.cpu_load = NAN;
    vitals_run(&vitals);
    assert(isnan(vitals.cpu_load));
    assert(isnan(vitals_get_health_score(&vitals)));

    TelemetryState telemetry;
    telemetry_init(&telemetry);
    assert(telemetry_inc(&telemetry, "messages_sent", 3) == 0);
    telemetry_run(&telemetry);
    assert(telemetry_get(&telemetry, "messages_sent") == 3);
    assert(telemetry.counter_count == 1);

    AuditState audit;
    audit_init(&audit);
    assert(audit_record(&audit, "test", "run", "ok") == 1);
    audit_run(&audit);
    assert(audit_count(&audit) == 1);
    assert(audit_latest(&audit) != NULL);
    assert(audit_latest(&audit)->id == 1);

    PortsState ports;
    ports_init(&ports);
    assert(ports.port_count > 0);
    ports_run(&ports);
    for (int i = 0; i < ports.port_count; i++) {
        assert(ports.ports[i].message_count == 0);
    }

    IPCState ipc;
    ipc_init(&ipc);
    assert(ipc.channel_count > 0);
    ipc_run(&ipc);
    for (int i = 0; i < ipc.channel_count; i++) {
        assert(ipc.channels[i].message_count == 0);
    }

    /* Log storage must not emit stochastic reward merely because it is non-empty. */
    context_reset();
    LogState single_log = {0};
    log_init(&single_log);
    log_write(&single_log, LOG_LEVEL_INFO, "diagnostic event");
    log_run(&single_log);
    assert(context_get()->action_count == 0);

    LogsState log_buffer = {0};
    logs_init(&log_buffer);
    logs_add(&log_buffer, LOGS_LEVEL_INFO, "diagnostic event");
    logs_run(&log_buffer);
    assert(context_get()->action_count == 0);

    LoggingState runtime_log = {0};
    logging_init(&runtime_log);
    runtime_log.written_count = 1;
    logging_run_module(&runtime_log);
    assert(context_get()->action_count == 0);

    /* Metadata inventory and snapshots are observations, not reward events. */
    MetricsState metrics = {0};
    MetricDescriptor descriptor = {"latency", 1.0f, 1.0f};
    assert(metrics_add(&metrics, &descriptor) == 0);
    metrics_run(&metrics);
    assert(metrics_count(&metrics) == 1);
    assert(context_get()->action_count == 0);

    SnapshotState snapshot = {0};
    const unsigned char snapshot_data[] = {1, 2, 3};
    snapshot_define(&snapshot, 1, "baseline", snapshot_data,
                    (int)sizeof(snapshot_data));
    snapshot_run(&snapshot);
    assert(snapshot_descriptor(&snapshot) != NULL);
    assert(context_get()->action_count == 0);

    ModuleManifestState manifest = {0};
    assert(module_manifest_set(&manifest, "cognition", "experimental",
                               "reasoning", "knowledge_graph") == 0);
    module_manifest_run(&manifest);
    assert(module_manifest_count(&manifest) == 1);
    assert(context_get()->action_count == 0);

    puts("truthful diagnostics tests passed");
    return 0;
}
