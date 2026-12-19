/* Dummy-handler tranche 10: diagnostics-cluster handlers (log,
 * logging, logs, audit, warnings, complaints). Pins each
 * handler's contract: accepted signal records exactly the
 * producer-reported state; unknown type, malformed/truncated
 * payload, nonzero padding, empty or over-long text, invalid
 * level/severity/timestamp, and full tables are rejected (-1)
 * with state untouched — fail-closed, never absorbed. Nothing
 * is fabricated: no diagnostic line written by message, no
 * truncation, eviction, clamping, acknowledgement, resolution,
 * or invented timestamp, and ticking drifts nothing. */

#include "log.h"
#include "logging.h"
#include "logs.h"
#include "audit.h"
#include "warnings.h"
#include "complaints.h"
#include "port.h"

#include <assert.h>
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
    /* log: entry/level/timestamp recorded exactly; padding,
     * empty, invalid level, negative timestamp, truncated, and
     * wrong-type reject untouched. Explicit write validates. */
    LogState* log = log_module_state();
    log_init(log);
    assert(log->timestamp == 0 && log->entry[0] == '\0');
    LogMsg log_msg = {0};
    strcpy(log_msg.entry, "boot complete");
    log_msg.level = LOG_LEVEL_WARN;
    log_msg.timestamp = 1700000000;
    Message m = binary_msg(MSG_NOTIFY, &log_msg, sizeof(log_msg));
    assert(log_handle_message(&m) == 0);
    assert(strcmp(log_get(log), "boot complete") == 0);
    assert(log_get_level(log) == LOG_LEVEL_WARN);
    assert(log->timestamp == 1700000000);
    log_msg.entry[20] = 'x'; /* nonzero padding */
    m = binary_msg(MSG_NOTIFY, &log_msg, sizeof(log_msg));
    assert(log_handle_message(&m) == -1);
    assert(strcmp(log_get(log), "boot complete") == 0);
    memset(&log_msg, 0, sizeof(log_msg)); /* empty */
    log_msg.timestamp = 1700000000;
    m = binary_msg(MSG_NOTIFY, &log_msg, sizeof(log_msg));
    assert(log_handle_message(&m) == -1);
    strcpy(log_msg.entry, "other");
    log_msg.level = 99; /* invalid level, never clamped */
    m = binary_msg(MSG_NOTIFY, &log_msg, sizeof(log_msg));
    assert(log_handle_message(&m) == -1);
    log_msg.level = LOG_LEVEL_INFO;
    log_msg.timestamp = -1;
    m = binary_msg(MSG_NOTIFY, &log_msg, sizeof(log_msg));
    assert(log_handle_message(&m) == -1);
    log_msg.timestamp = 1700000001;
    m = binary_msg(MSG_REQUEST, &log_msg, sizeof(log_msg));
    assert(log_handle_message(&m) == -1);
    m = binary_msg(MSG_NOTIFY, &log_msg, sizeof(log_msg) - 1);
    assert(log_handle_message(&m) == -1);
    assert(strcmp(log_get(log), "boot complete") == 0);
    char long_entry[300];
    memset(long_entry, 'a', sizeof(long_entry) - 1);
    long_entry[sizeof(long_entry) - 1] = '\0';
    log_write(log, LOG_LEVEL_INFO, long_entry); /* no truncation */
    assert(strcmp(log_get(log), "boot complete") == 0);
    log_write(log, (LogLevel)99, "bad level");
    assert(strcmp(log_get(log), "boot complete") == 0);
    log_clear(log);
    assert(log->entry[0] == '\0' && log->timestamp == 0);

    /* logging: minimum level set exactly, nothing written;
     * out-of-range levels reject untouched, never silencing. */
    LoggingState* logging = logging_module_state();
    logging_init(logging);
    assert(logging->min_level == LOG_DEBUG);
    LoggingLevelMsg level_msg = {0};
    level_msg.min_level = LOG_WARN;
    m = binary_msg(MSG_NOTIFY, &level_msg, sizeof(level_msg));
    assert(logging_handle_message(&m) == 0);
    assert(logging->min_level == LOG_WARN);
    assert(logging->written_count == 0); /* no line fabricated */
    level_msg.min_level = 99;
    m = binary_msg(MSG_NOTIFY, &level_msg, sizeof(level_msg));
    assert(logging_handle_message(&m) == -1);
    level_msg.min_level = -1;
    m = binary_msg(MSG_NOTIFY, &level_msg, sizeof(level_msg));
    assert(logging_handle_message(&m) == -1);
    level_msg.min_level = LOG_ERROR;
    m = binary_msg(MSG_REQUEST, &level_msg, sizeof(level_msg));
    assert(logging_handle_message(&m) == -1);
    m = binary_msg(MSG_NOTIFY, &level_msg, sizeof(level_msg) - 1);
    assert(logging_handle_message(&m) == -1);
    assert(logging->min_level == LOG_WARN);
    logging_set_level(logging, 99);
    assert(logging->min_level == LOG_WARN);
    logging_set_level(logging, LOG_INFO);
    assert(logging->min_level == LOG_INFO);
    logging_init(logging);

    /* logs: appended exactly and chronologically; malformed
     * rejects; full table rejects, oldest never evicted. */
    LogsState* logs = logs_module_state();
    logs_init(logs);
    LogsMsg logs_msg = {0};
    strcpy(logs_msg.message, "first");
    logs_msg.level = LOGS_LEVEL_INFO;
    logs_msg.timestamp = 1700000000;
    m = binary_msg(MSG_NOTIFY, &logs_msg, sizeof(logs_msg));
    assert(logs_handle_message(&m) == 0);
    strcpy(logs_msg.message, "second");
    logs_msg.level = LOGS_LEVEL_ERROR;
    logs_msg.timestamp = 1700000005;
    m = binary_msg(MSG_NOTIFY, &logs_msg, sizeof(logs_msg));
    assert(logs_handle_message(&m) == 0);
    assert(logs_count(logs) == 2);
    assert(strcmp(logs_get(logs, 0)->message, "first") == 0);
    assert(strcmp(logs_get(logs, 1)->message, "second") == 0);
    assert(logs_get(logs, 1)->timestamp == 1700000005);
    logs_msg.message[20] = 'x'; /* nonzero padding */
    m = binary_msg(MSG_NOTIFY, &logs_msg, sizeof(logs_msg));
    assert(logs_handle_message(&m) == -1);
    memset(&logs_msg, 0, sizeof(logs_msg));
    logs_msg.level = 99;
    strcpy(logs_msg.message, "bad");
    m = binary_msg(MSG_NOTIFY, &logs_msg, sizeof(logs_msg));
    assert(logs_handle_message(&m) == -1);
    assert(logs_count(logs) == 2);
    logs_add(logs, LOGS_LEVEL_INFO, long_entry); /* no truncation */
    assert(logs_count(logs) == 2);
    logs_init(logs);
    for (int i = 0; i < MAX_LOG_ENTRIES; i++) {
        memset(&logs_msg, 0, sizeof(logs_msg));
        snprintf(logs_msg.message, sizeof(logs_msg.message),
                 "entry-%d", i);
        logs_msg.level = LOGS_LEVEL_INFO;
        logs_msg.timestamp = 1700000000 + i;
        m = binary_msg(MSG_NOTIFY, &logs_msg, sizeof(logs_msg));
        assert(logs_handle_message(&m) == 0);
    }
    memset(&logs_msg, 0, sizeof(logs_msg));
    strcpy(logs_msg.message, "overflow");
    m = binary_msg(MSG_NOTIFY, &logs_msg, sizeof(logs_msg));
    assert(logs_handle_message(&m) == -1); /* full, no eviction */
    assert(logs_count(logs) == MAX_LOG_ENTRIES);
    assert(strcmp(logs_get(logs, 0)->message, "entry-0") == 0);

    /* audit: appended exactly with producer timestamp and
     * sequential ids; malformed rejects; full rejects with
     * dropped untouched by message. */
    AuditState* audit = audit_module_state();
    audit_init(audit);
    AuditMsg audit_msg = {0};
    strcpy(audit_msg.source, "kernel");
    strcpy(audit_msg.action, "restart");
    strcpy(audit_msg.result, "ok");
    audit_msg.timestamp = 1700000000;
    m = binary_msg(MSG_NOTIFY, &audit_msg, sizeof(audit_msg));
    assert(audit_handle_message(&m) == 0);
    assert(audit_count(audit) == 1);
    assert(audit_latest(audit)->id == 1);
    assert(strcmp(audit_latest(audit)->source, "kernel") == 0);
    assert(audit_latest(audit)->timestamp == 1700000000);
    audit_msg.action[20] = 'x'; /* nonzero padding */
    m = binary_msg(MSG_NOTIFY, &audit_msg, sizeof(audit_msg));
    assert(audit_handle_message(&m) == -1);
    memset(&audit_msg, 0, sizeof(audit_msg)); /* empty fields */
    m = binary_msg(MSG_NOTIFY, &audit_msg, sizeof(audit_msg));
    assert(audit_handle_message(&m) == -1);
    assert(audit_count(audit) == 1 && audit->dropped == 0);
    assert(audit_record(audit, "test", long_entry, "ok") == -1);
    assert(audit_count(audit) == 1); /* no truncation */
    assert(audit_record(audit, "test", "run", "ok") == 2);
    audit_init(audit);
    for (int i = 0; i < AUDIT_MAX_RECORDS; i++) {
        memset(&audit_msg, 0, sizeof(audit_msg));
        strcpy(audit_msg.source, "test");
        snprintf(audit_msg.action, sizeof(audit_msg.action),
                 "action-%d", i);
        strcpy(audit_msg.result, "ok");
        audit_msg.timestamp = 1700000000 + i;
        m = binary_msg(MSG_NOTIFY, &audit_msg, sizeof(audit_msg));
        assert(audit_handle_message(&m) == 0);
    }
    m = binary_msg(MSG_NOTIFY, &audit_msg, sizeof(audit_msg));
    assert(audit_handle_message(&m) == -1); /* full */
    assert(audit_count(audit) == AUDIT_MAX_RECORDS);
    assert(audit->dropped == 0); /* message rejection drops nothing */
    assert(audit_record(audit, "test", "run", "ok") == -1);
    assert(audit->dropped == 1); /* explicit path counts its drop */

    /* warnings: appended exactly and unacknowledged; counts and
     * highest level exact without a tick; malformed/full reject. */
    WarningsState* warnings = warnings_module_state();
    warnings_init(warnings);
    WarningMsg warning_msg = {0};
    strcpy(warning_msg.message, "queue depth rising");
    strcpy(warning_msg.source, "sensors");
    warning_msg.level = 3;
    warning_msg.timestamp = 1700000000;
    m = binary_msg(MSG_NOTIFY, &warning_msg, sizeof(warning_msg));
    assert(warnings_handle_message(&m) == 0);
    assert(warnings_count(warnings) == 1);
    assert(warnings->active_warnings == 1);
    assert(warnings->highest_level == 3); /* exact, no tick needed */
    assert(warnings_get(warnings, 0)->acknowledged == 0);
    assert(warnings_get(warnings, 0)->timestamp == 1700000000);
    warning_msg.level = 0; /* below 1 rejects */
    m = binary_msg(MSG_NOTIFY, &warning_msg, sizeof(warning_msg));
    assert(warnings_handle_message(&m) == -1);
    warning_msg.level = 5;
    warning_msg.source[20] = 'x'; /* nonzero padding */
    m = binary_msg(MSG_NOTIFY, &warning_msg, sizeof(warning_msg));
    assert(warnings_handle_message(&m) == -1);
    assert(warnings_count(warnings) == 1);
    assert(warnings_push(warnings, "disk slow", 5, NULL) == 1);
    assert(warnings_get(warnings, 1)->source[0] == '\0');
    assert(warnings->highest_level == 5);
    assert(warnings_acknowledge(warnings, 1) == 0);
    assert(warnings->highest_level == 3); /* exact on acknowledge */
    assert(warnings->active_warnings == 1);
    assert(warnings_push(warnings, long_entry, 2, "test") == -1);
    assert(warnings_count(warnings) == 2); /* no truncation */
    warnings_init(warnings);
    for (int i = 0; i < MAX_WARNINGS; i++) {
        memset(&warning_msg, 0, sizeof(warning_msg));
        snprintf(warning_msg.message, sizeof(warning_msg.message),
                 "warning-%d", i);
        strcpy(warning_msg.source, "test");
        warning_msg.level = 1;
        warning_msg.timestamp = 1700000000 + i;
        m = binary_msg(MSG_NOTIFY, &warning_msg, sizeof(warning_msg));
        assert(warnings_handle_message(&m) == 0);
    }
    m = binary_msg(MSG_NOTIFY, &warning_msg, sizeof(warning_msg));
    assert(warnings_handle_message(&m) == -1); /* full */
    assert(warnings_count(warnings) == MAX_WARNINGS);

    /* complaints: appended exactly and unresolved; severity
     * out of range rejects, never clamps; full rejects. */
    ComplaintsState* complaints = complaints_module_state();
    complaints_init(complaints);
    ComplaintMsg complaint_msg = {0};
    strcpy(complaint_msg.text, "response was slow");
    complaint_msg.severity = 4;
    complaint_msg.timestamp = 1700000000;
    m = binary_msg(MSG_NOTIFY, &complaint_msg, sizeof(complaint_msg));
    assert(complaints_handle_message(&m) == 0);
    assert(complaints->complaint_count == 1);
    assert(complaints->unresolved_count == 1);
    assert(complaints_get_latest(complaints)->severity == 4);
    assert(complaints_get_latest(complaints)->resolved == 0);
    assert(complaints_get_latest(complaints)->timestamp == 1700000000);
    complaint_msg.severity = 6; /* never clamped to 5 */
    m = binary_msg(MSG_NOTIFY, &complaint_msg, sizeof(complaint_msg));
    assert(complaints_handle_message(&m) == -1);
    complaint_msg.severity = 0;
    m = binary_msg(MSG_NOTIFY, &complaint_msg, sizeof(complaint_msg));
    assert(complaints_handle_message(&m) == -1);
    complaint_msg.severity = 2;
    complaint_msg.text[30] = 'x'; /* nonzero padding */
    m = binary_msg(MSG_NOTIFY, &complaint_msg, sizeof(complaint_msg));
    assert(complaints_handle_message(&m) == -1);
    assert(complaints->complaint_count == 1);
    assert(complaints_add(complaints, "too severe", 99) == -1);
    assert(complaints_add(complaints, long_entry, 3) == -1);
    assert(complaints->complaint_count == 1);
    assert(complaints_resolve(complaints, 0) == 0);
    assert(complaints->unresolved_count == 0);
    complaints_init(complaints);
    for (int i = 0; i < MAX_COMPLAINTS; i++) {
        memset(&complaint_msg, 0, sizeof(complaint_msg));
        snprintf(complaint_msg.text, sizeof(complaint_msg.text),
                 "complaint-%d", i);
        complaint_msg.severity = 1;
        complaint_msg.timestamp = 1700000000 + i;
        m = binary_msg(MSG_NOTIFY, &complaint_msg, sizeof(complaint_msg));
        assert(complaints_handle_message(&m) == 0);
    }
    m = binary_msg(MSG_NOTIFY, &complaint_msg, sizeof(complaint_msg));
    assert(complaints_handle_message(&m) == -1); /* full */
    assert(complaints->complaint_count == MAX_COMPLAINTS);
    assert(complaints->unresolved_count == MAX_COMPLAINTS);

    /* No drift: 200 ticks per module move nothing. */
    log_init(log);
    logging_init(logging);
    logs_init(logs);
    audit_init(audit);
    warnings_init(warnings);
    complaints_init(complaints);
    for (int i = 0; i < 200; i++) {
        log_run(log);
        logging_run_module(logging);
        logs_run(logs);
        audit_run(audit);
        warnings_run(warnings);
        complaints_run(complaints);
    }
    assert(log->entry[0] == '\0' && log->timestamp == 0);
    assert(logging->written_count == 0);
    assert(logs_count(logs) == 0);
    assert(audit_count(audit) == 0 && audit->dropped == 0);
    assert(warnings_count(warnings) == 0);
    assert(warnings->highest_level == 0);
    assert(complaints->complaint_count == 0);
    assert(complaints->unresolved_count == 0);

    printf("diagnostics handler tests passed\n");
    return 0;
}
