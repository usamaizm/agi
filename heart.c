#include "heart.h"
#include "knowledge.h"
#include "identity.h"
#include "emotion.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static HeartState heart_state = {0};

void heart_init(void* state) {
    HeartState* h = (HeartState*)state;
    h->warmth = 0.5f;
    h->courage = 0.5f;
    h->hope = 0.5f;
    h->love = 0.5f;
    h->peace = 0.5f;
    h->intuition_count = 0;
    h->last_beat = time(NULL);
}

void heart_feel(HeartState* h, const char* intuition, float clarity) {
    if (!h || !intuition) return;
    if (h->intuition_count >= MAX_HEART_INTUITIONS) return;

    strncpy(h->intuitions[h->intuition_count].intuition, intuition, 127);
    h->intuitions[h->intuition_count].intuition[127] = '\0';
    h->intuitions[h->intuition_count].clarity = clarity;
    h->intuitions[h->intuition_count].timestamp = time(NULL);
    h->intuitions[h->intuition_count].felt_meaning = clarity;
    h->intuition_count++;
}

const char* heart_get_intuition(HeartState* h) {
    if (!h || h->intuition_count == 0) return NULL;
    return h->intuitions[h->intuition_count - 1].intuition;
}

void heart_run(void* state) {
    HeartState* h = (HeartState*)state;
    SystemContext* ctx = agi_context();
    if (!h || !ctx) return;

    KnowledgeState* k = knowledge_module_state();
    IdentityState* id = identity_module_state();
    EmotionState* e = emotion_module_state();

    time_t now = time(NULL);

    
    
    if (e) {
        
        h->warmth = 0.7f * h->warmth + 0.3f * e->dimensions[EMOTION_REWARD];

        
        h->hope = 0.8f * h->hope + 0.2f * (1.0f - e->dimensions[EMOTION_STRESS]);

        
        h->love = 0.7f * h->love + 0.3f * e->dimensions[EMOTION_PLEASURE];

        
        h->peace = 0.8f * h->peace + 0.2f * (1.0f - e->dimensions[EMOTION_STRESS]);

        
        h->courage = 0.7f * h->courage + 0.3f * e->dimensions[EMOTION_ATTENTION];
    }

    
    if (id) {
        h->love = 0.9f * h->love + 0.1f * id->self_awareness;
    }

    
    if (k && rand() % 100 < 5) {
        
        if (k->fact_count > 5) {
            int idx = rand() % k->fact_count;
            char intuition[128];
            snprintf(intuition, 128, "feel_%s", k->facts[idx]);
            heart_feel(h, intuition, 0.5f + (rand() % 50) / 100.0f);
        }
    }

    
    if (h->warmth > 1.0f) h->warmth = 1.0f;
    if (h->warmth < 0.0f) h->warmth = 0.0f;
    if (h->courage > 1.0f) h->courage = 1.0f;
    if (h->courage < 0.0f) h->courage = 0.0f;
    if (h->hope > 1.0f) h->hope = 1.0f;
    if (h->hope < 0.0f) h->hope = 0.0f;
    if (h->love > 1.0f) h->love = 1.0f;
    if (h->love < 0.0f) h->love = 0.0f;
    if (h->peace > 1.0f) h->peace = 1.0f;
    if (h->peace < 0.0f) h->peace = 0.0f;

    
    float emotional_intensity = (h->warmth + h->hope + h->love + h->peace) / 4.0f;

    
    
    if (emotional_intensity > 0.7f) {
        emit_action(ctx, 1, emotional_intensity * 0.3f, 0);
    }

    
    if (h->hope > 0.6f) {
        emit_action(ctx, 1, h->hope * 0.2f, 3); 
    }

    
    if (h->courage > 0.7f) {
        emit_action(ctx, 1, h->courage * 0.2f, 12); 
    }

    h->last_beat = now;
}

void heart_cleanup(void* state) {
    HeartState* h = (HeartState*)state;
    if (h) {
        printf("[Heart] Warmth: %.2f, Hope: %.2f, Love: %.2f, Peace: %.2f, Courage: %.2f\n",
               h->warmth, h->hope, h->love, h->peace, h->courage);
    }
}

HeartState* heart_module_state(void) {
    return &heart_state;
}

Module* heart_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "heart", &heart_state, heart_init, heart_run, heart_cleanup);
    }
    return &m;
}