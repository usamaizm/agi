#include "switch.h"
#include <string.h>
#include <stdio.h>
#include "context.h"



void switch_init(void* state) {
    SwitchState* ss = (SwitchState*)state;
    *ss = (SwitchState){
        .current_state = 0,
        .previous_state = -1,
        .transition_count = 0,
        .max_states = SWITCH_MAX_STATES
    };
}

void switch_run(void* state) {
    SwitchState* ss = (SwitchState*)state;
    if (!ss) return;
    if (ss->transition_count > 0) {
        context_add_reward(0.1f, 0);
    }
}

void switch_cleanup(void* state) {
    (void)state;
}

void switch_set(SwitchState* ss, int state) {
    if (!ss) return;
    if (state < 0 || state >= ss->max_states) return;
    ss->previous_state = ss->current_state;
    ss->current_state = state;
    ss->transition_count++;
}

int switch_get(SwitchState* ss) {
    return ss ? ss->current_state : -1;
}

int switch_get_previous(SwitchState* ss) {
    return ss ? ss->previous_state : -1;
}

void switch_add_state(SwitchState* ss, int id, const char* name) {
    if (!ss || !name) return;
    if (id < 0 || id >= ss->max_states) return;
    strncpy(ss->state_names[id], name, STATE_NAME_MAX - 1);
    ss->state_names[id][STATE_NAME_MAX - 1] = '\0';
}

int switch_get_name(SwitchState* ss, int state, char* out, int max) {
    if (!ss || !out) return -1;
    if (state < 0 || state >= ss->max_states) return -1;
    if (!ss->state_names[state][0]) return -1;
    strncpy(out, ss->state_names[state], max - 1);
    out[max - 1] = '\0';
    return 0;
}

int switch_transition_count(SwitchState* ss) {
    return ss ? ss->transition_count : -1;
}

static SwitchState switch_state = {0};

SwitchState* switch_module_state(void) {
    return &switch_state;
}

Module* switch_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "switch", &switch_state, switch_init, switch_run, switch_cleanup);
    }
    return &m;
}
