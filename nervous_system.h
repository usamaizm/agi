#ifndef NERVOUS_SYSTEM_H
#define NERVOUS_SYSTEM_H

#include "module.h"

#define NERVOUS_SYSTEM_MAX_CHANNELS 128

typedef enum {
    NERVOUS_SIGNAL_UNKNOWN = 0,
    NERVOUS_SIGNAL_SENSORY,
    NERVOUS_SIGNAL_INTERNAL,
    NERVOUS_SIGNAL_MOTOR,
    NERVOUS_SIGNAL_FEEDBACK
} NervousSignalType;

typedef struct {
    char source[32];
    char target[32];
    NervousSignalType type;
    float intensity;
    int enabled;
} NervousChannel;

typedef struct {
    NervousChannel channels[NERVOUS_SYSTEM_MAX_CHANNELS];
    int channel_count;
    int sensory_count;
    int motor_count;
    float last_signal_load;
} NervousSystemState;

void nervous_system_init(void* state);
void nervous_system_run(void* state);
void nervous_system_cleanup(void* state);

int nervous_system_add_channel(NervousSystemState* ns, const char* source, const char* target, NervousSignalType type);
int nervous_system_signal(NervousSystemState* ns, const char* source, const char* target, float intensity);
float nervous_system_signal_load(NervousSystemState* ns);

NervousSystemState* nervous_system_module_state(void);
Module* nervous_system_module(void);

#endif
