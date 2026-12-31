#ifndef SPEECH_H
#define SPEECH_H

#include "module.h"
#include "port.h"

#define SPEECH_BUFFER_SIZE 512
#define MAX_VOICES 4

typedef struct {
    char output[SPEECH_BUFFER_SIZE];
    float pitch;
    float rate;
    float volume;
    int voice_index;
    int speaking;
} SpeechState;

void speech_init(void* state);
void speech_run(void* state);
void speech_cleanup(void* state);

/* Stores text for a caller; no audio synthesis or device output is provided. */
void speech_say(SpeechState* s, const char* text);
void speech_set_pitch(SpeechState* s, float pitch);
void speech_set_rate(SpeechState* s, float rate);
void speech_set_volume(SpeechState* s, float volume);
int speech_is_speaking(SpeechState* s);


void speech_say_text(const char* text);

/* Real handler (dummy-handler tranche 1): MSG_REQUEST with
 * NUL-terminated text stores it as pending speech output via
 * speech_say and acknowledged with a SpeechCommandReplyMsg
 * MSG_RESPONSE echoing the request's correlation id. Storage
 * only — no synthesis, no device output, and speaking stays 0
 * in state and reply alike. Any other type/payload is rejected
 * with no reply. */
typedef struct { int result; int stored_bytes; int speaking; } SpeechCommandReplyMsg;
int speech_handle_message(const Message* msg);

SpeechState* speech_module_state(void);
Module* speech_module(void);

#endif
