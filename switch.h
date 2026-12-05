#ifndef SWITCH_H
#define SWITCH_H

#include "module.h"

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

void switch_set(SwitchState* ss, int state);
int switch_get(SwitchState* ss);
int switch_get_previous(SwitchState* ss);
void switch_add_state(SwitchState* ss, int id, const char* name);
int switch_get_name(SwitchState* ss, int state, char* out, int max);
int switch_transition_count(SwitchState* ss);

SwitchState* switch_module_state(void);
Module* switch_module(void);

#endif
