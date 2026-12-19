#include "alert.h"
#include <math.h>
#include <string.h>
#include <time.h>

static AlertState alert_state = {0};

void alert_init(void* state) {
    AlertState* a = (AlertState*)state;
    /* Unreported levels stay 0; no level is invented. */
    if (a) memset(a, 0, sizeof(*a));
}

void alert_run(void* state) {
    /* No tick drift: levels change only by producer report. */
    (void)state;
}

void alert_cleanup(void* state) {
    AlertState* a = (AlertState*)state;
    if (a) memset(a, 0, sizeof(*a));
}

void alert_wake(AlertState* a) {
    if (!a) return;
    a->is_awake = 1;
    a->last_alert_time = time(NULL);
}

void alert_sleep(AlertState* a) {
    if (!a) return;
    a->is_awake = 0;
}

void alert_stimulate(AlertState* a, float intensity) {
    if (!a || !isfinite(intensity) || intensity < 0.0f ||
        intensity > 1.0f) {
        return;
    }
    /* A stimulus is an event, not a level: stamp it and let
     * the producer report any resulting levels. */
    a->last_alert_time = time(NULL);
}

float alert_get_level(AlertState* a) {
    return a ? a->level : 0.0f;
}

static int valid_unit(float v) {
    return isfinite(v) && v >= 0.0f && v <= 1.0f;
}

int alert_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(AlertReportMsg)) {
        return -1;
    }
    AlertReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!valid_unit(payload.level) || !valid_unit(payload.arousal) ||
        !valid_unit(payload.readiness) ||
        !valid_unit(payload.vigilance) ||
        (payload.is_awake != 0 && payload.is_awake != 1) ||
        payload.last_alert_time < 0) {
        return -1;
    }
    alert_state.level = payload.level;
    alert_state.arousal = payload.arousal;
    alert_state.readiness = payload.readiness;
    alert_state.vigilance = payload.vigilance;
    alert_state.is_awake = (int)payload.is_awake;
    alert_state.last_alert_time = (time_t)payload.last_alert_time;
    return 0;
}

AlertState* alert_module_state(void) {
    return &alert_state;
}

Module* alert_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "alert", &alert_state, alert_init, alert_run, alert_cleanup);
    }
    return &m;
}
