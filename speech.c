#include "speech.h"
#include <stdio.h>
#include <string.h>

void speech_init(void* state) {
    SpeechState* s = (SpeechState*)state;
    if (!s) return;
    memset(s, 0, sizeof(*s));
    s->pitch = 1.0f;
    s->rate = 1.0f;
}

void speech_run(void* state) {
    /* No audio synthesis or output device backend is implemented. */
    (void)state;
}

void speech_cleanup(void* state) {
    (void)state;
}

void speech_say(SpeechState* s, const char* text) {
    if (!s || !text) return;
    strncpy(s->output, text, SPEECH_BUFFER_SIZE - 1);
    s->output[SPEECH_BUFFER_SIZE - 1] = '\0';
}

static SpeechState state = {0};

SpeechState* speech_module_state(void) {
    return &state;
}

/* This is explicitly text output, not synthesized speech. */
void speech_say_text(const char* text) {
    if (!text) return;
    speech_say(&state, text);
    printf("[Speech text only] %s\n", text);
}

Module* speech_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "speech", &state, speech_init, speech_run, speech_cleanup);
    }
    return &m;
}
