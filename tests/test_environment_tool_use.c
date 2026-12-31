#include "environment_interface.h"
#include "tool_use.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static int backend_calls;
static double backend_last;
static int fake_backend(const char* channel, double value, void* user) {
    (void)channel;
    (void)user;
    backend_calls++;
    backend_last = value;
    return value < 0.0 ? -1 : 0;
}

static int executor_calls;
static int fake_executor(const char* tool, const double* args,
                         size_t arg_count, double* result_out,
                         char* output, size_t output_cap, void* user) {
    (void)tool;
    (void)user;
    executor_calls++;
    double sum = 0.0;
    for (size_t i = 0; i < arg_count; i++) sum += args[i];
    *result_out = sum;
    if (output && output_cap > 0) {
        snprintf(output, output_cap, "sum=%.1f", sum);
    }
    return 0;
}

static Message make_msg(MessageType type, const void* data, size_t size) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = type;
    msg.size = size;
    memcpy(msg.data, data, size);
    return msg;
}

int main(void) {
    environment_interface_init(environment_interface_module_state());
    tool_use_init(tool_use_module_state());

    /* Channel declaration discipline. */
    assert(environment_interface_declare_channel(
               "temperature_c", ENVIRONMENT_CHANNEL_OBSERVE, -40.0,
               85.0) == 0);
    assert(environment_interface_declare_channel(
               "temperature_c", ENVIRONMENT_CHANNEL_OBSERVE, 0.0,
               1.0) != 0);
    assert(environment_interface_declare_channel(
               "Bad Name", ENVIRONMENT_CHANNEL_OBSERVE, 0.0, 1.0) != 0);
    assert(environment_interface_declare_channel(
               "motor_speed", ENVIRONMENT_CHANNEL_ACT, -1.0, 1.0) == 0);
    assert(environment_interface_declare_channel(
               "broken", ENVIRONMENT_CHANNEL_ACT, 2.0, 1.0) != 0);

    /* Unknown is not zero. */
    double value = 123.0;
    assert(environment_interface_latest("temperature_c", &value,
                                        NULL) != 0);
    assert(value == 123.0);

    /* Observations: measured, in range, monotonic time. */
    assert(environment_interface_observe("temperature_c", 21.5, 100) ==
           0);
    assert(environment_interface_latest("temperature_c", &value,
                                        NULL) == 0);
    assert(value == 21.5);
    assert(environment_interface_observe("temperature_c", 200.0, 200) ==
           ENVIRONMENT_INTERFACE_ERR_RANGE);
    assert(environment_interface_observe("temperature_c", NAN, 200) ==
           ENVIRONMENT_INTERFACE_ERR_RANGE);
    assert(environment_interface_observe("temperature_c", 22.0, 50) ==
           ENVIRONMENT_INTERFACE_ERR_INVALID);
    assert(environment_interface_observe("motor_speed", 0.5, 200) ==
           ENVIRONMENT_INTERFACE_ERR_INVALID);
    assert(environment_interface_latest("temperature_c", &value,
                                        NULL) == 0);
    assert(value == 21.5); /* rejects left state untouched */

    /* Action with no backend: unavailable, counted, not faked. */
    assert(environment_interface_act("motor_speed", 0.5) ==
           ENVIRONMENT_INTERFACE_ERR_UNAVAILABLE);
    assert(environment_interface_act("motor_speed", 5.0) ==
           ENVIRONMENT_INTERFACE_ERR_RANGE);
    const EnvironmentChannel* motor =
        environment_interface_channel("motor_speed");
    assert(motor && motor->actions_executed == 0);
    assert(motor->actions_unavailable == 1);

    /* Backend attached: real callback, verbatim outcome. */
    assert(environment_interface_set_backend("temperature_c",
                                             fake_backend, NULL) != 0);
    assert(environment_interface_set_backend("motor_speed",
                                             fake_backend, NULL) == 0);
    assert(environment_interface_act("motor_speed", 0.25) == 0);
    assert(backend_calls == 1 && backend_last == 0.25);
    assert(environment_interface_act("motor_speed", -0.5) ==
           ENVIRONMENT_INTERFACE_ERR_BACKEND);
    assert(environment_interface_channel("motor_speed")
               ->actions_executed == 1);
    assert(environment_interface_channel("motor_speed")
               ->actions_failed == 1);

    /* Handler: report exact-match, command observe, remote reject. */
    EnvironmentInterfaceState* es =
        environment_interface_module_state();
    EnvironmentInterfaceReportMsg report = {
        (int64_t)es->channel_count,
        (int64_t)es->observations_recorded,
        (int64_t)es->actions_requested,
        (int64_t)es->actions_executed,
        (int64_t)es->actions_unavailable};
    Message msg = make_msg(MSG_NOTIFY, &report, sizeof(report));
    assert(environment_interface_handle_message(&msg) == 0);
    report.actions_executed++;
    msg = make_msg(MSG_NOTIFY, &report, sizeof(report));
    assert(environment_interface_handle_message(&msg) == -1);

    EnvironmentInterfaceCommand cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.magic = ENVIRONMENT_INTERFACE_COMMAND_MAGIC;
    cmd.op = ENVIRONMENT_COMMAND_OBSERVE;
    strcpy(cmd.channel, "temperature_c");
    cmd.value = 23.0;
    cmd.at_ms = 300;
    msg = make_msg(MSG_REQUEST, &cmd, sizeof(cmd));
    assert(environment_interface_handle_message(&msg) == 0);
    msg.is_remote = 1;
    cmd.value = 24.0;
    cmd.at_ms = 400;
    memcpy(msg.data, &cmd, sizeof(cmd));
    assert(environment_interface_handle_message(&msg) == -1);
    assert(environment_interface_latest("temperature_c", &value,
                                        NULL) == 0);
    assert(value == 23.0);

    /* Tools: declare, validate, confirm, unavailable, execute. */
    double mins[2] = {0.0, 0.0};
    double maxs[2] = {10.0, 10.0};
    assert(tool_use_declare("add_numbers", TOOL_EFFECT_READ, 2, mins,
                            maxs) == 0);
    assert(tool_use_declare("add_numbers", TOOL_EFFECT_READ, 0, NULL,
                            NULL) != 0);
    assert(tool_use_declare("write_file", TOOL_EFFECT_WRITE, 1, mins,
                            maxs) == 0);

    double args[2] = {2.0, 3.0};
    double result = -1.0;
    char output[64] = {0};
    assert(tool_use_invoke("add_numbers", args, 2, false, &result,
                           output, sizeof(output)) ==
           TOOL_USE_ERR_UNAVAILABLE);
    assert(result == -1.0); /* no fabricated result */
    assert(tool_use_invoke("missing_tool", args, 2, false, NULL, NULL,
                           0) == TOOL_USE_ERR_NOT_FOUND);
    double bad[2] = {2.0, 99.0};
    assert(tool_use_invoke("add_numbers", bad, 2, false, NULL, NULL,
                           0) == TOOL_USE_ERR_RANGE);
    assert(tool_use_invoke("add_numbers", args, 1, false, NULL, NULL,
                           0) == TOOL_USE_ERR_INVALID);

    assert(tool_use_set_executor("add_numbers", fake_executor, NULL) ==
           0);
    assert(tool_use_set_executor("write_file", fake_executor, NULL) ==
           0);
    assert(tool_use_invoke("add_numbers", args, 2, false, &result,
                           output, sizeof(output)) == 0);
    assert(result == 5.0);
    assert(strcmp(output, "sum=5.0") == 0);

    /* Write tools need confirmation even with an executor. */
    int before = executor_calls;
    assert(tool_use_invoke("write_file", args, 1, false, NULL, NULL,
                           0) == TOOL_USE_ERR_UNCONFIRMED);
    assert(executor_calls == before);
    assert(tool_use_invoke("write_file", args, 1, true, &result, NULL,
                           0) == 0);
    assert(result == 2.0);

    /* Audit records every outcome in order. */
    ToolAuditEntry audit[TOOL_USE_AUDIT_MAX];
    size_t n = tool_use_audit(audit, TOOL_USE_AUDIT_MAX);
    assert(n == 7);
    assert(audit[0].outcome == TOOL_OUTCOME_UNAVAILABLE);
    assert(audit[5].outcome == TOOL_OUTCOME_REJECTED);
    assert(audit[6].outcome == TOOL_OUTCOME_EXECUTED);
    for (size_t i = 1; i < n; i++) {
        assert(audit[i].sequence > audit[i - 1].sequence);
    }

    /* Handler report + command; remote rejects. */
    ToolUseState* ts = tool_use_module_state();
    ToolUseReportMsg treport = {(int64_t)ts->tool_count,
                                (int64_t)ts->invocations,
                                (int64_t)ts->executed,
                                (int64_t)ts->unavailable,
                                (int64_t)ts->rejected};
    msg = make_msg(MSG_NOTIFY, &treport, sizeof(treport));
    assert(tool_use_handle_message(&msg) == 0);
    ToolUseCommand tcmd;
    memset(&tcmd, 0, sizeof(tcmd));
    tcmd.magic = TOOL_USE_COMMAND_MAGIC;
    tcmd.arg_count = 2;
    strcpy(tcmd.tool, "add_numbers");
    tcmd.args[0] = 1.0;
    tcmd.args[1] = 1.0;
    msg = make_msg(MSG_REQUEST, &tcmd, sizeof(tcmd));
    assert(tool_use_handle_message(&msg) == 0);
    msg.is_remote = 1;
    assert(tool_use_handle_message(&msg) == -1);

    printf("test_environment_tool_use: OK\n");
    return 0;
}
