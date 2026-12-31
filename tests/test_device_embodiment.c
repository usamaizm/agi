#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "../device_probe.h"
#include "../embodiment_interface.h"

static agi_status probe_available(void* ctx, DeviceProbeResult* result_out) {
    (void)ctx;
    memset(result_out, 0, sizeof(*result_out));
    result_out->status = DEVICE_STATUS_AVAILABLE;
    result_out->capabilities = DEVICE_CAP_CONTROL | DEVICE_CAP_READ;
    return AGI_OK;
}

static agi_status probe_absent(void* ctx, DeviceProbeResult* result_out) {
    (void)ctx;
    memset(result_out, 0, sizeof(*result_out));
    result_out->status = DEVICE_STATUS_UNAVAILABLE;
    strcpy(result_out->reason, "no such hardware attached");
    return AGI_OK;
}

static agi_status probe_broken(void* ctx, DeviceProbeResult* result_out) {
    (void)ctx;
    (void)result_out;
    return AGI_ERR_IO;
}

static agi_status probe_overclaim(void* ctx, DeviceProbeResult* result_out) {
    (void)ctx;
    memset(result_out, 0, sizeof(*result_out));
    result_out->status = DEVICE_STATUS_AVAILABLE;
    result_out->capabilities = DEVICE_CAP_CONTROL | DEVICE_CAP_WRITE;
    return AGI_OK;
}

static int executor_calls;
static agi_status executor_ok(void* ctx, const EmbodimentCommand* command) {
    (void)ctx;
    assert(command->op == EMBODIMENT_OP_ACTUATE);
    executor_calls++;
    return AGI_OK;
}

static agi_status executor_fail(void* ctx, const EmbodimentCommand* command) {
    (void)ctx;
    (void)command;
    return AGI_ERR_IO;
}

static EmbodimentCommand actuate(const char* channel) {
    EmbodimentCommand command;
    memset(&command, 0, sizeof(command));
    strcpy(command.channel, channel);
    command.op = EMBODIMENT_OP_ACTUATE;
    command.magnitude = 0.5f;
    command.duration_ms = 100;
    return command;
}

