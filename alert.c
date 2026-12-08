#include "alert.h"
#include <time.h>

void alert_init(void* state) {
    AlertState* a = (AlertState*)state;
    a->level = 0.8f;
    a->arousal = 0.7f;
    a->readiness = 0.6f;
    a->vigilance = 0.5f;
    a->last_alert_time = time(NULL);
    a->is_awake = 1;
}

void alert_run(void* state) {
    AlertState* a = (AlertState*)state;
    
    if (!a->is_awake) {
        a->level *= 0.95f;
        return;
    }
    
    time_t idle = time(NULL) - a->last_alert_time;
    
    if (idle > 10) {
        a->level *= 0.98f;
        a->vigilance *= 0.99f;
    }
    
    if (idle > 60) {
        a->level *= 0.95f;
    }
    
    if (a->level < 0.3f && a->is_awake) {
        a->level += 0.01f;
    }
}

void alert_cleanup(void* state) {
    (void)state;
}

void alert_wake(AlertState* a) {
    if (!a) return;
    a->is_awake = 1;
    a->level = 0.9f;
    a->arousal = 0.8f;
    a->readiness = 0.7f;
    a->last_alert_time = time(NULL);
}

void alert_sleep(AlertState* a) {
    if (!a) return;
    a->is_awake = 0;
    a->level *= 0.5f;
}

void alert_stimulate(AlertState* a, float intensity) {
    if (!a) return;
    a->level += intensity * 0.2f;
    if (a->level > 1.0f) a->level = 1.0f;
    a->arousal += intensity * 0.1f;
    if (a->arousal > 1.0f) a->arousal = 1.0f;
    a->vigilance += intensity * 0.15f;
    if (a->vigilance > 1.0f) a->vigilance = 1.0f;
    a->last_alert_time = time(NULL);
}

float alert_get_level(AlertState* a) {
    return a ? a->level : 0.0f;
}

static AlertState alert_state = {0};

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