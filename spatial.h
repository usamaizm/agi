#ifndef SPATIAL_H
#define SPATIAL_H

#include "module.h"
#include "port.h"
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

/* Binary MSG_NOTIFY payload for spatial_handle_message. */
typedef struct {
    int32_t x;
    int32_t y;
    int32_t type;
    float confidence; /* finite, 0..1 */
} SpatialLandmarkMsg;

/* Real handler (dummy-handler tranche 1): MSG_NOTIFY with an exact
 * SpatialLandmarkMsg payload logs a landmark. Any other
 * type/size, non-finite or out-of-range confidence, or a full
 * table is rejected with state untouched. */
int spatial_handle_message(const Message* msg);

SpatialState* spatial_module_state(void);
Module* spatial_module(void);

#endif
