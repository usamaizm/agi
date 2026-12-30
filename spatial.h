#ifndef SPATIAL_H
#define SPATIAL_H

#include "module.h"
#include "port.h"
#include <stdint.h>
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
#define SPATIAL_CMD_MAGIC 0x53504131u
typedef enum { SPATIAL_CMD_LOG=1, SPATIAL_CMD_QUERY_NEAREST=2,
               SPATIAL_CMD_DECAY=3 } SpatialCmdOp;
typedef struct { uint32_t magic; int32_t op; int32_t x; int32_t y;
                 int32_t type; int32_t max_dist;
                 float confidence; } SpatialCmdMsg;
/* Tranche 9: MSG_REQUEST log-landmark / query-nearest (0 iff
 * found within max_dist; abstains -1 when none) / decay-run
 * (fields zero). Coordinates bounded to +-10000 and max_dist
 * to 20000 so distance math cannot overflow. Remote rejects. */
int spatial_handle_message(const Message* msg);

SpatialState* spatial_module_state(void);
Module* spatial_module(void);

#endif
