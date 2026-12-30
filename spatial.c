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

static int spatial_coord_ok(int32_t v) {
    return v >= -10000 && v <= 10000;
}

static int spatial_handle_command(const Message* msg) {
    if (msg->is_remote || msg->size != sizeof(SpatialCmdMsg))
        return -1;
    SpatialCmdMsg cmd;
    memcpy(&cmd, msg->data, sizeof(cmd));
    if (cmd.magic != SPATIAL_CMD_MAGIC) return -1;
    if (cmd.op == SPATIAL_CMD_DECAY) {
        if (cmd.x != 0 || cmd.y != 0 || cmd.type != 0 ||
            cmd.max_dist != 0 || cmd.confidence != 0.0f) return -1;
        if (spatial_state.count < 0 || spatial_state.count > 128)
            return -1;
        spatial_run(&spatial_state);
        return 0;
    }
    if (!spatial_coord_ok(cmd.x) || !spatial_coord_ok(cmd.y))
        return -1;
    if (cmd.op == SPATIAL_CMD_LOG) {
        if (cmd.max_dist != 0 || !isfinite(cmd.confidence) ||
            cmd.confidence < 0.0f || cmd.confidence > 1.0f ||
            spatial_state.count < 0 || spatial_state.count >= 128)
            return -1;
        int before = spatial_state.count;
        spatial_log_landmark(cmd.x, cmd.y, cmd.type, cmd.confidence);
        return spatial_state.count == before + 1 ? 0 : -1;
    }
    if (cmd.op != SPATIAL_CMD_QUERY_NEAREST ||
        cmd.confidence != 0.0f || cmd.max_dist < 0 ||
        cmd.max_dist > 20000) return -1;
    int out_x = 0, out_y = 0;
    float out_dist = 0.0f;
    return spatial_find_nearest(cmd.x, cmd.y, cmd.type,
                                cmd.max_dist, &out_x, &out_y,
                                &out_dist) ? 0 : -1;
}

int spatial_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST)
        return spatial_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(SpatialLandmarkMsg)) {
        return -1;
    }
    SpatialLandmarkMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!spatial_coord_ok(payload.x) ||
        !spatial_coord_ok(payload.y) ||
        !isfinite(payload.confidence) || payload.confidence < 0.0f ||
        payload.confidence > 1.0f) {
        return -1;
    }
    if (spatial_state.count >= 128) return -1;
    spatial_log_landmark(payload.x, payload.y, payload.type,
                         payload.confidence);
    return 0;
}
