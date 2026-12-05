#include "vision.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

void vision_init(void* state) {
    VisionState* v = (VisionState*)state;
    v->object_count = 0;
    v->brightness = 128;
    v->color_count = 0;
    v->motion_detected = 0;
    v->frame_delta = 0;
}

void vision_run(void* state) {
    VisionState* v = (VisionState*)state;
    SystemContext* ctx = agi_context();
    if (!ctx) return;

    v->brightness = 100 + (rand() % 100);

    if ((rand() % 100) < 8) {
        emit_action(ctx, 1, 0.2f, 7);
    }
}

void vision_cleanup(void* state) {
    (void)state;
}

void vision_detect(VisionState* vision, const char* object) {
    if (!vision || !object || vision->object_count >= MAX_OBJECTS) return;
    strncpy(vision->objects[vision->object_count], object, 63);
    vision->objects[vision->object_count][63] = '\0';
    vision->object_count++;
}

int vision_count(VisionState* vision) {
    return vision ? vision->object_count : 0;
}

void vision_detect_color(VisionState* vision, int rgb) {
    if (!vision || vision->color_count >= MAX_COLORS) return;
    vision->detected_colors[vision->color_count++] = rgb;
}

int vision_get_brightness(VisionState* vision) {
    return vision ? vision->brightness : 0;
}

int vision_detect_motion(VisionState* vision) {
    if (!vision) return 0;
    vision->frame_delta = (rand() % 100) - 50;
    vision->motion_detected = vision->frame_delta > 20 ? 1 : 0;
    return vision->motion_detected;
}

static VisionState state = {0};

VisionState* vision_module_state(void) {
    return &state;
}

Module* vision_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "vision", &state, vision_init, vision_run, vision_cleanup);
    }
    return &m;
}