int main(void) {
    DeviceProbeEntry entry;
    EmbodimentCommand command;
    EmbodimentRefusal refusal = EMBODIMENT_REFUSED_NONE;
    Message msg;

    device_probe_init(device_probe_module_state());
    embodiment_interface_init(embodiment_interface_module_state());

    /* Built-ins only: three standard streams plus the V4L2
     * video_capture_0 backend, UNKNOWN until scanned, and no
     * microphone/actuator is invented. The camera entry exists
     * but measures UNAVAILABLE where no camera is attached. */
    assert(device_probe_count() == 4);
    assert(device_probe_lookup("video_capture_0", &entry) == AGI_OK);
    assert(entry.kind == DEVICE_KIND_CAMERA);
    assert(entry.status == DEVICE_STATUS_UNKNOWN);
    assert(device_probe_lookup("standard_input", &entry) == AGI_OK);
    assert(entry.status == DEVICE_STATUS_UNKNOWN);
    assert(device_probe_lookup("front_camera", &entry) ==
           AGI_ERR_NOT_FOUND);
    assert(device_probe_available("front_camera", DEVICE_CAP_READ) == 0);

    /* Registration validation is fail-closed. */
    assert(device_probe_register("Bad Name", DEVICE_KIND_CAMERA,
                                 DEVICE_CAP_READ, probe_available, NULL) ==
           AGI_ERR_INVALID);
    assert(device_probe_register("double__underscore", DEVICE_KIND_CAMERA,
                                 DEVICE_CAP_READ, probe_available, NULL) ==
           AGI_ERR_INVALID);
    assert(device_probe_register("standard_input", DEVICE_KIND_CAMERA,
                                 DEVICE_CAP_READ, probe_available, NULL) ==
           AGI_ERR_STATE);
    assert(device_probe_register("arm_actuator", DEVICE_KIND_ACTUATOR,
                                 DEVICE_CAP_CONTROL, probe_available,
                                 NULL) == AGI_OK);
    assert(device_probe_register("lidar_sensor", DEVICE_KIND_SENSOR,
                                 DEVICE_CAP_READ, probe_absent, NULL) ==
           AGI_OK);
    assert(device_probe_register("flaky_sensor", DEVICE_KIND_SENSOR,
                                 DEVICE_CAP_READ, probe_broken, NULL) ==
           AGI_OK);
    assert(device_probe_register("narrow_actuator", DEVICE_KIND_ACTUATOR,
                                 DEVICE_CAP_CONTROL, probe_overclaim,
                                 NULL) == AGI_OK);

    /* Before any scan nothing is available. */
    assert(device_probe_available("arm_actuator", DEVICE_CAP_CONTROL) == 0);
    assert(device_probe_scan(0) == -1);
    assert(device_probe_scan(1000) >= 1); /* arm + narrow at least */
    assert(device_probe_available("arm_actuator", DEVICE_CAP_CONTROL) == 1);
    assert(device_probe_available("lidar_sensor", DEVICE_CAP_READ) == 0);
    assert(device_probe_lookup("lidar_sensor", &entry) == AGI_OK);
    assert(entry.status == DEVICE_STATUS_UNAVAILABLE);
    assert(strcmp(entry.reason, "no such hardware attached") == 0);
    assert(device_probe_lookup("flaky_sensor", &entry) == AGI_OK);
    assert(entry.status == DEVICE_STATUS_UNKNOWN); /* failing probe */
    /* Overclaim narrowed to declared capabilities. */
    assert(device_probe_available("narrow_actuator", DEVICE_CAP_CONTROL) == 1);
    assert(device_probe_available("narrow_actuator", DEVICE_CAP_WRITE) == 0);
    assert(device_probe_scan(999) == -1); /* time must not go backward */

    /* Embodiment gates, in order. */
    assert(embodiment_interface_bind_channel(
               "arm", EMBODIMENT_CHANNEL_MOTOR, "arm_actuator",
               executor_ok, NULL) == AGI_OK);
    assert(embodiment_interface_bind_channel(
               "arm", EMBODIMENT_CHANNEL_MOTOR, "arm_actuator",
               executor_ok, NULL) == AGI_ERR_STATE);
    assert(embodiment_interface_bind_channel(
               "eye", EMBODIMENT_CHANNEL_VISION, "front_camera",
               executor_ok, NULL) == AGI_OK);
    assert(embodiment_interface_bind_channel(
               "hand", EMBODIMENT_CHANNEL_MOTOR, "arm_actuator",
               NULL, NULL) == AGI_OK);
    assert(embodiment_interface_bind_channel(
               "faulty", EMBODIMENT_CHANNEL_MOTOR, "arm_actuator",
               executor_fail, NULL) == AGI_OK);

    command = actuate("arm");
    assert(embodiment_interface_submit(&command, &refusal) != AGI_OK);
    assert(refusal == EMBODIMENT_REFUSED_DISABLED);
    assert(executor_calls == 0);

    assert(embodiment_interface_enable() == AGI_OK);
    assert(embodiment_interface_channel_ready("arm", EMBODIMENT_OP_ACTUATE));
    assert(embodiment_interface_submit(&command, &refusal) == AGI_OK);
    assert(refusal == EMBODIMENT_REFUSED_NONE);
    assert(executor_calls == 1);
    assert(embodiment_interface_module_state()->executed_count == 1);

    command = actuate("eye"); /* device never probed into existence */
    assert(embodiment_interface_submit(&command, &refusal) != AGI_OK);
    assert(refusal == EMBODIMENT_REFUSED_UNAVAILABLE);
    command = actuate("hand"); /* present device, no executor */
    assert(embodiment_interface_submit(&command, &refusal) != AGI_OK);
    assert(refusal == EMBODIMENT_REFUSED_NO_EXECUTOR);
    command = actuate("faulty");
    assert(embodiment_interface_submit(&command, &refusal) != AGI_OK);
    assert(refusal == EMBODIMENT_REFUSED_EXECUTOR_ERROR);
    command = actuate("missing_channel");
    assert(embodiment_interface_submit(&command, &refusal) != AGI_OK);
    assert(refusal == EMBODIMENT_REFUSED_UNKNOWN_CHANNEL);
    command = actuate("arm");
    command.magnitude = NAN;
    assert(embodiment_interface_submit(&command, &refusal) != AGI_OK);
    assert(refusal == EMBODIMENT_REFUSED_INVALID);
    command.magnitude = 2.0f;
    assert(embodiment_interface_submit(&command, &refusal) != AGI_OK);
    assert(refusal == EMBODIMENT_REFUSED_INVALID);
    assert(executor_calls == 1); /* refusals never execute */

    /* Emergency stop latches; reset does not re-enable. */
    embodiment_interface_emergency_stop();
    command = actuate("arm");
    assert(embodiment_interface_submit(&command, &refusal) != AGI_OK);
    assert(refusal == EMBODIMENT_REFUSED_EMERGENCY_STOP);
    assert(embodiment_interface_enable() == AGI_ERR_STATE);
    embodiment_interface_reset_emergency_stop();
    assert(embodiment_interface_submit(&command, &refusal) != AGI_OK);
    assert(refusal == EMBODIMENT_REFUSED_DISABLED);
    assert(embodiment_interface_enable() == AGI_OK);

    /* Handler envelopes: local typed only, remote rejected. */
    memset(&msg, 0, sizeof(msg));
    {
        DeviceProbeCommand scan;
        memset(&scan, 0, sizeof(scan));
        scan.magic = DEVICE_PROBE_COMMAND_MAGIC;
        scan.op = DEVICE_PROBE_OP_SCAN;
        scan.now_ms = 2000;
        msg.type = MSG_REQUEST;
        msg.size = sizeof(scan);
        memcpy(msg.data, &scan, sizeof(scan));
        assert(device_probe_handle_message(&msg) == 0);
        msg.is_remote = 1;
        assert(device_probe_handle_message(&msg) == -1);
        msg.is_remote = 0;
        scan.op = DEVICE_PROBE_OP_QUERY;
        scan.now_ms = 0;
        scan.required_capabilities = DEVICE_CAP_CONTROL;
        strcpy(scan.name, "arm_actuator");
        memcpy(msg.data, &scan, sizeof(scan));
        assert(device_probe_handle_message(&msg) == 0);
        strcpy(scan.name, "front_camera");
        memcpy(msg.data, &scan, sizeof(scan));
        assert(device_probe_handle_message(&msg) == -1);
    }
    memset(&msg, 0, sizeof(msg));
    {
        EmbodimentInterfaceCommandMsg envelope;
        memset(&envelope, 0, sizeof(envelope));
        envelope.magic = EMBODIMENT_INTERFACE_COMMAND_MAGIC;
        envelope.command = actuate("arm");
        msg.type = MSG_REQUEST;
        msg.size = sizeof(envelope);
        memcpy(msg.data, &envelope, sizeof(envelope));
        assert(embodiment_interface_handle_message(&msg) == 0);
        assert(executor_calls == 2);
        msg.is_remote = 1;
        assert(embodiment_interface_handle_message(&msg) == -1);
        assert(executor_calls == 2);
    }

    printf("test_device_embodiment: OK\n");
    return 0;
}
