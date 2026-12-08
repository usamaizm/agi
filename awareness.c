#include "awareness.h"
#include "module.h"
#include "context.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <time.h>

static AwarenessState aw_state = {0};
static Module m = {0};

void awareness_init(void* state) {
    AwarenessState* a = (AwarenessState*)state;
    if (!a) return;
    memset(a, 0, sizeof(AwarenessState));
    a->alertness = 0.1f;
}

void awareness_run(void* state) {
    AwarenessState* a = (AwarenessState*)state;
    SystemContext* ctx = agi_context();
    if (!a || !ctx) return;

    
    a->alertness *= 0.95f;

    
    float sum[4] = {0};
    int counts[4] = {0};
    for (int i = 0; i < a->sense_count; i++) {
        int modality_index = a->senses[i].modality;
        if (modality_index < 0 || modality_index > 3) continue;
        sum[modality_index] += a->senses[i].value;
        counts[modality_index]++;
    }
    for (int i = 0; i < 4; i++) {
        float avg = (counts[i] > 0) ? (sum[i] / counts[i]) : 0.0f;
        a->focus[i] = a->focus[i] * 0.9f + avg * 0.1f;
        if (a->focus[i] > 1.0f) a->focus[i] = 1.0f;
        if (a->focus[i] < 0.0f) a->focus[i] = 0.0f;
    }

    
    float max_focus = 0.0f;
    for (int i = 0; i < 4; i++) if (a->focus[i] > max_focus) max_focus = a->focus[i];
    a->alertness = fminf(1.0f, a->alertness + max_focus * 0.2f - 0.05f);

    
    
    emit_action(ctx, 1, a->alertness * 0.4f, 50);
}

void awareness_cleanup(void* state) {
    AwarenessState* a = (AwarenessState*)state;
    if (a) {
        printf("[Awareness] alert=%.2f, focus=[%.2f %.2f %.2f %.2f], senses=%d\n",
               a->alertness, a->focus[0], a->focus[1], a->focus[2], a->focus[3], a->sense_count);
    }
}

void awareness_feed_sense(int modality, float value) {
    if (modality < 0) return;
    if (modality > 3) modality = 3;
    if (aw_state.sense_count >= (int)(sizeof(aw_state.senses)/sizeof(aw_state.senses[0]))) {
        
        
        memmove(aw_state.senses, aw_state.senses + 1, sizeof(aw_state.senses[0]) * (aw_state.sense_count - 1));
        aw_state.sense_count = (aw_state.sense_count - 1 > 0) ? aw_state.sense_count - 1 : 0;
    }
    int idx = aw_state.sense_count < 32 ? aw_state.sense_count : 31;
    aw_state.senses[idx].modality = modality;
    aw_state.senses[idx].value = value;
    aw_state.senses[idx].ts = time(NULL);
    aw_state.sense_count = aw_state.sense_count < 32 ? aw_state.sense_count + 1 : 32;
}

float awareness_get_alertness(AwarenessState* a) {
    if (!a) return 0.0f;
    return a->alertness;
}

AwarenessState* awareness_module_state(void) {
    return &aw_state;
}

Module* awareness_module(void) {
    static int initialized = 0;
    if (!initialized) {
        module_create(&m, "awareness", &aw_state, awareness_init, awareness_run, awareness_cleanup);
        initialized = 1;
    }
    return &m;
}
