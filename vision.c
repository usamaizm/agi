#include "vision.h"
#include <stdio.h>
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
    snprintf(vision->objects[vision->object_count],
             sizeof(vision->objects[0]), "%.*s",
             (int)sizeof(vision->objects[0]) - 1, object);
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

/* Shared text-payload contract (episodic_memory pattern): nonempty,
 * NUL-terminated, no interior NUL, bounded by the destination. */
static int vision_text_payload(const Message* msg, size_t max) {
    return msg && msg->size >= 2 && msg->size <= max &&
           msg->data[msg->size - 1] == '\0' &&
           memchr(msg->data, '\0', msg->size) == msg->data + msg->size - 1;
}

int vision_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        !vision_text_payload(msg, sizeof(vision_state.objects[0]))) {
        return -1;
    }
    if (vision_state.object_count >= MAX_OBJECTS) return -1;
    vision_detect(&vision_state, msg->data);
    return 0;
}
