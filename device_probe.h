#ifndef DEVICE_PROBE_H
#define DEVICE_PROBE_H

/*
 * device_probe.h — honest device discovery registry.
 *
 * A device exists here only when a probe measured it. Providers
 * register a name, a kind, declared capabilities, and a probe
 * function; device_probe_scan() runs every probe and records
 * exactly what it returned: available, unavailable (with the
 * provider's reason), or unknown. Nothing is invented: with no
 * provider registered for a camera, microphone, or actuator, the
 * registry simply has no such device, and queries for it fail
 * closed (AGI_ERR_NOT_FOUND) instead of fabricating one.
 *
 * Built-in providers registered at init measure only what this
 * process can actually observe: whether standard input / output /
 * error are terminals (isatty), plus the first real device
 * backend — V4L2 video capture at /dev/video0, registered as
 * video_capture_0 (device_backend_video.h). With no camera it
 * scans UNAVAILABLE; no audio or motor hardware is claimed.
 * Further hardware joins by registering a provider whose probe
 * talks to that hardware (CAN bus node, OS device, legacy
 * bridge) and reports measured presence.
 *
 * Names are full underscore names: lowercase letters, digits, and
 * single underscores, starting with a letter.
 */

#include "module.h"
#include "port.h"
#include "error.h"
#include <stdint.h>

#define DEVICE_PROBE_MAX_DEVICES 32
#define DEVICE_PROBE_NAME_MAX 32
#define DEVICE_PROBE_REASON_MAX 64

typedef enum {
    DEVICE_KIND_UNKNOWN = 0,
    DEVICE_KIND_TERMINAL_INPUT,
    DEVICE_KIND_TERMINAL_OUTPUT,
    DEVICE_KIND_CAMERA,
    DEVICE_KIND_MICROPHONE,
    DEVICE_KIND_SPEAKER,
    DEVICE_KIND_ACTUATOR,
    DEVICE_KIND_SENSOR,
    DEVICE_KIND_NETWORK,
    DEVICE_KIND_STORAGE,
    DEVICE_KIND_OTHER
} DeviceKind;

/* Capability bits a provider declares; a probe may narrow them. */
#define DEVICE_CAP_READ   UINT32_C(0x1)
#define DEVICE_CAP_WRITE  UINT32_C(0x2)
#define DEVICE_CAP_STREAM UINT32_C(0x4)
#define DEVICE_CAP_CONTROL UINT32_C(0x8)
#define DEVICE_CAP_KNOWN_MASK \
    (DEVICE_CAP_READ | DEVICE_CAP_WRITE | DEVICE_CAP_STREAM | DEVICE_CAP_CONTROL)

typedef enum {
    DEVICE_STATUS_UNKNOWN = 0, /* never probed, or probe could not tell */
    DEVICE_STATUS_AVAILABLE,   /* probe measured the device present */
    DEVICE_STATUS_UNAVAILABLE  /* probe measured the device absent */
} DeviceStatus;

typedef struct {
    DeviceStatus status;
    uint32_t capabilities; /* subset of declared; ignored unless available */
    char reason[DEVICE_PROBE_REASON_MAX]; /* why unavailable/unknown; may be empty */
} DeviceProbeResult;

/* Return AGI_OK and fill *result_out, or an error to record the
 * device as UNKNOWN with the status string as its reason. */
typedef agi_status (*DeviceProbeFn)(void* ctx, DeviceProbeResult* result_out);

typedef struct {
    char name[DEVICE_PROBE_NAME_MAX];
    DeviceKind kind;
    uint32_t declared_capabilities;
    uint32_t capabilities; /* measured; 0 unless available */
    DeviceStatus status;
    char reason[DEVICE_PROBE_REASON_MAX];
    int64_t last_probed_ms; /* caller-supplied scan time; 0 = never */
    uint64_t probe_count;
    DeviceProbeFn probe;
    void* probe_ctx;
} DeviceProbeEntry;

typedef struct {
    DeviceProbeEntry devices[DEVICE_PROBE_MAX_DEVICES];
    int count;
    uint64_t scan_count;
    int64_t last_scan_ms;
} DeviceProbeState;

void device_probe_init(void* state);
void device_probe_run(void* state);
void device_probe_cleanup(void* state);

/* Register a provider. Duplicate names, invalid names/kinds,
 * capability bits outside DEVICE_CAP_KNOWN_MASK, a NULL probe, or
 * a full registry are rejected with state untouched. A freshly
 * registered device is UNKNOWN until scanned. */
agi_status device_probe_register(const char* name, DeviceKind kind,
                                 uint32_t capabilities,
                                 DeviceProbeFn probe, void* probe_ctx);

/* Run every registered probe once, stamping entries with now_ms
 * (must be > 0 and not precede the previous scan). Returns the
 * number measured AVAILABLE, or -1 on invalid time. A failing
 * probe records UNKNOWN, never AVAILABLE. */
int device_probe_scan(int64_t now_ms);

/* Copy the measured entry for name; AGI_ERR_NOT_FOUND if no such
 * device is registered (the honest answer for absent hardware). */
agi_status device_probe_lookup(const char* name, DeviceProbeEntry* entry_out);

/* 1 only when name is registered, measured AVAILABLE, and holds
 * every bit in required_capabilities; 0 otherwise. */
int device_probe_available(const char* name, uint32_t required_capabilities);

int device_probe_count(void);
int device_probe_available_count(void);

/* Typed MSG_REQUEST command envelope. Local origin only; remote
 * messages reject untouched. SCAN runs all probes at now_ms;
 * QUERY validates that the named device is measured available
 * with the required capabilities (0) or rejects (-1). */
#define DEVICE_PROBE_COMMAND_MAGIC UINT32_C(0x44565052) /* "DVPR" */
typedef enum {
    DEVICE_PROBE_OP_SCAN = 1,
    DEVICE_PROBE_OP_QUERY = 2
} DeviceProbeOp;

typedef struct {
    uint32_t magic;
    uint32_t op; /* DeviceProbeOp */
    int64_t now_ms; /* SCAN only; must be 0 for QUERY */
    uint32_t required_capabilities; /* QUERY only; must be 0 for SCAN */
    char name[DEVICE_PROBE_NAME_MAX]; /* QUERY only; empty for SCAN */
} DeviceProbeCommand;

int device_probe_handle_message(const Message* msg);

DeviceProbeState* device_probe_module_state(void);
Module* device_probe_module(void);

#endif
