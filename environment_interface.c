#include "environment_interface.h"

#include <math.h>
#include <string.h>

static EnvironmentInterfaceState state = {0};

void environment_interface_init(void* state_ptr) {
    EnvironmentInterfaceState* s =
        (EnvironmentInterfaceState*)state_ptr;
    if (!s) return;
    memset(s, 0, sizeof(*s));
    s->next_sequence = 1;
}

void environment_interface_cleanup(void* state_ptr) {
    environment_interface_init(state_ptr);
}

void environment_interface_run(void* state_ptr) {
    /* No polling, no fabricated samples: the environment is only
     * ever observed when a caller measures it. */
    (void)state_ptr;
}

static bool valid_name(const char* name) {
    if (!name || name[0] < 'a' || name[0] > 'z') return false;
    size_t len = strlen(name);
    if (len >= ENVIRONMENT_INTERFACE_NAME_MAX) return false;
    for (size_t i = 1; i < len; i++) {
        char c = name[i];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
              c == '_')) {
            return false;
        }
    }
    return true;
}

static EnvironmentChannel* find_channel(const char* name) {
    if (!name) return NULL;
    for (size_t i = 0; i < state.channel_count; i++) {
        if (state.channels[i].active &&
            strcmp(state.channels[i].name, name) == 0) {
            return &state.channels[i];
        }
    }
    return NULL;
}

int environment_interface_declare_channel(const char* name,
                                          EnvironmentChannelKind kind,
                                          double min_value,
                                          double max_value) {
    if (!valid_name(name) ||
        (kind != ENVIRONMENT_CHANNEL_OBSERVE &&
         kind != ENVIRONMENT_CHANNEL_ACT) ||
        !isfinite(min_value) || !isfinite(max_value) ||
        min_value > max_value) {
        return ENVIRONMENT_INTERFACE_ERR_INVALID;
    }
    if (find_channel(name)) return ENVIRONMENT_INTERFACE_ERR_INVALID;
    if (state.channel_count >= ENVIRONMENT_INTERFACE_MAX_CHANNELS) {
        return ENVIRONMENT_INTERFACE_ERR_FULL;
    }
    EnvironmentChannel* ch = &state.channels[state.channel_count++];
    memset(ch, 0, sizeof(*ch));
    memcpy(ch->name, name, strlen(name) + 1);
    ch->kind = kind;
    ch->min_value = min_value;
    ch->max_value = max_value;
    ch->active = true;
    return ENVIRONMENT_INTERFACE_OK;
}

int environment_interface_set_backend(const char* name,
                                      EnvironmentActionBackend backend,
                                      void* user) {
    EnvironmentChannel* ch = find_channel(name);
    if (!ch) return ENVIRONMENT_INTERFACE_ERR_NOT_FOUND;
    if (ch->kind != ENVIRONMENT_CHANNEL_ACT) {
        return ENVIRONMENT_INTERFACE_ERR_INVALID;
    }
    ch->backend = backend;
    ch->backend_user = backend ? user : NULL;
    return ENVIRONMENT_INTERFACE_OK;
}

int environment_interface_observe(const char* name, double value,
                                  int64_t at_ms) {
    EnvironmentChannel* ch = find_channel(name);
    if (!ch) {
        state.observations_rejected++;
        return ENVIRONMENT_INTERFACE_ERR_NOT_FOUND;
    }
    if (ch->kind != ENVIRONMENT_CHANNEL_OBSERVE || at_ms < 0 ||
        (ch->has_observation && at_ms < ch->last_observation_ms)) {
        state.observations_rejected++;
        return ENVIRONMENT_INTERFACE_ERR_INVALID;
    }
    if (!isfinite(value) || value < ch->min_value ||
        value > ch->max_value) {
        state.observations_rejected++;
        return ENVIRONMENT_INTERFACE_ERR_RANGE;
    }
    ch->has_observation = true;
    ch->last_observation = value;
    ch->last_observation_ms = at_ms;
    ch->observation_count++;
    state.observations_recorded++;

    EnvironmentObservation obs;
    memset(&obs, 0, sizeof(obs));
    memcpy(obs.channel, ch->name, strlen(ch->name) + 1);
    obs.value = value;
    obs.at_ms = at_ms;
    obs.sequence = state.next_sequence++;
    if (state.history_count < ENVIRONMENT_INTERFACE_HISTORY_MAX) {
        state.history[state.history_count++] = obs;
    } else {
        memmove(&state.history[0], &state.history[1],
                sizeof(state.history[0]) *
                    (ENVIRONMENT_INTERFACE_HISTORY_MAX - 1));
        state.history[ENVIRONMENT_INTERFACE_HISTORY_MAX - 1] = obs;
    }
    return ENVIRONMENT_INTERFACE_OK;
}

