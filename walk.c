#include "walk.h"
#include <math.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void walk_init(void* state) {
    WalkState* w = (WalkState*)state;
    w->speed = 1.2f;
    w->direction = 0.0f;
    w->distance_walked = 0.0f;
    w->stamina = 100.0f;
    w->is_walking = 0;
}

void walk_run(void* state) {
    /* No fabricated drift: distance, stamina, and speed do not
     * move on a timer; they change only on producer reports. */
    (void)state;
}

void walk_cleanup(void* state) {
    (void)state;
}

void walk_set_direction(WalkState* w, float dir) {
    if (!w) return;
    w->direction = fmodf(dir, 360.0f);
    if (w->direction < 0.0f) w->direction += 360.0f;
    w->is_walking = 1;
}

float walk_get_speed(WalkState* w) {
    return w ? w->speed : 0.0f;
}

void walk_stop(WalkState* w) {
    if (!w) return;
    w->is_walking = 0;
    w->speed = 0.0f;
}

static WalkState walk_state = {0};

WalkState* walk_module_state(void) {
    return &walk_state;
}

Module* walk_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "walk", &walk_state, walk_init, walk_run, walk_cleanup);
    }
    return &m;
}

int walk_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(WalkReportMsg)) {
        return -1;
    }
    WalkReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!isfinite(payload.speed) || payload.speed < 0.0f ||
        !isfinite(payload.direction) || payload.direction < 0.0f ||
        payload.direction >= 360.0f ||
        !isfinite(payload.distance_walked) ||
        payload.distance_walked < 0.0f ||
        !isfinite(payload.stamina) || payload.stamina < 0.0f ||
        payload.stamina > 100.0f ||
        (payload.is_walking != 0 && payload.is_walking != 1) ||
        (payload.is_walking == 0 && payload.speed != 0.0f)) {
        return -1;
    }
    walk_state.speed = payload.speed;
    walk_state.direction = payload.direction;
    walk_state.distance_walked = payload.distance_walked;
    walk_state.stamina = payload.stamina;
    walk_state.is_walking = payload.is_walking;
    return 0;
}
