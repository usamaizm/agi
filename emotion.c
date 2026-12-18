#include "emotion.h"
#include "knowledge.h"
#include "ai.h"
#include "identity.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

static EmotionState emotion_state = {0};

void emotion_init(void* state) {
    EmotionState* e = (EmotionState*)state;
    
    e->dimensions[EMOTION_CURIOSITY] = 0.5f;
    e->dimensions[EMOTION_REWARD] = 0.5f;
    e->dimensions[EMOTION_ATTENTION] = 0.5f;
    e->dimensions[EMOTION_STRESS] = 0.5f;
    e->dimensions[EMOTION_PLEASURE] = 0.5f;
    
    e->homeostasis_target[EMOTION_CURIOSITY] = 0.6f;
    e->homeostasis_target[EMOTION_REWARD] = 0.5f;
    e->homeostasis_target[EMOTION_ATTENTION] = 0.5f;
    e->homeostasis_target[EMOTION_STRESS] = 0.3f;
    e->homeostasis_target[EMOTION_PLEASURE] = 0.5f;
    
    for (int i = 0; i < 5; i++) {
        e->drive[i] = 0.0f;
    }
    e->last_update = time(NULL);
}

void emotion_run(void* state) {
    EmotionState* e = (EmotionState*)state;
    if (!e) return;

    KnowledgeState* k = knowledge_module_state();
    AIState* ai = ai_module_state();
    IdentityState* id = identity_module_state();

    
    if (id) {
        e->dimensions[EMOTION_ATTENTION] = 0.9f * e->dimensions[EMOTION_ATTENTION] + 0.1f * id->self_awareness;
    }

    
    time_t now = time(NULL);
    float dt = (now - e->last_update) / 10.0f; 
    if (dt < 0) dt = 0;
    e->last_update = now;

    
    for (int i = 0; i < 5; i++) {
        float error = e->homeostasis_target[i] - e->dimensions[i];
        e->drive[i] += error * 0.1f; 
        
        if (e->drive[i] > 1.0f) e->drive[i] = 1.0f;
        if (e->drive[i] < -1.0f) e->drive[i] = -1.0f;
        
        e->dimensions[i] += e->drive[i] * 0.05f * dt;
        
        if (e->dimensions[i] > 1.0f) e->dimensions[i] = 1.0f;
        if (e->dimensions[i] < 0.0f) e->dimensions[i] = 0.0f;
        
        e->drive[i] *= 0.99f;
    }

    
    
    if (k) {
        float knowledge_frac = (float)k->fact_count / (float)MAX_FACTS;
        
        float target_curiosity = 1.0f - knowledge_frac;
        e->dimensions[EMOTION_CURIOSITY] = 0.5f * e->dimensions[EMOTION_CURIOSITY] + 0.5f * target_curiosity;
    }

    

    /* Reward and pleasure remain neutral until explicit task outcomes exist. */
    static float last_error = 0.5f;
    if (ai) {
        float error_change = fabsf(ai->total_error - last_error);
        last_error = ai->total_error;
        e->dimensions[EMOTION_ATTENTION] = 0.7f * e->dimensions[EMOTION_ATTENTION] + 0.3f * error_change;
        if (e->dimensions[EMOTION_ATTENTION] > 1.0f) e->dimensions[EMOTION_ATTENTION] = 1.0f;
    }

    
    if (ai) {
        float uncertainty = ai->total_error / 10.0f; 
        if (uncertainty > 1.0f) uncertainty = 1.0f;
        e->dimensions[EMOTION_STRESS] = 0.8f * e->dimensions[EMOTION_STRESS] + 0.2f * uncertainty;
    }

    

    
    
}

void emotion_cleanup(void* state) {
    (void)state;
}

EmotionState* emotion_module_state(void) {
    return &emotion_state;
}

Module* emotion_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "emotion", &emotion_state, emotion_init, emotion_run, emotion_cleanup);
    }
    return &m;
}

int emotion_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(EmotionObserveMsg)) {
        return -1;
    }
    EmotionObserveMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    /* Reward and pleasure stay neutral until explicit task
     * outcomes exist; they are not observable by message. */
    if (payload.dimension != EMOTION_CURIOSITY &&
        payload.dimension != EMOTION_ATTENTION &&
        payload.dimension != EMOTION_STRESS) {
        return -1;
    }
    if (!isfinite(payload.value) || payload.value < 0.0f ||
        payload.value > 1.0f) {
        return -1;
    }
    emotion_state.dimensions[payload.dimension] = payload.value;
    return 0;
}
