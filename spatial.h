#ifndef SPATIAL_H
#define SPATIAL_H

#include "module.h"
#include <stdbool.h>
#include <time.h>

typedef struct {
    int x;
    int y;
    int type;
    float confidence;
    time_t timestamp;
} Landmark;

typedef struct {
    Landmark landmarks[128];
    int count;
} SpatialState;

void spatial_init(void* state);
void spatial_run(void* state);
void spatial_log_landmark(int x, int y, int type, float confidence);
bool spatial_find_nearest(int x, int y, int type, int max_dist, int* out_x, int* out_y, float* out_dist);

SpatialState* spatial_module_state(void);
Module* spatial_module(void);

#endif
