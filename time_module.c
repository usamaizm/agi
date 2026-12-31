#include "time_module.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static TimeState time_state = {0};

static int valid_speed(float factor) {
    return isfinite(factor) && factor > 0.0f && factor <= 1000000.0f;
}

static void refresh(TimeState* t, time_t now) {
    double elapsed = difftime(now, t->anchor_time);
    if (elapsed < 0.0) elapsed = 0.0;
    t->current_time = t->base_time + (time_t)(elapsed * t->speed_factor);
}

void time_module_init(void* state) {
    TimeState* t = (TimeState*)state;
    if (!t) return;
    memset(t, 0, sizeof(*t));
    t->start_time = time(NULL);
    t->anchor_time = t->start_time;
    t->base_time = t->start_time;
    t->current_time = t->start_time;
    t->tick_count = 0;
    t->speed_factor = 1.0f;
}

void time_module_run(void* state) {
    TimeState* t = (TimeState*)state;
    if (!t) return;
    t->tick_count++;
    refresh(t, time(NULL));
}

void time_module_cleanup(void* state) {
    TimeState* t = (TimeState*)state;
    if (t) {
        printf("[Time] Ran %d ticks\n", t->tick_count);
    }
}

time_t time_module_get_time(TimeState* t) {
    return t ? t->current_time : 0;
}

void time_module_set_speed(TimeState* t, float factor) {
    if (!t || !valid_speed(factor)) return;
    time_t now = time(NULL);
    refresh(t, now);
    t->base_time = t->current_time;
    t->anchor_time = now;
    t->speed_factor = factor;
}

static int time_handle_command(const Message* msg) {
    if (msg->is_remote || msg->size != sizeof(TimeCmdMsg)) return -1;
    TimeCmdMsg cmd;
    memcpy(&cmd, msg->data, sizeof(cmd));
    if (cmd.magic != TIME_CMD_MAGIC) return -1;
    if (cmd.op == TIME_CMD_TICK) {
        if (cmd.speed != 0.0f) return -1;
        time_module_run(&time_state);
        return 0;
    }
    if (!valid_speed(cmd.speed)) return -1;
    if (cmd.op == TIME_CMD_QUERY_SPEED)
        return time_state.speed_factor == cmd.speed ? 0 : -1;
    if (cmd.op != TIME_CMD_SET_SPEED) return -1;
    time_module_set_speed(&time_state, cmd.speed);
    return time_state.speed_factor == cmd.speed ? 0 : -1;
}

int time_module_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST)
        return time_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(TimeSpeedMsg)) {
        return -1;
    }
    TimeSpeedMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!valid_speed(payload.speed_factor)) return -1;
    time_module_set_speed(&time_state, payload.speed_factor);
    return 0;
}

TimeState* time_module_module_state(void) {
    return &time_state;
}

Module* time_module_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "time", &time_state,
                     time_module_init, time_module_run, time_module_cleanup);
    }
    return &m;
}
