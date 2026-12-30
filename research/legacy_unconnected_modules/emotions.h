#ifndef EMOTIONS_H
#define EMOTIONS_H

#include "module.h"
#include <time.h>

#define MAX_EMOTIONS 16

typedef enum {
    EMOTION_JOY,
    EMOTION_SADNESS,
    EMOTION_ANGER,
    EMOTION_FEAR,
    EMOTION_DISGUST,
    EMOTION_TRUST,
    EMOTION_ANTICIPATION,
    EMOTION_SURPRISE
} EmotionType;

typedef struct {
    EmotionType type;
    char name[16];
    float intensity;
    float valence;
    float arousal;
} Emotion;

typedef struct {
    Emotion emotions[MAX_EMOTIONS];
    int emotion_count;
    float mood;
    float affect_balance;
    time_t last_emotion_change;
} EmotionsState;

void emotions_init(void* state);
void emotions_run(void* state);
void emotions_cleanup(void* state);

void emotions_feel(EmotionsState* e, EmotionType type, float intensity);
float emotions_get_intensity(EmotionsState* e, EmotionType type);
const char* emotions_dominant(EmotionsState* e);
void emotions_decay(EmotionsState* e, float rate);

EmotionsState* emotions_module_state(void);
Module* emotions_module(void);

#endif
