#include "embodiment_interface.h"

#include <math.h>
#include <string.h>

static EmbodimentInterfaceState embodiment_interface_state = {0};

static int name_is_valid(const char* name, size_t max_len) {
    size_t len;
    size_t i;
    if (!name) return 0;
    len = strlen(name);
    if (len == 0 || len >= max_len) return 0;
    if (name[0] < 'a' || name[0] > 'z') return 0;
    for (i = 0; i < len; i++) {
        char c = name[i];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'))
            return 0;
        if (c == '_' && (i + 1 >= len || name[i + 1] == '_')) return 0;
    }
    return 1;
}

static EmbodimentChannel* find_channel(const char* name) {
    int i;
    if (!name) return NULL;
    for (i = 0; i < embodiment_interface_state.channel_count; i++) {
        if (strcmp(embodiment_interface_state.channels[i].name, name) == 0)
            return &embodiment_interface_state.channels[i];
    }
    return NULL;
}

static uint32_t capability_for_op(EmbodimentOp op) {
    switch (op) {
        case EMBODIMENT_OP_SENSE: return DEVICE_CAP_READ;
        case EMBODIMENT_OP_ACTUATE: return DEVICE_CAP_CONTROL;
        case EMBODIMENT_OP_SPEAK: return DEVICE_CAP_WRITE;
        case EMBODIMENT_OP_STOP: return DEVICE_CAP_CONTROL;
        default: return 0;
    }
}

static int command_is_valid(const EmbodimentCommand* command) {
    if (!command) return 0;
    if (!name_is_valid(command->channel, EMBODIMENT_INTERFACE_NAME_MAX))
        return 0;
    if (capability_for_op(command->op) == 0) return 0;
    if (!isfinite(command->magnitude) || command->magnitude < -1.0f ||
        command->magnitude > 1.0f)
        return 0;
    if (command->op == EMBODIMENT_OP_STOP && command->magnitude != 0.0f)
        return 0;
    if (command->duration_ms < 0 ||
        command->duration_ms > EMBODIMENT_INTERFACE_MAX_DURATION_MS)
        return 0;
    return 1;
}

void embodiment_interface_init(void* state) {
    EmbodimentInterfaceState* s = (EmbodimentInterfaceState*)state;
    if (!s) return;
    memset(s, 0, sizeof(*s));
    /* Starts disabled with no channels: no body is assumed. */
}

void embodiment_interface_run(void* state) {
    /* Event-driven: commands arrive by submit/message only.
     * run() moves nothing and enables nothing. */
    (void)state;
}

void embodiment_interface_cleanup(void* state) {
    EmbodimentInterfaceState* s = (EmbodimentInterfaceState*)state;
    if (!s) return;
    memset(s, 0, sizeof(*s));
}

agi_status embodiment_interface_bind_channel(
    const char* name, EmbodimentChannelKind kind, const char* device_name,
    EmbodimentExecutorFn executor, void* executor_ctx) {
    EmbodimentChannel* channel;
    if (!name_is_valid(name, EMBODIMENT_INTERFACE_NAME_MAX) ||
        !name_is_valid(device_name, DEVICE_PROBE_NAME_MAX))
        return AGI_ERR_INVALID;
    if (kind <= EMBODIMENT_CHANNEL_UNKNOWN || kind > EMBODIMENT_CHANNEL_OTHER)
        return AGI_ERR_INVALID;
    if (find_channel(name)) return AGI_ERR_STATE;
    if (embodiment_interface_state.channel_count >=
        EMBODIMENT_INTERFACE_MAX_CHANNELS)
        return AGI_ERR_FULL;
    channel = &embodiment_interface_state
                   .channels[embodiment_interface_state.channel_count++];
    memset(channel, 0, sizeof(*channel));
    memcpy(channel->name, name, strlen(name) + 1);
    memcpy(channel->device_name, device_name, strlen(device_name) + 1);
    channel->kind = kind;
    channel->executor = executor;
    channel->executor_ctx = executor_ctx;
    return AGI_OK;
}

