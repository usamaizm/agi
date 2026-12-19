/*
 * spawn.c — producer-reported readiness bookkeeping for the
 * spawn proposal. This module does not establish a real
 * reproduction capability; readiness is a producer
 * assertion and an attempt is an explicit caller action.
 */
#include "spawn.h"

#include <math.h>
#include <string.h>

static SpawnState spawn_state = {0};

static int spawn_unit_or_unreported(float value) {
    return value == -1.0f ||
           (isfinite(value) && value >= 0.0f && value <= 1.0f);
}

static int spawn_state_valid(const SpawnState* s) {
    return s && spawn_unit_or_unreported(s->energy) &&
           spawn_unit_or_unreported(s->maturity) &&
           (s->spawn_ready == 0 || s->spawn_ready == 1) &&
           (s->spawn_ready == 0 ||
            (s->energy >= 0.0f && s->maturity >= 0.0f)) &&
           s->last_maturity_check >= 0 &&
           s->generation_count >= 0;
}

void spawn_init(void* state) {
    SpawnState* s = (SpawnState*)state;
    if (!s) return;
    memset(s, 0, sizeof(*s));
    s->energy = -1.0f;
    s->maturity = -1.0f;
}

int spawn_attempt(SpawnState* s) {
    if (!spawn_state_valid(s) || !s->spawn_ready ||
        s->energy < 0.5f) {
        return 0;
    }
    s->generation_count++;
    s->energy -= 0.5f;
    s->spawn_ready = 0;
    s->maturity = -1.0f;
    return 1;
}

float spawn_get_maturity(SpawnState* s) {
    return s ? s->maturity : 0.0f;
}

void spawn_run(void* state) {
    /* No tick drift: energy/maturity/readiness are
     * producer-reported, never derived by formula from
     * other modules' state or clamped into range. */
    (void)state;
}

void spawn_cleanup(void* state) {
    spawn_init(state);
}

int spawn_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(SpawnReportMsg)) {
        return -1;
    }
    SpawnReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!spawn_unit_or_unreported(payload.energy) ||
        !spawn_unit_or_unreported(payload.maturity) ||
        (payload.spawn_ready != 0 && payload.spawn_ready != 1) ||
        (payload.spawn_ready == 1 &&
         (payload.energy < 0.0f || payload.maturity < 0.0f)) ||
        payload.last_maturity_check < 0 ||
        payload.generation_count < 0 ||
        !spawn_state_valid(&spawn_state)) {
        return -1;
    }
    spawn_state.energy = payload.energy;
    spawn_state.maturity = payload.maturity;
    spawn_state.spawn_ready = payload.spawn_ready;
    spawn_state.last_maturity_check =
        (time_t)payload.last_maturity_check;
    spawn_state.generation_count = payload.generation_count;
    return 0;
}

SpawnState* spawn_module_state(void) {
    return &spawn_state;
}

Module* spawn_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "spawn", &spawn_state,
                      spawn_init, spawn_run, spawn_cleanup);
    }
    return &m;
}
