#include "danger.h"
#include <string.h>
#include <time.h>

static DangerState state = {0};

void danger_init(void* st) {
    DangerState* d = (DangerState*)st;
    memset(d, 0, sizeof(DangerState));
    d->current_danger_level = 0;
    d->overall_threat = 0.0f;
    d->last_assessment = time(NULL);
}

void danger_run(void* st) {
    DangerState* d = (DangerState*)st;
    d->overall_threat *= 0.95f;
    if (d->overall_threat < 0.01f) d->overall_threat = 0.0f;
    if (time(NULL) - d->last_assessment > 10) {
        for (int i = 0; i < d->signal_count; i++) {
            if (d->signals[i].times_detected > 3) {
                d->signals[i].probability += 0.05f;
                if (d->signals[i].probability > 1.0f) d->signals[i].probability = 1.0f;
            }
        }
        d->last_assessment = time(NULL);
    }
}

void danger_cleanup(void* st) {
    (void)st;
}

int danger_register_signal(DangerState* d, const char* signal, int severity) {
    if (!d || !signal || d->signal_count >= MAX_DANGER_SIGNALS) return -1;
    strncpy(d->signals[d->signal_count].signal, signal, MAX_SIGNAL_LEN - 1);
    d->signals[d->signal_count].signal[MAX_SIGNAL_LEN - 1] = '\0';
    d->signals[d->signal_count].severity = severity;
    d->signals[d->signal_count].probability = 0.3f;
    d->signals[d->signal_count].last_detected = 0;
    d->signals[d->signal_count].times_detected = 0;
    d->signal_count++;
    return 0;
}

int danger_assess(DangerState* d, const char* input) {
    if (!d || !input) return 0;
    int max_severity = 0;
    for (int i = 0; i < d->signal_count; i++) {
        if (strstr(input, d->signals[i].signal)) {
            d->signals[i].times_detected++;
            d->signals[i].last_detected = time(NULL);
            d->overall_threat += d->signals[i].severity * d->signals[i].probability * 0.1f;
            if (d->overall_threat > 1.0f) d->overall_threat = 1.0f;
            if (d->signals[i].severity > max_severity) max_severity = d->signals[i].severity;
        }
    }
    d->current_danger_level = max_severity;
    return max_severity;
}

int danger_get_level(DangerState* d) {
    return d ? d->current_danger_level : 0;
}

float danger_get_threat(DangerState* d) {
    return d ? d->overall_threat : 0.0f;
}

DangerState* danger_module_state(void) {
    return &state;
}

Module* danger_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "danger", &state, danger_init, danger_run, danger_cleanup);
    }
    return &m;
}
