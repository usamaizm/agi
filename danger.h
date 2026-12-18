#ifndef DANGER_H
#define DANGER_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_DANGER_SIGNALS 32
#define MAX_SIGNAL_LEN 64
#define MAX_DANGER_LEVEL 10

typedef struct {
    char signal[MAX_SIGNAL_LEN];
    int severity;
    float probability;
    time_t last_detected;
    int times_detected;
} DangerSignal;

typedef struct {
    DangerSignal signals[MAX_DANGER_SIGNALS];
    int signal_count;
    int current_danger_level;
    float overall_threat;
    time_t last_assessment;
} DangerState;

void danger_init(void* state);
void danger_run(void* state);
void danger_cleanup(void* state);

int danger_register_signal(DangerState* d, const char* signal, int severity);
int danger_assess(DangerState* d, const char* input);
int danger_get_level(DangerState* d);
float danger_get_threat(DangerState* d);

/* Binary MSG_NOTIFY payload for danger_handle_message. Text
 * field is NUL-terminated and zero-padded. */
typedef struct {
    char signal[MAX_SIGNAL_LEN];
    int32_t severity; /* 0..MAX_DANGER_LEVEL */
} DangerSignalMsg;

/* Real handler (dummy-handler tranche 4): MSG_NOTIFY with an exact
 * DangerSignalMsg registers a producer-reported danger signal.
 * Threat level and signal probabilities are not moved by message
 * or by danger_run. Any other type/size, malformed text field,
 * out-of-range severity, duplicate signal, or a full table is
 * rejected (-1) with state untouched. */
int danger_handle_message(const Message* msg);

DangerState* danger_module_state(void);
Module* danger_module(void);

#endif
