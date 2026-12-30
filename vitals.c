/*
 * vitals.c — health measurement facade for the experimental runtime.
 * Measurements remain unavailable until real platform sources are wired;
 * consumers must not turn missing telemetry into health evidence.
 */
#include "vitals.h"
#include "protocols.h"  /* ProtoReplyMsg correlated replies */
#include <math.h>
#include <stdio.h>
#include <limits.h>
#include <string.h>

static VitalsState vitals_state = {0};

void vitals_init(void* state) {
    VitalsState* v = (VitalsState*)state;
    if (!v) return;
    /* NAN is the explicit unavailable sentinel until real platform probes exist. */
    v->cpu_load = NAN;
    v->memory_usage = NAN;
    v->temperature = NAN;
    v->uptime_hours = NAN;
    v->tick_count = 0;
    v->error_count = 0;
    v->recovery_count = 0;
    v->initialized = 1;
}

float vitals_get_health_score(VitalsState* v) {
    if (!v || !v->initialized || !isfinite(v->cpu_load) ||
        !isfinite(v->memory_usage) || !isfinite(v->temperature)) {
        return NAN;
    }

    float cpu_health = 1.0f - v->cpu_load;
    float memory_health = 1.0f - v->memory_usage;
    float temp_health = 1.0f - v->temperature;
    return (cpu_health + memory_health + temp_health) / 3.0f;
}

void vitals_run(void* state) {
    /* No trustworthy platform measurements are wired yet.
       Leave unknown values unknown; never synthesize telemetry. */
    (void)state;
}

void vitals_cleanup(void* state) {
    VitalsState* v = (VitalsState*)state;
    if (!v) return;
    printf("[Vitals] CPU/memory/temperature/uptime: unmeasured\n");
    printf("[Vitals] Health score: ");
    float health = vitals_get_health_score(v);
    if (isfinite(health)) printf("%.2f\n", health);
    else printf("unavailable\n");
    printf("[Vitals] Errors: %d, Recoveries: %d\n",
           v->error_count, v->recovery_count);
}

VitalsState* vitals_module_state(void) {
    return &vitals_state;
}

Module* vitals_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "vitals", &vitals_state, vitals_init, vitals_run, vitals_cleanup);
    }
    return &m;
}

int vitals_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) {
        if (msg->size != sizeof(VitalsCmdMsg)) return -1;
        VitalsCmdMsg cmd; memcpy(&cmd, msg->data, sizeof(cmd));
        if (cmd.magic != VITALS_CMD_MAGIC || msg->is_remote) return -1;
        int result = -1; double value_f = 0;
        if (cmd.op == VITALS_CMD_REPORT) {
            VitalsReportMsg report = {cmd.cpu_load, cmd.memory_usage,
                                      cmd.temperature, cmd.uptime_hours};
            Message notify; memset(&notify, 0, sizeof(notify));
            notify.type = MSG_NOTIFY; notify.size = sizeof(report);
            memcpy(notify.data, &report, sizeof(report));
            result = vitals_handle_message(&notify);
        } else if (cmd.op == VITALS_CMD_SCORE) {
            float score = vitals_get_health_score(&vitals_state);
            result = isfinite(score) ? 0 : -1;
            if (result == 0) value_f = score;
        } else if (cmd.op == VITALS_CMD_ERROR) {
            if (vitals_state.error_count < INT_MAX) {
                vitals_state.error_count++;
                result = 0;
            }
        } else if (cmd.op == VITALS_CMD_RECOVERY) {
            if (vitals_state.recovery_count < INT_MAX) {
                vitals_state.recovery_count++;
                result = 0;
            }
        }
        proto_reply_module("vitals", msg, cmd.op, result,
                           vitals_state.error_count, value_f, NULL);
        return result;
    }
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(VitalsReportMsg)) {
        return -1;
    }
    VitalsReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!isfinite(payload.cpu_load) || payload.cpu_load < 0.0f ||
        payload.cpu_load > 1.0f ||
        !isfinite(payload.memory_usage) ||
        payload.memory_usage < 0.0f || payload.memory_usage > 1.0f ||
        !isfinite(payload.temperature) ||
        payload.temperature < 0.0f || payload.temperature > 1.0f ||
        !isfinite(payload.uptime_hours) ||
        payload.uptime_hours < 0.0f) {
        return -1;
    }
    vitals_state.cpu_load = payload.cpu_load;
    vitals_state.memory_usage = payload.memory_usage;
    vitals_state.temperature = payload.temperature;
    vitals_state.uptime_hours = payload.uptime_hours;
    vitals_state.initialized = 1;
    return 0;
}
