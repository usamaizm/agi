#include "awareness.h"
#include "module.h"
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
    if (!a) return;

    /* No fabricated drift: alertness does not decay or grow by
     * ticking, and focus is not smoothed toward invented values.
     * Focus is exactly the average of the recorded sense readings
     * per modality (0 when none recorded); alertness changes only
     * through recorded experience, which no periodic callback
     * synthesizes. */
    float sum[4] = {0};
    int counts[4] = {0};
    int n = a->sense_count;
    if (n < 0) n = 0;
    if (n > 32) n = 32;
    for (int i = 0; i < n; i++) {
        int modality_index = a->senses[i].modality;
        if (modality_index < 0 || modality_index > 3) continue;
        sum[modality_index] += a->senses[i].value;
        counts[modality_index]++;
    }
    for (int i = 0; i < 4; i++) {
        a->focus[i] = (counts[i] > 0) ? (sum[i] / counts[i]) : 0.0f;
    }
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

int awareness_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(AwarenessSenseMsg)) {
        return -1;
    }
    AwarenessSenseMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.modality < 0 || payload.modality > 3 ||
        !isfinite(payload.value) || payload.value < 0.0f ||
        payload.value > 1.0f) {
        return -1;
    }
    if (aw_state.sense_count < 0 || aw_state.sense_count >= 32) {
        return -1;
    }
    int idx = aw_state.sense_count;
    aw_state.senses[idx].modality = payload.modality;
    aw_state.senses[idx].value = payload.value;
    aw_state.senses[idx].ts = time(NULL);
    aw_state.sense_count++;
    return 0;
}
