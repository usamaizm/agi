#ifndef VISION_H
#define VISION_H

#include "module.h"

#define VISION_ERR_UNSUPPORTED (-2) /* No camera/frame source is configured. */
#define MAX_OBJECTS 32
#define MAX_COLORS 8

typedef struct {
    char objects[MAX_OBJECTS][64];
    int object_count;
    int brightness;
    int detected_colors[MAX_COLORS];
    int color_count;
    int motion_detected;
    int frame_delta;
} VisionState;

void vision_init(void* state);
void vision_run(void* state);
void vision_cleanup(void* state);

void vision_detect(VisionState* vision, const char* object);
int vision_count(VisionState* vision);

void vision_detect_color(VisionState* vision, int rgb);
/* Returns VISION_ERR_UNSUPPORTED until a camera/frame adapter is supplied. */
int vision_get_brightness(VisionState* vision);
int vision_detect_motion(VisionState* vision);

VisionState* vision_module_state(void);
Module* vision_module(void);

#endif
