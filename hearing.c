#include "hearing.h"
#include <string.h>

void hearing_init(void* state) {
    HearingState* h = (HearingState*)state;
    if (!h) return;
    memset(h, 0, sizeof(*h));
    h->volume = -1.0f;
}

void hearing_run(void* state) {
    /* No microphone/audio acquisition backend is implemented. */
    (void)state;
}

void hearing_cleanup(void* state) {
    (void)state;
}

void hearing_detect(HearingState* h, const char* sound) {
    if (!h || !sound || h->sound_count >= MAX_SOUNDS) return;
    strncpy(h->sounds[h->sound_count], sound, 63);
    h->sounds[h->sound_count][63] = '\0';
    h->sound_count++;
}

int hearing_count(HearingState* h) {
    return h ? h->sound_count : 0;
}

void hearing_detect_frequency(HearingState* h, float freq) {
    if (!h || h->frequency_count >= MAX_FREQUENCIES) return;
    h->frequencies[h->frequency_count++] = freq;
}

float hearing_get_volume(HearingState* h) {
    return h ? h->volume : -1.0f;
}

int hearing_detect_speech(HearingState* h) {
    if (!h || h->volume < 0.0f) return HEARING_ERR_UNSUPPORTED;
    h->speech_detected = (h->volume > 0.3f) ? 1 : 0;
    return h->speech_detected;
}

static HearingState state = {0};

HearingState* hearing_module_state(void) {
    return &state;
}

Module* hearing_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "hearing", &state, hearing_init, hearing_run, hearing_cleanup);
    }
    return &m;
}
