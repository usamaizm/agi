#include "heart.h"
#include "identity.h"
#include "emotion.h"
#include <math.h>
#include <stdio.h>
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

    size_t len = strnlen(intuition, 127);
    memcpy(h->intuitions[h->intuition_count].intuition, intuition, len);
    h->intuitions[h->intuition_count].intuition[len] = '\0';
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
    if (!h) return;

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

/* Text field contract for binary payloads: nonempty,
 * NUL-terminated within the field, zero-padded past the NUL. */
static int heart_text_field(const char* field, size_t size) {
    const char* nul = memchr(field, '\0', size);
    if (!nul || nul == field) return 0;
    for (const char* p = nul + 1; p < field + size; p++) {
        if (*p != '\0') return 0;
    }
    return 1;
}

int heart_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(HeartIntuitionMsg)) {
        return -1;
    }
    HeartIntuitionMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!heart_text_field(payload.intuition,
                          sizeof(payload.intuition)) ||
        !isfinite(payload.clarity) || payload.clarity < 0.0f ||
        payload.clarity > 1.0f) {
        return -1;
    }
    /* heart_feel silently drops when full; reject explicitly. */
    if (heart_state.intuition_count >= MAX_HEART_INTUITIONS) return -1;
    heart_feel(&heart_state, payload.intuition, payload.clarity);
    return 0;
}