int environment_interface_latest(const char* name, double* value_out,
                                 int64_t* at_ms_out) {
    const EnvironmentChannel* ch = find_channel(name);
    if (!ch || !ch->has_observation) {
        return ENVIRONMENT_INTERFACE_ERR_NOT_FOUND;
    }
    if (value_out) *value_out = ch->last_observation;
    if (at_ms_out) *at_ms_out = ch->last_observation_ms;
    return ENVIRONMENT_INTERFACE_OK;
}

int environment_interface_act(const char* name, double value) {
    EnvironmentChannel* ch = find_channel(name);
    if (!ch) {
        state.actions_rejected++;
        return ENVIRONMENT_INTERFACE_ERR_NOT_FOUND;
    }
    if (ch->kind != ENVIRONMENT_CHANNEL_ACT) {
        state.actions_rejected++;
        return ENVIRONMENT_INTERFACE_ERR_INVALID;
    }
    if (!isfinite(value) || value < ch->min_value ||
        value > ch->max_value) {
        state.actions_rejected++;
        return ENVIRONMENT_INTERFACE_ERR_RANGE;
    }
    ch->action_requests++;
    state.actions_requested++;
    if (!ch->backend) {
        ch->actions_unavailable++;
        state.actions_unavailable++;
        return ENVIRONMENT_INTERFACE_ERR_UNAVAILABLE;
    }
    if (ch->backend(ch->name, value, ch->backend_user) != 0) {
        ch->actions_failed++;
        state.actions_failed++;
        return ENVIRONMENT_INTERFACE_ERR_BACKEND;
    }
    ch->actions_executed++;
    state.actions_executed++;
    return ENVIRONMENT_INTERFACE_OK;
}

const EnvironmentChannel* environment_interface_channel(const char* name) {
    return find_channel(name);
}

size_t environment_interface_history(EnvironmentObservation* out,
                                     size_t cap) {
    if (!out || cap == 0) return 0;
    size_t n = state.history_count < cap ? state.history_count : cap;
    memcpy(out, state.history, sizeof(*out) * n);
    return n;
}

int environment_interface_handle_message(const Message* msg) {
    if (!msg || msg->is_remote) return -1;
    if (msg->type == MSG_NOTIFY) {
        if (msg->size != sizeof(EnvironmentInterfaceReportMsg)) {
            return -1;
        }
        EnvironmentInterfaceReportMsg payload;
        memcpy(&payload, msg->data, sizeof(payload));
        if (payload.channel_count != (int64_t)state.channel_count ||
            payload.observations_recorded !=
                (int64_t)state.observations_recorded ||
            payload.actions_requested !=
                (int64_t)state.actions_requested ||
            payload.actions_executed !=
                (int64_t)state.actions_executed ||
            payload.actions_unavailable !=
                (int64_t)state.actions_unavailable) {
            return -1;
        }
        return 0;
    }
    if (msg->type == MSG_REQUEST) {
        if (msg->size != sizeof(EnvironmentInterfaceCommand)) {
            return -1;
        }
        EnvironmentInterfaceCommand cmd;
        memcpy(&cmd, msg->data, sizeof(cmd));
        if (cmd.magic != ENVIRONMENT_INTERFACE_COMMAND_MAGIC ||
            !memchr(cmd.channel, '\0', sizeof(cmd.channel))) {
            return -1;
        }
        if (cmd.op == ENVIRONMENT_COMMAND_OBSERVE) {
            return environment_interface_observe(cmd.channel,
                                                 cmd.value,
                                                 cmd.at_ms) == 0
                       ? 0
                       : -1;
        }
        if (cmd.op == ENVIRONMENT_COMMAND_ACT) {
            return environment_interface_act(cmd.channel, cmd.value) ==
                           0
                       ? 0
                       : -1;
        }
        return -1;
    }
    return -1;
}

EnvironmentInterfaceState* environment_interface_module_state(void) {
    return &state;
}

Module* environment_interface_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "environment_interface", &state,
                      environment_interface_init,
                      environment_interface_run,
                      environment_interface_cleanup);
    }
    return &m;
}
