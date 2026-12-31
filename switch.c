#include "switch.h"
#include "memory_safety.h"
#include <limits.h>
#include <string.h>

static SwitchState switch_state = {0};

static int switch_padded_field(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int switch_ready(const SwitchState* ss) {
    return ss->max_states > 0 &&
           ss->max_states <= SWITCH_MAX_STATES;
}

void switch_init(void* state) {
    SwitchState* ss = (SwitchState*)state;
    if (!ss) return;
    memset(ss, 0, sizeof(SwitchState));
    ss->current_state = 0;
    ss->previous_state = -1;
    ss->transition_count = 0;
    ss->max_states = SWITCH_MAX_STATES;
}

void switch_run(void* state) {
    /* Ticking transitions nothing. */
    (void)state;
}

void switch_cleanup(void* state) {
    if (state) memset(state, 0, sizeof(SwitchState));
}

void switch_set(SwitchState* ss, int state) {
    if (!ss || !switch_ready(ss) || state < 0 ||
        state >= ss->max_states || state == ss->current_state) {
        return;
    }
    ss->previous_state = ss->current_state;
    ss->current_state = state;
    if (ss->transition_count < INT_MAX) ss->transition_count++;
}

int switch_get(SwitchState* ss) {
    return ss ? ss->current_state : -1;
}

int switch_get_previous(SwitchState* ss) {
    return ss ? ss->previous_state : -1;
}

void switch_add_state(SwitchState* ss, int id, const char* name) {
    if (!ss || !switch_ready(ss) || !name || name[0] == '\0' ||
        strlen(name) >= STATE_NAME_MAX || id < 0 ||
        id >= ss->max_states) {
        return;
    }
    for (int i = 0; i < ss->max_states; i++) {
        if (i != id && strcmp(ss->state_names[i], name) == 0) return;
    }
    memset(ss->state_names[id], 0, STATE_NAME_MAX);
    safe_strcpy(ss->state_names[id], name, sizeof(ss->state_names[id]));
}

int switch_get_name(SwitchState* ss, int state, char* out, int max) {
    if (!ss || !switch_ready(ss) || !out || max <= 0 ||
        state < 0 || state >= ss->max_states ||
        ss->state_names[state][0] == '\0' ||
        strlen(ss->state_names[state]) >= (size_t)max) {
        return -1;
    }
    safe_strcpy(out, ss->state_names[state], (size_t)max);
    return 0;
}

int switch_transition_count(SwitchState* ss) {
    return ss ? ss->transition_count : -1;
}

int switch_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(SwitchReportMsg)) {
        return -1;
    }
    SwitchReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!switch_padded_field(payload.name, sizeof(payload.name)) ||
        payload.state_id < 0 ||
        payload.state_id >= SWITCH_MAX_STATES ||
        payload.current_state < 0 ||
        payload.current_state >= SWITCH_MAX_STATES ||
        payload.previous_state < -1 ||
        payload.previous_state >= SWITCH_MAX_STATES ||
        payload.previous_state == payload.current_state ||
        payload.transition_count < 0 ||
        (payload.transition_count == 0 &&
         payload.previous_state != -1)) {
        return -1;
    }
    /* The module state may not have run switch_init yet;
     * a report initializes the capacity, nothing else. */
    int max_states = switch_ready(&switch_state)
                         ? switch_state.max_states
                         : SWITCH_MAX_STATES;
    if (payload.state_id >= max_states ||
        payload.current_state >= max_states ||
        payload.previous_state >= max_states) {
        return -1;
    }
    for (int i = 0; i < max_states; i++) {
        if (i != payload.state_id &&
            strcmp(switch_state.state_names[i], payload.name) == 0) {
            return -1;
        }
    }
    switch_state.max_states = max_states;
    memset(switch_state.state_names[payload.state_id], 0,
           STATE_NAME_MAX);
    safe_strcpy(switch_state.state_names[payload.state_id], payload.name,
                sizeof(switch_state.state_names[payload.state_id]));
    switch_state.current_state = payload.current_state;
    switch_state.previous_state = payload.previous_state;
    switch_state.transition_count = payload.transition_count;
    return 0;
}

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
