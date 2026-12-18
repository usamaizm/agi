#include "spatial.h"
#include "memory_safety.h"
#include "module.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static SpatialState spatial_state = {0};

static Module m = {0};

void spatial_run(void* state) {
    SpatialState* s = (SpatialState*)state;
    if (!s) return;

    for (int i = 0; i < s->count; i++) {
        time_t age = time(NULL) - s->landmarks[i].timestamp;
        if (age > 3600) {
            s->landmarks[i].confidence *= 0.99f;
        }
        if (s->landmarks[i].confidence < 0.1f) {
            s->landmarks[i] = s->landmarks[--s->count];
            i--;
        }
    }

}

void spatial_init(void* state) {
    SpatialState* s = (SpatialState*)state;
    if (!s) return;
    memset(s, 0, sizeof(SpatialState));
}

void spatial_log_landmark(int x, int y, int type, float confidence) {
    SpatialState* s = spatial_module_state();
    if (!s) return;
    if (s->count >= 128) return;
    Landmark* L = &s->landmarks[s->count++];
    L->x = x;
    L->y = y;
    L->type = type;
    L->confidence = confidence;
    L->timestamp = time(NULL);
}

bool spatial_find_nearest(int x, int y, int type, int max_dist, int* out_x, int* out_y, float* out_dist) {
    SpatialState* s = spatial_module_state();
    if (!s || s->count == 0) return false;
    int best_x = 0, best_y = 0; float best_d = 1e9f; bool found = false;
    for (int i = 0; i < s->count; i++) {
        Landmark* L = &s->landmarks[i];
        if (type != 0 && L->type != type) continue;
        int dx = L->x - x; int dy = L->y - y; int dist = dx*dx + dy*dy;
        if (dist <= max_dist*max_dist && dist < best_d) {
            best_d = (float)dist; best_x = L->x; best_y = L->y; found = true;
        }
    }
    if (found) {
        if (out_x) *out_x = best_x;
        if (out_y) *out_y = best_y;
        if (out_dist) *out_dist = sqrtf(best_d);
        return true;
    }
    return false;
}

SpatialState* spatial_module_state(void) {
    return &spatial_state;
}

Module* spatial_module(void) {
    static int initialized = 0;
    if (!initialized) {
        module_create(&m, "spatial", &spatial_state, spatial_init, spatial_run, NULL);
        initialized = 1;
    }
    return &m;
}

int spatial_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(SpatialLandmarkMsg)) {
        return -1;
    }
    SpatialLandmarkMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!isfinite(payload.confidence) || payload.confidence < 0.0f ||
        payload.confidence > 1.0f) {
        return -1;
    }
    if (spatial_state.count >= 128) return -1;
    spatial_log_landmark(payload.x, payload.y, payload.type,
                         payload.confidence);
    return 0;
}
