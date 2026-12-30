#ifndef TIME_MODULE_H
#define TIME_MODULE_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

typedef struct {
    time_t current_time;  /* virtual time: base + elapsed * speed */
    time_t start_time;    /* wall time at init */
    time_t anchor_time;   /* wall time at last speed rebase */
    time_t base_time;     /* virtual time at anchor_time */
    int tick_count;       /* run() calls observed */
    float speed_factor;   /* producer-declared, finite, in (0, 1e6] */
} TimeState;

void time_module_init(void* state);
void time_module_run(void* state);
void time_module_cleanup(void* state);

time_t time_module_get_time(TimeState* t);
/* Set the virtual-time speed exactly, rebasing so current_time
 * does not jump. Non-finite, non-positive, or absurd factors are
 * ignored with state untouched instead of being stored and
 * silently never applied. */
void time_module_set_speed(TimeState* t, float factor);

/* Binary MSG_NOTIFY payload for time_module_handle_message. */
typedef struct {
    float speed_factor;   /* finite, in (0, 1e6], as reported */
} TimeSpeedMsg;

/* Real handler (dummy-handler tranche 12): MSG_NOTIFY
 * TimeSpeedMsg sets the virtual-time speed exactly and reports
 * nothing. Unknown types and malformed payloads reject (-1)
 * with state untouched. */
#define TIME_CMD_MAGIC 0x54494D31u
typedef enum { TIME_CMD_SET_SPEED=1, TIME_CMD_TICK=2,
               TIME_CMD_QUERY_SPEED=3 } TimeCmdOp;
typedef struct { uint32_t magic; int32_t op; float speed; } TimeCmdMsg;
/* Tranche 9: MSG_REQUEST set-speed / tick (speed must be 0) /
 * query-speed (0 iff exact match). Remote rejects. */
int time_module_handle_message(const Message* msg);

TimeState* time_module_module_state(void);
Module* time_module_module(void);

#endif