agi_status embodiment_interface_enable(void) {
    if (embodiment_interface_state.emergency_stop) return AGI_ERR_STATE;
    embodiment_interface_state.enabled = 1;
    return AGI_OK;
}

void embodiment_interface_disable(void) {
    embodiment_interface_state.enabled = 0;
}

void embodiment_interface_emergency_stop(void) {
    embodiment_interface_state.emergency_stop = 1;
    embodiment_interface_state.enabled = 0;
}

void embodiment_interface_reset_emergency_stop(void) {
    embodiment_interface_state.emergency_stop = 0;
    /* Reset alone never re-enables: enable stays a separate act. */
}

static agi_status refuse(EmbodimentChannel* channel,
                         EmbodimentRefusal refusal,
                         EmbodimentRefusal* refusal_out) {
    embodiment_interface_state.refused_count++;
    embodiment_interface_state.last_refusal = refusal;
    if (channel) channel->refused_count++;
    if (refusal_out) *refusal_out = refusal;
    return refusal == EMBODIMENT_REFUSED_INVALID ? AGI_ERR_INVALID
                                                 : AGI_ERR_STATE;
}

agi_status embodiment_interface_submit(const EmbodimentCommand* command,
                                       EmbodimentRefusal* refusal_out) {
    EmbodimentChannel* channel;
    agi_status st;
    if (!command_is_valid(command))
        return refuse(NULL, EMBODIMENT_REFUSED_INVALID, refusal_out);
    channel = find_channel(command->channel);
    if (embodiment_interface_state.emergency_stop)
        return refuse(channel, EMBODIMENT_REFUSED_EMERGENCY_STOP, refusal_out);
    if (!embodiment_interface_state.enabled)
        return refuse(channel, EMBODIMENT_REFUSED_DISABLED, refusal_out);
    if (!channel)
        return refuse(NULL, EMBODIMENT_REFUSED_UNKNOWN_CHANNEL, refusal_out);
    if (!device_probe_available(channel->device_name,
                                capability_for_op(command->op)))
        return refuse(channel, EMBODIMENT_REFUSED_UNAVAILABLE, refusal_out);
    if (!channel->executor)
        return refuse(channel, EMBODIMENT_REFUSED_NO_EXECUTOR, refusal_out);
    st = channel->executor(channel->executor_ctx, command);
    if (st != AGI_OK)
        return refuse(channel, EMBODIMENT_REFUSED_EXECUTOR_ERROR, refusal_out);
    channel->executed_count++;
    embodiment_interface_state.executed_count++;
    embodiment_interface_state.last_executed = *command;
    embodiment_interface_state.has_last_executed = 1;
    embodiment_interface_state.last_refusal = EMBODIMENT_REFUSED_NONE;
    if (refusal_out) *refusal_out = EMBODIMENT_REFUSED_NONE;
    return AGI_OK;
}

int embodiment_interface_channel_ready(const char* name, EmbodimentOp op) {
    EmbodimentChannel* channel = find_channel(name);
    if (!channel || !channel->executor) return 0;
    if (!embodiment_interface_state.enabled ||
        embodiment_interface_state.emergency_stop)
        return 0;
    return device_probe_available(channel->device_name,
                                  capability_for_op(op));
}

int embodiment_interface_handle_message(const Message* msg) {
    EmbodimentInterfaceCommandMsg envelope;
    if (!msg || msg->is_remote || msg->type != MSG_REQUEST ||
        msg->size != sizeof(envelope))
        return -1;
    memcpy(&envelope, msg->data, sizeof(envelope));
    if (envelope.magic != EMBODIMENT_INTERFACE_COMMAND_MAGIC) return -1;
    return embodiment_interface_submit(&envelope.command, NULL) == AGI_OK
               ? 0
               : -1;
}

EmbodimentInterfaceState* embodiment_interface_module_state(void) {
    return &embodiment_interface_state;
}

Module* embodiment_interface_module(void) {
    static Module m = {0};
    if (!m.name[0])
        module_create(&m, "embodiment_interface",
                      &embodiment_interface_state,
                      embodiment_interface_init, embodiment_interface_run,
                      embodiment_interface_cleanup);
    return &m;
}
