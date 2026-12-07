#include "audit.h"
#include "telemetry.h"
#include "context.h"

#include <assert.h>
#include <limits.h>
#include <string.h>

int main(void) {
    AuditState audit;
    TelemetryState telemetry;
    audit_init(&audit);
    telemetry_init(&telemetry);
    context_init();

    assert(audit_record(&audit, "kernel", "startup", "ok") == 1);
    assert(audit_count(&audit) == 1);
    const AuditRecord* latest = audit_latest(&audit);
    assert(latest != NULL);
    assert(strcmp(latest->source, "kernel") == 0);
    assert(strcmp(latest->action, "startup") == 0);
    assert(strcmp(latest->result, "ok") == 0);

    char oversized[ AUDIT_TEXT_MAX + 2 ];
    memset(oversized, 'x', sizeof(oversized) - 1);
    oversized[sizeof(oversized) - 1] = '\0';
    assert(audit_record(&audit, oversized, "action", "result") == -1);
    audit.next_id = INT_MAX;
    assert(audit_record(&audit, "kernel", "overflow", "rejected") == -1);

    assert(telemetry_inc(&telemetry, "messages", 3) == 0);
    assert(telemetry_get(&telemetry, "messages") == 3);
    telemetry.counters[0].value = LONG_MAX;
    assert(telemetry_inc(&telemetry, "messages", 1) == -1);
    assert(telemetry.counters[0].value == LONG_MAX);

    char long_name[65];
    memset(long_name, 'n', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    assert(telemetry_inc(&telemetry, long_name, 1) == -1);

    SystemContext* ctx = agi_context();
    assert(ctx != NULL);
    clear_actions(ctx);
    audit_run(&audit);
    telemetry_run(&telemetry);
    assert(ctx->action_count == 0);
    assert(audit_count(&audit) == 1);
    assert(telemetry_get(&telemetry, "messages") == LONG_MAX);
    return 0;
}
