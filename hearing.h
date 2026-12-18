#ifndef HEARING_H
#define HEARING_H

#include "module.h"
#include "port.h"

#define HEARING_ERR_UNSUPPORTED (-2) /* No microphone/audio source is configured. */
#define MAX_SOUNDS 16
#define MAX_FREQUENCIES 8

typedef struct {
    char sounds[MAX_SOUNDS][64];
    int sound_count;
    float volume;
    float frequencies[MAX_FREQUENCIES];
    int frequency_count;
    float noise_level;
    int speech_detected;
} HearingState;

void hearing_init(void* state);
void hearing_run(void* state);
void hearing_cleanup(void* state);

void hearing_detect(HearingState* h, const char* sound);
int hearing_count(HearingState* h);

void hearing_detect_frequency(HearingState* h, float freq);
/* Returns -1.0f when no audio source has supplied a measurement. */
float hearing_get_volume(HearingState* h);
/* Returns HEARING_ERR_UNSUPPORTED when no audio measurement is available. */
int hearing_detect_speech(HearingState* h);

/* Real handler (dummy-handler tranche 1): MSG_NOTIFY with a
 * NUL-terminated sound label records a detection. No microphone is
 * claimed. Any other type/payload, or a full table, is rejected. */
int hearing_handle_message(const Message* msg);

HearingState* hearing_module_state(void);
Module* hearing_module(void);

#endif
