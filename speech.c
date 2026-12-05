#include "speech.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

void speech_init(void* state) {
    SpeechState* s = (SpeechState*)state;
    s->output[0] = '\0';
    s->pitch = 1.0f;
    s->rate = 1.0f;
}

void speech_run(void* state) {
    SpeechState* s = (SpeechState*)state;
    SystemContext* ctx = agi_context();
    if (!ctx || !s) return;

    if ((rand() % 100) < 4) {
        emit_action(ctx, 1, 0.1f, 9);
    }
    (void)s;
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

void speech_say_text(const char* text) {
    if (!text) return;
    speech_say(&state, text);
    
    printf("[Speech] %s\n", text);
}

Module* speech_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "speech", &state, speech_init, speech_run, speech_cleanup);
    }
    return &m;
}
