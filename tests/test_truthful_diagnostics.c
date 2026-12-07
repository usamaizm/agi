#include "vitals.h"
#include "telemetry.h"
#include "audit.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void) {
    VitalsState vitals;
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

    puts("truthful diagnostics tests passed");
    return 0;
}
