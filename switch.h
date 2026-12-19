#ifndef SWITCH_H
#define SWITCH_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define SWITCH_MAX_STATES 16
#define STATE_NAME_MAX 32

typedef struct {
    int current_state;
    int previous_state;
    int transition_count;
    int max_states;
    char state_names[SWITCH_MAX_STATES][STATE_NAME_MAX];
} SwitchState;

void switch_init(void* state);
void switch_run(void* state);
void switch_cleanup(void* state);

/* Transitions exactly: an out-of-range state and setting
 * the current state again are no-ops (a non-transition is
 * never counted). Requires switch_init first. */
void switch_set(SwitchState* ss, int state);
int switch_get(SwitchState* ss);
int switch_get_previous(SwitchState* ss);
/* Names a state exactly: an empty or over-long name (never
 * truncated into a collision) and a name already bound to
 * another state are no-ops. */
void switch_add_state(SwitchState* ss, int id, const char* name);
/* Writes the state's name only when it fits out whole; a
 * too-small buffer is left untouched. */
int switch_get_name(SwitchState* ss, int state, char* out, int max);
int switch_transition_count(SwitchState* ss);

/* Binary MSG_NOTIFY payload for switch_handle_message: one
 * producer-reported switch descriptor plus the name bound
 * to state_id, recorded exactly; nothing transitions by
 * message. */
typedef struct {
    char name[STATE_NAME_MAX]; /* nonempty, zero-padded */
    int32_t state_id;          /* 0..SWITCH_MAX_STATES-1 */
    int32_t current_state;     /* 0..SWITCH_MAX_STATES-1 */
    int32_t previous_state;    /* -1 or 0..SWITCH_MAX_STATES-1 */
    int32_t transition_count;  /* >= 0, as reported */
} SwitchReportMsg;

/* Real handler (dummy-handler tranche 26): MSG_NOTIFY
 * SwitchReportMsg records the producer-reported descriptor
 * exactly; a name bound to another state rejects.
 * Unknown types and malformed payloads reject (-1) with
 * state untouched. */
int switch_handle_message(const Message* msg);

SwitchState* switch_module_state(void);
Module* switch_module(void);

#endif
