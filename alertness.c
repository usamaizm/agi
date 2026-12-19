#include "alertness.h"
#include <math.h>
#include <string.h>

static AlertnessState state = {0};

void alertness_init(void* st) {
    AlertnessState* a = (AlertnessState*)st;
    /* Unreported levels stay 0; no baseline is invented. */
    if (a) memset(a, 0, sizeof(*a));
}

void alertness_run(void* st) {
    /* No tick drift and no synthesized snapshots: history is
     * producer-reported only. */
    (void)st;
}

void alertness_cleanup(void* st) {
    AlertnessState* a = (AlertnessState*)st;
    if (a) memset(a, 0, sizeof(*a));
}

void alertness_stimulate(AlertnessState* a, float amount) {
    if (!a || !isfinite(amount) || amount < 0.0f || amount > 1.0f) {
        return;
    }
    /* A stimulus is an event, not a level: the producer
     * reports any resulting level by snapshot. */
}

void alertness_rest(AlertnessState* a) {
    if (!a) return;
    a->fatigue = 0.0f;
    a->sustained_cycles = 0;
}

float alertness_get_level(AlertnessState* a) {
    return a ? a->current_level : 0.0f;
}

float alertness_get_focus(AlertnessState* a) {
    if (!a || !isfinite(a->current_level) || !isfinite(a->fatigue)) {
        return 0.0f;
    }
    float focus = a->current_level * (1.0f - a->fatigue * 0.7f);
    return focus < 0.0f ? 0.0f : focus;
}

int alertness_is_alert(AlertnessState* a) {
    return a && a->current_level > 0.4f;
}

static int valid_unit(float v) {
    return isfinite(v) && v >= ALERTNESS_MIN && v <= ALERTNESS_MAX;
}

int alertness_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(AlertnessSnapshotMsg)) {
        return -1;
    }
    AlertnessSnapshotMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!valid_unit(payload.level) ||
        !valid_unit(payload.sustained_focus) ||
        !valid_unit(payload.distractibility) ||
        !valid_unit(payload.vigilance) || payload.timestamp < 0 ||
        state.history_count < 0 ||
        state.history_count >= MAX_ALERTNESS_HISTORY) {
        return -1;
    }
    AlertnessSnapshot* snap = &state.history[state.history_count];
    memset(snap, 0, sizeof(*snap));
    snap->level = payload.level;
    snap->sustained_focus = payload.sustained_focus;
    snap->distractibility = payload.distractibility;
    snap->vigilance = payload.vigilance;
    snap->timestamp = (time_t)payload.timestamp;
    state.history_count++;
    state.current_level = payload.level;
    state.last_update = (time_t)payload.timestamp;
    return 0;
}

AlertnessState* alertness_module_state(void) {
    return &state;
}

Module* alertness_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "alertness", &state, alertness_init, alertness_run, alertness_cleanup);
    }
    return &m;
}
