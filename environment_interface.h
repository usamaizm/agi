#ifndef ENVIRONMENT_INTERFACE_H
#define ENVIRONMENT_INTERFACE_H

/*
 * environment_interface.h — bounded observation/action boundary.
 *
 * The environment is whatever is outside the agent: sensors,
 * actuators, files, other processes. This module is the narrow,
 * honest seam to it. Channels are declared explicitly (observe or
 * act, with a finite numeric range); observations are recorded only
 * from caller-measured values inside that range; action requests
 * are validated against the declared range and then either handed
 * to a registered in-process backend callback or refused as
 * UNAVAILABLE. No backend is registered by default, so by default
 * every action is refused and counted — this module never fakes
 * execution, never fabricates an observation, and never clamps an
 * out-of-range value into range.
 *
 * A backend callback is a real integration point (a device driver
 * shim, a simulator, a test fixture), not a claim: registering one
 * is the caller's assertion that it reaches the world, and its
 * return value is recorded verbatim as the outcome.
 */

#include "error.h"
#include "module.h"
#include "port.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define ENVIRONMENT_INTERFACE_MAX_CHANNELS 32
#define ENVIRONMENT_INTERFACE_NAME_MAX 32
#define ENVIRONMENT_INTERFACE_HISTORY_MAX 64

typedef enum {
    ENVIRONMENT_INTERFACE_OK = 0,
    ENVIRONMENT_INTERFACE_ERR_INVALID = -1,
    ENVIRONMENT_INTERFACE_ERR_NOT_FOUND = -2,
    ENVIRONMENT_INTERFACE_ERR_FULL = -3,
    ENVIRONMENT_INTERFACE_ERR_RANGE = -4,
    ENVIRONMENT_INTERFACE_ERR_UNAVAILABLE = -5,
    ENVIRONMENT_INTERFACE_ERR_BACKEND = -6
} EnvironmentInterfaceStatus;

typedef enum {
    ENVIRONMENT_CHANNEL_OBSERVE = 1,
    ENVIRONMENT_CHANNEL_ACT = 2
} EnvironmentChannelKind;

/* Backend: perform one validated action. Return 0 only if the
 * action was actually carried out; nonzero is recorded as a
 * backend failure, never reinterpreted as success. */
typedef int (*EnvironmentActionBackend)(const char* channel,
                                        double value, void* user);

typedef struct {
    char name[ENVIRONMENT_INTERFACE_NAME_MAX];
    EnvironmentChannelKind kind;
    double min_value;
    double max_value;
    bool active;
    bool has_observation;
    double last_observation;
    int64_t last_observation_ms;
    uint64_t observation_count;
    uint64_t action_requests;
    uint64_t actions_executed;
    uint64_t actions_unavailable;
    uint64_t actions_failed;
    EnvironmentActionBackend backend;
    void* backend_user;
} EnvironmentChannel;

typedef struct {
    char channel[ENVIRONMENT_INTERFACE_NAME_MAX];
    double value;
    int64_t at_ms;
    uint64_t sequence;
} EnvironmentObservation;

typedef struct {
    EnvironmentChannel channels[ENVIRONMENT_INTERFACE_MAX_CHANNELS];
    size_t channel_count;
    EnvironmentObservation
        history[ENVIRONMENT_INTERFACE_HISTORY_MAX];
    size_t history_count; /* entries valid, oldest first */
    uint64_t next_sequence;
    uint64_t observations_recorded;
    uint64_t observations_rejected;
    uint64_t actions_requested;
    uint64_t actions_executed;
    uint64_t actions_unavailable;
    uint64_t actions_failed;
    uint64_t actions_rejected;
} EnvironmentInterfaceState;

void environment_interface_init(void* state);
void environment_interface_run(void* state);
void environment_interface_cleanup(void* state);

/* Declare a channel. Name: [a-z][a-z0-9_]*, unique. Range must be
 * finite with min <= max. Duplicate or malformed declarations
 * reject with state untouched. */
int environment_interface_declare_channel(const char* name,
                                          EnvironmentChannelKind kind,
                                          double min_value,
                                          double max_value);

/* Attach (or with NULL, detach) the backend for an ACT channel.
 * OBSERVE channels reject backends. */
int environment_interface_set_backend(const char* name,
                                      EnvironmentActionBackend backend,
                                      void* user);

/* Record a caller-measured observation on an OBSERVE channel.
 * Value must be finite and inside the declared range; at_ms must
 * be >= 0 and non-decreasing per channel. Rejections are counted
 * and leave the last observation untouched. */
int environment_interface_observe(const char* name, double value,
                                  int64_t at_ms);

/* Latest observation, or NOT_FOUND if none was ever recorded —
 * unknown is reported, never defaulted to zero. */
int environment_interface_latest(const char* name, double* value_out,
                                 int64_t* at_ms_out);

/* Request an action on an ACT channel. Out-of-range or non-finite
 * values reject before any backend is consulted. With no backend
 * registered the request is UNAVAILABLE and counted; nothing is
 * executed and nothing claims otherwise. */
int environment_interface_act(const char* name, double value);

const EnvironmentChannel* environment_interface_channel(const char* name);
size_t environment_interface_history(EnvironmentObservation* out,
                                     size_t cap);

/* Binary MSG_NOTIFY payload: totals-only assertion against live
 * state, exact match or reject untouched (accumulators precedent).
 * MSG_REQUEST carries EnvironmentInterfaceCommand: observe records
 * a measured value; act attempts the action and returns -1 when
 * unavailable/failed. Remote-origin commands reject. */
typedef struct {
    int64_t channel_count;
    int64_t observations_recorded;
    int64_t actions_requested;
    int64_t actions_executed;
    int64_t actions_unavailable;
} EnvironmentInterfaceReportMsg;

#define ENVIRONMENT_INTERFACE_COMMAND_MAGIC 0x454e5649u /* "ENVI" */
typedef enum {
    ENVIRONMENT_COMMAND_OBSERVE = 1,
    ENVIRONMENT_COMMAND_ACT = 2
} EnvironmentCommandOp;

typedef struct {
    uint32_t magic;
    uint32_t op;
    char channel[ENVIRONMENT_INTERFACE_NAME_MAX];
    double value;
    int64_t at_ms;
} EnvironmentInterfaceCommand;

int environment_interface_handle_message(const Message* msg);

EnvironmentInterfaceState* environment_interface_module_state(void);
Module* environment_interface_module(void);

#endif /* ENVIRONMENT_INTERFACE_H */
