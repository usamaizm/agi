#include "vision.h"
#include <string.h>

void vision_init(void* state) {
    VisionState* v = (VisionState*)state;
    if (!v) return;
    memset(v, 0, sizeof(*v));
    v->brightness = VISION_ERR_UNSUPPORTED;
}

void vision_run(void* state) {
    /* No camera/frame acquisition backend is implemented. */
    (void)state;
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
    return vision ? vision->brightness : VISION_ERR_UNSUPPORTED;
}

int vision_detect_motion(VisionState* vision) {
    if (!vision) return VISION_ERR_UNSUPPORTED;
    return VISION_ERR_UNSUPPORTED;
}

static VisionState vision_state = {0};

VisionState* vision_module_state(void) {
    return &vision_state;
}

Module* vision_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "vision", &vision_state, vision_init, vision_run, vision_cleanup);
    }
    return &m;
}
