#include "emotions.h"
#include <string.h>
#include <time.h>

void emotions_init(void* state) {
    EmotionsState* e = (EmotionsState*)state;
    e->emotion_count = 0;
    e->mood = 0.5f;
    e->affect_balance = 0.0f;
    e->last_emotion_change = time(NULL);
    
    e->emotions[EMOTION_JOY].type = EMOTION_JOY;
    strncpy(e->emotions[EMOTION_JOY].name, "Joy", 15);
    e->emotions[EMOTION_JOY].name[15] = '\0';
    e->emotions[EMOTION_JOY].intensity = 0.3f;
    e->emotions[EMOTION_JOY].valence = 1.0f;
    e->emotions[EMOTION_JOY].arousal = 0.5f;
    e->emotion_count++;
    
    e->emotions[EMOTION_TRUST].type = EMOTION_TRUST;
    strncpy(e->emotions[EMOTION_TRUST].name, "Trust", 15);
    e->emotions[EMOTION_TRUST].name[15] = '\0';
    e->emotions[EMOTION_TRUST].intensity = 0.5f;
    e->emotions[EMOTION_TRUST].valence = 0.5f;
    e->emotions[EMOTION_TRUST].arousal = 0.2f;
    e->emotion_count++;
    
    e->emotions[EMOTION_FEAR].type = EMOTION_FEAR;
    strncpy(e->emotions[EMOTION_FEAR].name, "Fear", 15);
    e->emotions[EMOTION_FEAR].name[15] = '\0';
    e->emotions[EMOTION_FEAR].intensity = 0.1f;
    e->emotions[EMOTION_FEAR].valence = -0.5f;
    e->emotions[EMOTION_FEAR].arousal = 0.8f;
    e->emotion_count++;
    
    e->emotions[EMOTION_SURPRISE].type = EMOTION_SURPRISE;
    strncpy(e->emotions[EMOTION_SURPRISE].name, "Surprise", 15);
    e->emotions[EMOTION_SURPRISE].name[15] = '\0';
    e->emotions[EMOTION_SURPRISE].intensity = 0.2f;
    e->emotions[EMOTION_SURPRISE].valence = 0.0f;
    e->emotions[EMOTION_SURPRISE].arousal = 0.7f;
    e->emotion_count++;
    
    e->emotions[EMOTION_SADNESS].type = EMOTION_SADNESS;
    strncpy(e->emotions[EMOTION_SADNESS].name, "Sadness", 15);
    e->emotions[EMOTION_SADNESS].name[15] = '\0';
    e->emotions[EMOTION_SADNESS].intensity = 0.1f;
    e->emotions[EMOTION_SADNESS].valence = -0.8f;
    e->emotions[EMOTION_SADNESS].arousal = -0.2f;
    e->emotion_count++;
    
    e->emotions[EMOTION_ANTICIPATION].type = EMOTION_ANTICIPATION;
    strncpy(e->emotions[EMOTION_ANTICIPATION].name, "Hope", 15);
    e->emotions[EMOTION_ANTICIPATION].name[15] = '\0';
    e->emotions[EMOTION_ANTICIPATION].intensity = 0.4f;
    e->emotions[EMOTION_ANTICIPATION].valence = 0.6f;
    e->emotions[EMOTION_ANTICIPATION].arousal = 0.4f;
    e->emotion_count++;
}

void emotions_run(void* state) {
    EmotionsState* e = (EmotionsState*)state;
    
    emotions_decay(e, 0.998f);
    
    float total_valence = 0.0f;
    float total_arousal = 0.0f;
    for (int i = 0; i < e->emotion_count; i++) {
        total_valence += e->emotions[i].valence * e->emotions[i].intensity;
        total_arousal += e->emotions[i].arousal * e->emotions[i].intensity;
    }
    
    e->mood = 0.5f + total_valence * 0.25f;
    if (e->mood > 1.0f) e->mood = 1.0f;
    if (e->mood < 0.0f) e->mood = 0.0f;
    
    e->affect_balance = total_valence;
}

void emotions_cleanup(void* state) {
    (void)state;
}

void emotions_feel(EmotionsState* e, EmotionType type, float intensity) {
    if (!e || type < 0 || type >= MAX_EMOTIONS) return;
    
    e->emotions[type].intensity = intensity;
    e->last_emotion_change = time(NULL);
}

float emotions_get_intensity(EmotionsState* e, EmotionType type) {
    if (!e || type < 0 || type >= MAX_EMOTIONS) return 0.0f;
    return e->emotions[type].intensity;
}

const char* emotions_dominant(EmotionsState* e) {
    if (!e) return NULL;
    
    float max_int = 0.0f;
    int best = 0;
    for (int i = 0; i < e->emotion_count; i++) {
        if (e->emotions[i].intensity > max_int) {
            max_int = e->emotions[i].intensity;
            best = i;
        }
    }
    return e->emotions[best].name;
}

void emotions_decay(EmotionsState* e, float rate) {
    if (!e) return;
    for (int i = 0; i < e->emotion_count; i++) {
        e->emotions[i].intensity *= rate;
    }
}

static EmotionsState state = {0};

EmotionsState* emotions_module_state(void) {
    return &state;
}

Module* emotions_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "emotions", &state, emotions_init, emotions_run, emotions_cleanup);
    }
    return &m;
}