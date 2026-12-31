#ifndef EMBODIMENT_INTERFACE_H
#define EMBODIMENT_INTERFACE_H

/*
 * embodiment_interface.h — gated command path to a physical body.
 *
 * This module owns no hardware and claims none. A body channel
 * (vision, hearing, speech, motor, touch, proprioception) becomes
 * usable only when three measured facts line up:
 *
 *   1. the channel is bound to a device_probe device name,
 *   2. that device was measured AVAILABLE with the capability the
 *      command needs, and
 *   3. a real executor callback is installed for the channel.
 *
 * Commands additionally require the interface to be explicitly
 * enabled and not emergency-stopped. Every other path fails
 * closed: the command is counted as refused with a reason, never
 * queued for a body that does not exist, and never reported as
 * executed. With no devices probed available — the honest state
 * on a machine with no attached body — every command refuses
 * EMBODIMENT_REFUSED_UNAVAILABLE.
 *
 * The emergency stop latches: once engaged, commands refuse
 * until an explicit reset, and reset does not re-enable motion;
 * enable is a separate deliberate act.
 */

#include "module.h"
#include "port.h"
#include "error.h"
#include "device_probe.h"
#include <stdint.h>

#define EMBODIMENT_INTERFACE_MAX_CHANNELS 16
#define EMBODIMENT_INTERFACE_NAME_MAX 32
#define EMBODIMENT_INTERFACE_MAX_DURATION_MS 10000

typedef enum {
    EMBODIMENT_CHANNEL_UNKNOWN = 0,
    EMBODIMENT_CHANNEL_VISION,
    EMBODIMENT_CHANNEL_HEARING,
    EMBODIMENT_CHANNEL_SPEECH,
    EMBODIMENT_CHANNEL_MOTOR,
    EMBODIMENT_CHANNEL_TOUCH,
    EMBODIMENT_CHANNEL_PROPRIOCEPTION,
    EMBODIMENT_CHANNEL_OTHER
} EmbodimentChannelKind;

typedef enum {
    EMBODIMENT_OP_UNKNOWN = 0,
    EMBODIMENT_OP_SENSE,   /* needs DEVICE_CAP_READ */
    EMBODIMENT_OP_ACTUATE, /* needs DEVICE_CAP_CONTROL */
    EMBODIMENT_OP_SPEAK,   /* needs DEVICE_CAP_WRITE */
    EMBODIMENT_OP_STOP     /* needs DEVICE_CAP_CONTROL; magnitude must be 0 */
} EmbodimentOp;

typedef struct {
    char channel[EMBODIMENT_INTERFACE_NAME_MAX];
    EmbodimentOp op;
    float magnitude;      /* finite, within [-1, 1]; 0 for STOP */
    int32_t duration_ms;  /* 0..EMBODIMENT_INTERFACE_MAX_DURATION_MS */
} EmbodimentCommand;

typedef enum {
    EMBODIMENT_REFUSED_NONE = 0, /* executed */
    EMBODIMENT_REFUSED_INVALID,
    EMBODIMENT_REFUSED_DISABLED,
    EMBODIMENT_REFUSED_EMERGENCY_STOP,
    EMBODIMENT_REFUSED_UNKNOWN_CHANNEL,
    EMBODIMENT_REFUSED_UNAVAILABLE, /* device absent/unprobed/under-capable */
    EMBODIMENT_REFUSED_NO_EXECUTOR,
    EMBODIMENT_REFUSED_EXECUTOR_ERROR
} EmbodimentRefusal;

/* A real body backend. Return AGI_OK only when the command was
 * actually carried out by hardware; anything else is recorded as
 * an executor error, never as success. */
typedef agi_status (*EmbodimentExecutorFn)(void* ctx,
                                           const EmbodimentCommand* command);

typedef struct {
    char name[EMBODIMENT_INTERFACE_NAME_MAX];
    EmbodimentChannelKind kind;
    char device_name[DEVICE_PROBE_NAME_MAX];
    EmbodimentExecutorFn executor;
    void* executor_ctx;
    uint64_t executed_count;
    uint64_t refused_count;
} EmbodimentChannel;

typedef struct {
    EmbodimentChannel channels[EMBODIMENT_INTERFACE_MAX_CHANNELS];
    int channel_count;
    int enabled;         /* explicit enable; starts disabled */
    int emergency_stop;  /* latched until explicit reset */
    uint64_t executed_count;
    uint64_t refused_count;
    EmbodimentRefusal last_refusal;
    EmbodimentCommand last_executed;
    int has_last_executed;
} EmbodimentInterfaceState;

void embodiment_interface_init(void* state);
void embodiment_interface_run(void* state);
void embodiment_interface_cleanup(void* state);

/* Bind a channel to a device_probe device name. The device need
 * not exist yet — binding is intent, availability is measured at
 * command time — but names must be valid full underscore names.
 * executor may be NULL, in which case commands refuse
 * EMBODIMENT_REFUSED_NO_EXECUTOR even if the device is present. */
agi_status embodiment_interface_bind_channel(
    const char* name, EmbodimentChannelKind kind, const char* device_name,
    EmbodimentExecutorFn executor, void* executor_ctx);

/* Deliberate acts, never side effects of a command. Enabling
 * while emergency-stopped is refused (AGI_ERR_STATE). */
agi_status embodiment_interface_enable(void);
void embodiment_interface_disable(void);
void embodiment_interface_emergency_stop(void);
void embodiment_interface_reset_emergency_stop(void);

/* Submit one command through every gate. Returns AGI_OK only
 * when a real executor carried it out; otherwise the refusal is
 * recorded in state (and *refusal_out when given) and an error
 * status returned. */
agi_status embodiment_interface_submit(const EmbodimentCommand* command,
                                       EmbodimentRefusal* refusal_out);

/* 1 only when the channel exists, its device is measured
 * available with the capability op needs, an executor is
 * installed, and the interface is enabled and not stopped. */
int embodiment_interface_channel_ready(const char* name, EmbodimentOp op);

/* Typed MSG_REQUEST envelope carrying one EmbodimentCommand.
 * Local origin only; remote messages reject untouched. Returns 0
 * only when the command actually executed. */
#define EMBODIMENT_INTERFACE_COMMAND_MAGIC UINT32_C(0x454D4244) /* "EMBD" */
typedef struct {
    uint32_t magic;
    EmbodimentCommand command;
} EmbodimentInterfaceCommandMsg;

int embodiment_interface_handle_message(const Message* msg);

EmbodimentInterfaceState* embodiment_interface_module_state(void);
Module* embodiment_interface_module(void);

#endif
