/* Dummy-handler tranche 15: alerting-cluster handler contracts.
 * Accept records exactly; unknown types and malformed payloads
 * reject (-1) with state untouched; nothing fabricates a
 * level, warning, error, or penalty. */
#include "alert.h"
#include "alertness.h"
#include "warning.h"
#include "error.h"
#include "errors.h"
#include "restriction.h"
#include "port.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static Message notify(const void* payload, size_t size) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = MSG_NOTIFY;
    msg.size = size;
    memcpy(msg.data, payload, size);
    return msg;
}

static void test_alert(void) {
    alert_init(alert_module_state());
    AlertState* a = alert_module_state();
    assert(a->level == 0.0f && a->is_awake == 0);
    AlertReportMsg good;
    memset(&good, 0, sizeof(good));
    good.level = 0.6f;
    good.arousal = 0.5f;
    good.readiness = 0.4f;
    good.vigilance = 0.3f;
    good.is_awake = 1;
    good.last_alert_time = 12345;
    Message msg = notify(&good, sizeof(good));
    assert(alert_handle_message(&msg) == 0);
    assert(a->level == 0.6f && a->arousal == 0.5f);
    assert(a->readiness == 0.4f && a->vigilance == 0.3f);
    assert(a->is_awake == 1 && a->last_alert_time == 12345);
    assert(alert_get_level(a) == 0.6f);

    AlertReportMsg bad = good;
    bad.level = NAN;
    msg = notify(&bad, sizeof(bad));
    assert(alert_handle_message(&msg) == -1);
    bad = good; bad.arousal = INFINITY;
    msg = notify(&bad, sizeof(bad));
    assert(alert_handle_message(&msg) == -1);
    bad = good; bad.readiness = -0.1f;
    msg = notify(&bad, sizeof(bad));
    assert(alert_handle_message(&msg) == -1);
    bad = good; bad.vigilance = 1.1f;
    msg = notify(&bad, sizeof(bad));
    assert(alert_handle_message(&msg) == -1);
    bad = good; bad.is_awake = 2;
    msg = notify(&bad, sizeof(bad));
    assert(alert_handle_message(&msg) == -1);
    bad = good; bad.last_alert_time = -1;
    msg = notify(&bad, sizeof(bad));
    assert(alert_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(alert_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(alert_handle_message(&msg) == -1);
    assert(alert_handle_message(NULL) == -1);
    assert(a->level == 0.6f && a->last_alert_time == 12345);

    /* Explicit API: toggles/stamps only, levels untouched. */
    alert_sleep(a);
    assert(a->is_awake == 0 && a->level == 0.6f);
    alert_wake(a);
    assert(a->is_awake == 1 && a->level == 0.6f);
    alert_stimulate(a, 0.5f);
    assert(a->level == 0.6f && a->arousal == 0.5f);
    alert_stimulate(a, NAN);
    alert_stimulate(NULL, 0.5f);
    alert_wake(NULL);
    alert_sleep(NULL);
    alert_init(NULL);
    alert_run(NULL);
    alert_cleanup(NULL);
    assert(a->level == 0.6f);

    for (int i = 0; i < 200; i++) alert_run(a);
    assert(a->level == 0.6f && a->vigilance == 0.3f);
}

static void test_alertness(void) {
    alertness_init(alertness_module_state());
    AlertnessState* a = alertness_module_state();
    assert(a->current_level == 0.0f && a->baseline == 0.0f);
    assert(a->history_count == 0);
    AlertnessSnapshotMsg good;
    memset(&good, 0, sizeof(good));
    good.level = 0.8f;
    good.sustained_focus = 0.7f;
    good.distractibility = 0.2f;
    good.vigilance = 0.9f;
    good.timestamp = 777;
    Message msg = notify(&good, sizeof(good));
    assert(alertness_handle_message(&msg) == 0);
    assert(a->history_count == 1);
    assert(a->history[0].level == 0.8f);
    assert(a->history[0].sustained_focus == 0.7f);
    assert(a->history[0].distractibility == 0.2f);
    assert(a->history[0].vigilance == 0.9f);
    assert(a->history[0].timestamp == 777);
    assert(a->current_level == 0.8f && a->last_update == 777);
    assert(a->baseline == 0.0f && a->fatigue == 0.0f);
    assert(a->sustained_cycles == 0);
    assert(alertness_is_alert(a) == 1);

    AlertnessSnapshotMsg bad = good;
    bad.level = NAN;
    msg = notify(&bad, sizeof(bad));
    assert(alertness_handle_message(&msg) == -1);
    bad = good; bad.sustained_focus = 2.0f;
    msg = notify(&bad, sizeof(bad));
    assert(alertness_handle_message(&msg) == -1);
    bad = good; bad.distractibility = -1.0f;
    msg = notify(&bad, sizeof(bad));
    assert(alertness_handle_message(&msg) == -1);
    bad = good; bad.vigilance = INFINITY;
    msg = notify(&bad, sizeof(bad));
    assert(alertness_handle_message(&msg) == -1);
    bad = good; bad.timestamp = -5;
    msg = notify(&bad, sizeof(bad));
    assert(alertness_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(alertness_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_ERROR;
    assert(alertness_handle_message(&msg) == -1);
    assert(alertness_handle_message(NULL) == -1);
    assert(a->history_count == 1 && a->current_level == 0.8f);

    /* Full history rejects instead of silently stopping. */
    for (int i = 1; i < MAX_ALERTNESS_HISTORY; i++) {
        msg = notify(&good, sizeof(good));
        assert(alertness_handle_message(&msg) == 0);
    }
    msg = notify(&good, sizeof(good));
    assert(alertness_handle_message(&msg) == -1);
    assert(a->history_count == MAX_ALERTNESS_HISTORY);

    /* Explicit API: no invented levels. */
    alertness_stimulate(a, 0.5f);
    assert(a->current_level == 0.8f);
    alertness_stimulate(a, NAN);
    alertness_rest(a);
    assert(a->fatigue == 0.0f && a->current_level == 0.8f);
    alertness_init(NULL);
    alertness_run(NULL);
    alertness_cleanup(NULL);

    for (int i = 0; i < 200; i++) alertness_run(a);
    assert(a->history_count == MAX_ALERTNESS_HISTORY);
    assert(a->current_level == 0.8f && a->fatigue == 0.0f);
    assert(a->sustained_cycles == 0);
}

static void test_warning(void) {
    warning_init(warning_module_state());
    WarningState* w = warning_module_state();
    assert(w->has_warning == 0 && w->last_warning == 0);
    WarningIssueMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.message, "disk almost full");
    good.level = WARNING_LEVEL_HIGH;
    good.issued = 4242;
    Message msg = notify(&good, sizeof(good));
    assert(warning_handle_message(&msg) == 0);
    assert(w->has_warning == 1 && w->warning_level == WARNING_LEVEL_HIGH);
    assert(strcmp(w->current.message, "disk almost full") == 0);
    assert(w->current.level == WARNING_LEVEL_HIGH);
    assert(w->current.issued == 4242 && w->last_warning == 4242);
    assert(w->warnings_issued == 1);
    assert(strcmp(warning_get_message(w), "disk almost full") == 0);

    /* No silent replacement while a warning is current. */
    msg = notify(&good, sizeof(good));
    assert(warning_handle_message(&msg) == -1);
    assert(warning_issue(w, "another", WARNING_LEVEL_LOW) == -1);
    assert(w->warnings_issued == 1);

    warning_clear(w);
    assert(w->has_warning == 0 && w->warning_level == 0);
    assert(w->current.message[0] == '\0' && w->current.level == 0);
    assert(w->current.issued == 0);
    assert(w->last_warning == 4242 && w->warnings_issued == 1);
    assert(warning_get_message(w) == NULL);

    WarningIssueMsg bad;
    memset(&bad, 0, sizeof(bad));
    bad.level = WARNING_LEVEL_LOW;
    msg = notify(&bad, sizeof(bad)); /* empty message */
    assert(warning_handle_message(&msg) == -1);
    strcpy(bad.message, "x");
    bad.level = 0;
    msg = notify(&bad, sizeof(bad));
    assert(warning_handle_message(&msg) == -1);
    bad.level = WARNING_LEVEL_CRITICAL + 1;
    msg = notify(&bad, sizeof(bad));
    assert(warning_handle_message(&msg) == -1);
    bad.level = WARNING_LEVEL_LOW;
    bad.issued = -1;
    msg = notify(&bad, sizeof(bad));
    assert(warning_handle_message(&msg) == -1);
    bad.issued = 1;
    bad.message[10] = 'z'; /* nonzero padding */
    msg = notify(&bad, sizeof(bad));
    assert(warning_handle_message(&msg) == -1);
    memset(&bad, 'a', sizeof(bad)); /* unterminated */
    msg = notify(&bad, sizeof(bad));
    assert(warning_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(warning_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_BROADCAST;
    assert(warning_handle_message(&msg) == -1);
    assert(warning_handle_message(NULL) == -1);
    assert(w->has_warning == 0 && w->warnings_issued == 1);

    /* Explicit API: validated, exact, no truncation. */
    assert(warning_issue(w, "", WARNING_LEVEL_LOW) == -1);
    assert(warning_issue(w, "ok", 99) == -1);
    char long_msg[MAX_WARNING_LEN + 1];
    memset(long_msg, 'a', MAX_WARNING_LEN);
    long_msg[MAX_WARNING_LEN] = '\0';
    assert(warning_issue(w, long_msg, WARNING_LEVEL_LOW) == -1);
    assert(warning_issue(NULL, "ok", WARNING_LEVEL_LOW) == -1);
    assert(warning_issue(w, "explicit", WARNING_LEVEL_MEDIUM) == 0);
    assert(w->warnings_issued == 2);
    warning_init(NULL);
    warning_run(NULL);
    warning_cleanup(NULL);

    for (int i = 0; i < 200; i++) warning_run(w);
    assert(w->has_warning == 1); /* no tick expiry */
    assert(strcmp(w->current.message, "explicit") == 0);
}

static void test_error(void) {
    error_init(error_module_state());
    ErrorState* e = error_module_state();
    assert(!error_has_error(e) && e->timestamp == 0);
    ErrorReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.message, "disk read failed");
    good.code = AGI_ERR_IO;
    good.timestamp = 9001;
    Message msg = notify(&good, sizeof(good));
    assert(error_handle_message(&msg) == 0);
    assert(error_has_error(e));
    assert(strcmp(error_get_message(e), "disk read failed") == 0);
    assert(error_get_code(e) == AGI_ERR_IO);
    assert(e->timestamp == 9001);

    /* No silent replacement while an error is active. */
    msg = notify(&good, sizeof(good));
    assert(error_handle_message(&msg) == -1);
    error_set(e, AGI_ERR_NOMEM, "other");
    assert(error_get_code(e) == AGI_ERR_IO);

    error_clear(e);
    assert(!error_has_error(e) && e->timestamp == 0);
    assert(e->message[0] == '\0' && e->code == AGI_OK);

    ErrorReportMsg bad;
    memset(&bad, 0, sizeof(bad));
    bad.code = AGI_ERR_IO;
    msg = notify(&bad, sizeof(bad)); /* empty message */
    assert(error_handle_message(&msg) == -1);
    strcpy(bad.message, "x");
    bad.code = AGI_OK;
    msg = notify(&bad, sizeof(bad));
    assert(error_handle_message(&msg) == -1);
    bad.code = AGI_ERR_STATE + 1;
    msg = notify(&bad, sizeof(bad));
    assert(error_handle_message(&msg) == -1);
    bad.code = AGI_ERR_IO;
    bad.timestamp = -1;
    msg = notify(&bad, sizeof(bad));
    assert(error_handle_message(&msg) == -1);
    bad.timestamp = 1;
    bad.message[10] = 'z'; /* nonzero padding */
    msg = notify(&bad, sizeof(bad));
    assert(error_handle_message(&msg) == -1);
    memset(&bad, 'a', sizeof(bad)); /* unterminated */
    msg = notify(&bad, sizeof(bad));
    assert(error_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(error_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_ERROR;
    assert(error_handle_message(&msg) == -1);
    assert(error_handle_message(NULL) == -1);
    assert(!error_has_error(e));

    /* Explicit API: validated, exact, no truncation. */
    error_set(e, AGI_OK, "not an error");
    assert(!error_has_error(e));
    error_set(e, AGI_ERR_IO, "");
    assert(!error_has_error(e));
    char long_msg[MAX_ERROR_MSG + 1];
    memset(long_msg, 'a', MAX_ERROR_MSG);
    long_msg[MAX_ERROR_MSG] = '\0';
    error_set(e, AGI_ERR_IO, long_msg);
    assert(!error_has_error(e));
    error_set(NULL, AGI_ERR_IO, "x");
    error_set(e, AGI_ERR_NOT_FOUND, "missing");
    assert(error_has_error(e) && error_get_code(e) == AGI_ERR_NOT_FOUND);
    error_init(NULL);
    error_run(NULL);
    error_cleanup(NULL);

    for (int i = 0; i < 200; i++) error_run(e);
    assert(error_has_error(e));
    assert(strcmp(error_get_message(e), "missing") == 0);
}

static void test_errors(void) {
    errors_init(errors_module_state());
    ErrorsState* es = errors_module_state();
    assert(errors_count(es) == 0);
    ErrorsLogMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.message, "first failure");
    good.code = AGI_ERR_INVALID;
    good.timestamp = 111;
    Message msg = notify(&good, sizeof(good));
    assert(errors_handle_message(&msg) == 0);
    assert(errors_count(es) == 1);
    const ErrorEntry* entry = errors_get(es, 0);
    assert(entry && strcmp(entry->message, "first failure") == 0);
    assert(entry->code == AGI_ERR_INVALID && entry->timestamp == 111);
    assert(errors_get(es, 1) == NULL);
    assert(errors_get(es, -1) == NULL);

    ErrorsLogMsg bad;
    memset(&bad, 0, sizeof(bad));
    bad.code = AGI_ERR_IO;
    msg = notify(&bad, sizeof(bad)); /* empty message */
    assert(errors_handle_message(&msg) == -1);
    strcpy(bad.message, "x");
    bad.code = AGI_OK;
    msg = notify(&bad, sizeof(bad));
    assert(errors_handle_message(&msg) == -1);
    bad.code = 99;
    msg = notify(&bad, sizeof(bad));
    assert(errors_handle_message(&msg) == -1);
    bad.code = AGI_ERR_IO;
    bad.timestamp = -1;
    msg = notify(&bad, sizeof(bad));
    assert(errors_handle_message(&msg) == -1);
    bad.timestamp = 1;
    bad.message[10] = 'z'; /* nonzero padding */
    msg = notify(&bad, sizeof(bad));
    assert(errors_handle_message(&msg) == -1);
    memset(&bad, 'a', sizeof(bad)); /* unterminated */
    msg = notify(&bad, sizeof(bad));
    assert(errors_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(errors_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(errors_handle_message(&msg) == -1);
    assert(errors_handle_message(NULL) == -1);
    assert(errors_count(es) == 1);

    /* Full log rejects; oldest entry is never evicted. */
    for (int i = 1; i < MAX_ERROR_LOG; i++) {
        msg = notify(&good, sizeof(good));
        assert(errors_handle_message(&msg) == 0);
    }
    msg = notify(&good, sizeof(good));
    assert(errors_handle_message(&msg) == -1);
    assert(errors_count(es) == MAX_ERROR_LOG);
    entry = errors_get(es, 0);
    assert(entry && entry->timestamp == 111);
    errors_log(es, AGI_ERR_IO, "overflow");
    assert(errors_count(es) == MAX_ERROR_LOG);

    errors_clear(es);
    assert(errors_count(es) == 0 && errors_get(es, 0) == NULL);
    errors_log(es, AGI_OK, "not an error");
    errors_log(es, AGI_ERR_IO, "");
    assert(errors_count(es) == 0);
    errors_log(es, AGI_ERR_STATE, "explicit");
    assert(errors_count(es) == 1);
    errors_init(NULL);
    errors_run(NULL);
    errors_cleanup(NULL);

    for (int i = 0; i < 200; i++) errors_run(es);
    assert(errors_count(es) == 1);
}

static void test_restriction(void) {
    restriction_init(restriction_module_state());
    RestrictionState* rs = restriction_module_state();
    assert(rs->is_active == 0 && rs->policy_text[0] == '\0');
    assert(rs->threshold == 0.0f && rs->penalty == 0.0f);
    assert(restriction_violate(rs) == -1); /* nothing defined */

    RestrictionReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.policy_text, "no external calls");
    good.category = 3;
    good.is_active = 1;
    good.threshold = 0.75f;
    good.penalty = 0.25f;
    Message msg = notify(&good, sizeof(good));
    assert(restriction_handle_message(&msg) == 0);
    assert(strcmp(rs->policy_text, "no external calls") == 0);
    assert(rs->category == 3 && rs->is_active == 1);
    assert(rs->threshold == 0.75f && rs->penalty == 0.25f);
    assert(rs->violation_count == 0);
    assert(restriction_get_penalty(rs) == 0.25f);

    /* Violation counts exactly; penalty does not compound. */
    assert(restriction_violate(rs) == 1);
    assert(restriction_violate(rs) == 2);
    assert(rs->penalty == 0.25f);
    for (int i = 0; i < 200; i++) restriction_run(rs);
    assert(rs->penalty == 0.25f && rs->violation_count == 2);

    /* No silent replacement of a defined policy. */
    msg = notify(&good, sizeof(good));
    assert(restriction_handle_message(&msg) == -1);
    restriction_define(rs, "other policy", 1, 0.5f);
    assert(strcmp(rs->policy_text, "no external calls") == 0);
    assert(rs->violation_count == 2); /* history stands */

    restriction_init(rs);
    RestrictionReportMsg bad;
    memset(&bad, 0, sizeof(bad));
    bad.is_active = 1;
    msg = notify(&bad, sizeof(bad)); /* empty policy */
    assert(restriction_handle_message(&msg) == -1);
    strcpy(bad.policy_text, "p");
    bad.category = -1;
    msg = notify(&bad, sizeof(bad));
    assert(restriction_handle_message(&msg) == -1);
    bad.category = 0;
    bad.is_active = 2;
    msg = notify(&bad, sizeof(bad));
    assert(restriction_handle_message(&msg) == -1);
    bad.is_active = 1;
    bad.threshold = NAN;
    msg = notify(&bad, sizeof(bad));
    assert(restriction_handle_message(&msg) == -1);
    bad.threshold = 1.5f; /* rejects instead of clamping */
    msg = notify(&bad, sizeof(bad));
    assert(restriction_handle_message(&msg) == -1);
    bad.threshold = 0.5f;
    bad.penalty = -0.1f;
    msg = notify(&bad, sizeof(bad));
    assert(restriction_handle_message(&msg) == -1);
    bad.penalty = 0.0f;
    bad.policy_text[10] = 'z'; /* nonzero padding */
    msg = notify(&bad, sizeof(bad));
    assert(restriction_handle_message(&msg) == -1);
    memset(&bad, 'a', sizeof(bad)); /* unterminated */
    msg = notify(&bad, sizeof(bad));
    assert(restriction_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(restriction_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_SHUTDOWN;
    assert(restriction_handle_message(&msg) == -1);
    assert(restriction_handle_message(NULL) == -1);
    assert(rs->policy_text[0] == '\0' && rs->is_active == 0);

    /* Explicit API: validated, exact, no clamping/truncation. */
    restriction_define(rs, "", 0, 0.5f);
    assert(rs->policy_text[0] == '\0');
    restriction_define(rs, "p", -1, 0.5f);
    assert(rs->policy_text[0] == '\0');
    restriction_define(rs, "p", 0, 2.0f);
    assert(rs->policy_text[0] == '\0');
    char long_policy[POLICY_TEXT_MAX + 1];
    memset(long_policy, 'a', POLICY_TEXT_MAX);
    long_policy[POLICY_TEXT_MAX] = '\0';
    restriction_define(rs, long_policy, 0, 0.5f);
    assert(rs->policy_text[0] == '\0');
    restriction_define(NULL, "p", 0, 0.5f);
    restriction_define(rs, "explicit policy", 2, 0.6f);
    assert(strcmp(rs->policy_text, "explicit policy") == 0);
    assert(rs->is_active == 1 && rs->threshold == 0.6f);
    assert(restriction_violate(rs) == 1);
    restriction_init(NULL);
    restriction_run(NULL);
    restriction_cleanup(NULL);
    for (int i = 0; i < 200; i++) restriction_run(rs);
    assert(rs->penalty == 0.0f && rs->violation_count == 1);
}

int main(void) {
    test_alert();
    test_alertness();
    test_warning();
    test_error();
    test_errors();
    test_restriction();
    printf("alerting handler tests passed\n");
    return 0;
}
