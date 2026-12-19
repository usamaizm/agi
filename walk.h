#ifndef WALK_H
#define WALK_H

#include "module.h"
#include "port.h"
#include <stdint.h>

typedef struct {
    float speed;
    float direction;
    float distance_walked;
    float stamina;
    int is_walking;
} WalkState;

void walk_init(void* state);
void walk_run(void* state);
void walk_cleanup(void* state);

void walk_set_direction(WalkState* w, float dir);
float walk_get_speed(WalkState* w);
void walk_stop(WalkState* w);

/* Binary MSG_NOTIFY payload for walk_handle_message. */
typedef struct {
    float speed;           /* finite, >= 0 */
    float direction;       /* finite, 0 <= direction < 360 */
    float distance_walked; /* finite, >= 0 */
    float stamina;         /* finite, 0..100 */
    int32_t is_walking;    /* 0 or 1; 0 requires speed == 0 */
} WalkReportMsg;

/* Real handler (dummy-handler tranche 6): MSG_NOTIFY with an exact
 * WalkReportMsg records the producer-reported walk state exactly.
 * No locomotion is claimed and walk_run no longer fabricates
 * distance/stamina/speed drift from ticking. Any other type/size
 * or out-of-range field is rejected (-1) with state untouched. */
int walk_handle_message(const Message* msg);

WalkState* walk_module_state(void);
Module* walk_module(void);

#endif
