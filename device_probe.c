#include "device_probe.h"
#include "device_backend_video.h"

#include <string.h>

#if defined(_WIN32)
#include <io.h>
#define DEVICE_PROBE_ISATTY(fd) _isatty(fd)
#else
#include <unistd.h>
#define DEVICE_PROBE_ISATTY(fd) isatty(fd)
#endif

static DeviceProbeState device_probe_state = {0};

static int name_is_valid(const char* name) {
    size_t len;
    size_t i;
    if (!name) return 0;
    len = strlen(name);
    if (len == 0 || len >= DEVICE_PROBE_NAME_MAX) return 0;
    if (name[0] < 'a' || name[0] > 'z') return 0;
    for (i = 0; i < len; i++) {
        char c = name[i];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'))
            return 0;
        if (c == '_' && (i + 1 >= len || name[i + 1] == '_')) return 0;
    }
    return 1;
}

static DeviceProbeEntry* find_entry(const char* name) {
    int i;
    if (!name) return NULL;
    for (i = 0; i < device_probe_state.count; i++) {
        if (strcmp(device_probe_state.devices[i].name, name) == 0)
            return &device_probe_state.devices[i];
    }
    return NULL;
}

static void copy_reason(char* dst, const char* src) {
    size_t i = 0;
    if (!src) src = "";
    while (src[i] && i + 1 < DEVICE_PROBE_REASON_MAX) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

/* Built-in probes: measure only this process's standard streams.
 * A redirected stream is honestly UNAVAILABLE as a terminal; the
 * underlying file/pipe still works through io, it just is not a
 * terminal device and is not claimed as one. */
static agi_status probe_terminal(void* ctx, DeviceProbeResult* result_out) {
    int fd = (int)(intptr_t)ctx;
    if (!result_out) return AGI_ERR_INVALID;
    memset(result_out, 0, sizeof(*result_out));
    if (DEVICE_PROBE_ISATTY(fd)) {
        result_out->status = DEVICE_STATUS_AVAILABLE;
        result_out->capabilities =
            (fd == 0) ? DEVICE_CAP_READ : DEVICE_CAP_WRITE;
    } else {
        result_out->status = DEVICE_STATUS_UNAVAILABLE;
        copy_reason(result_out->reason, "standard stream is not a terminal");
    }
    return AGI_OK;
}

void device_probe_init(void* state) {
    DeviceProbeState* s = (DeviceProbeState*)state;
    if (!s) return;
    memset(s, 0, sizeof(*s));
    if (s != &device_probe_state) return;
    /* Measured at scan time, not assumed at init: entries start
     * UNKNOWN and only a scan can mark them available. */
    (void)device_probe_register("standard_input", DEVICE_KIND_TERMINAL_INPUT,
                                DEVICE_CAP_READ, probe_terminal,
                                (void*)(intptr_t)0);
    (void)device_probe_register("standard_output", DEVICE_KIND_TERMINAL_OUTPUT,
                                DEVICE_CAP_WRITE, probe_terminal,
                                (void*)(intptr_t)1);
    (void)device_probe_register("standard_error", DEVICE_KIND_TERMINAL_OUTPUT,
                                DEVICE_CAP_WRITE, probe_terminal,
                                (void*)(intptr_t)2);
    /* First real device backend: V4L2 video capture at
     * /dev/video0, measured at scan time. With no camera the
     * entry scans UNAVAILABLE; nothing is claimed. */
    (void)device_backend_video_register_default();
}

void device_probe_run(void* state) {
    /* Discovery is explicit (device_probe_scan with a caller time);
     * run() invents no devices and probes nothing on a tick. */
    (void)state;
}

void device_probe_cleanup(void* state) {
    DeviceProbeState* s = (DeviceProbeState*)state;
    if (!s) return;
    memset(s, 0, sizeof(*s));
}

agi_status device_probe_register(const char* name, DeviceKind kind,
                                 uint32_t capabilities,
                                 DeviceProbeFn probe, void* probe_ctx) {
    DeviceProbeEntry* entry;
    if (!name_is_valid(name) || !probe) return AGI_ERR_INVALID;
    if (kind <= DEVICE_KIND_UNKNOWN || kind > DEVICE_KIND_OTHER)
        return AGI_ERR_INVALID;
    if (capabilities == 0 || (capabilities & ~DEVICE_CAP_KNOWN_MASK) != 0)
        return AGI_ERR_INVALID;
    if (find_entry(name)) return AGI_ERR_STATE;
    if (device_probe_state.count >= DEVICE_PROBE_MAX_DEVICES)
        return AGI_ERR_FULL;
    entry = &device_probe_state.devices[device_probe_state.count++];
    memset(entry, 0, sizeof(*entry));
    memcpy(entry->name, name, strlen(name) + 1);
    entry->kind = kind;
    entry->declared_capabilities = capabilities;
    entry->status = DEVICE_STATUS_UNKNOWN;
    copy_reason(entry->reason, "not probed yet");
    entry->probe = probe;
    entry->probe_ctx = probe_ctx;
    return AGI_OK;
}

int device_probe_scan(int64_t now_ms) {
    int available = 0;
    int i;
    if (now_ms <= 0 || now_ms < device_probe_state.last_scan_ms) return -1;
    for (i = 0; i < device_probe_state.count; i++) {
        DeviceProbeEntry* entry = &device_probe_state.devices[i];
        DeviceProbeResult result;
        agi_status st;
        memset(&result, 0, sizeof(result));
        st = entry->probe(entry->probe_ctx, &result);
        entry->probe_count++;
        entry->last_probed_ms = now_ms;
        if (st != AGI_OK || result.status < DEVICE_STATUS_UNKNOWN ||
            result.status > DEVICE_STATUS_UNAVAILABLE) {
            entry->status = DEVICE_STATUS_UNKNOWN;
            entry->capabilities = 0;
            copy_reason(entry->reason,
                        st != AGI_OK ? agi_status_str(st) : "invalid probe result");
            continue;
        }
        entry->status = result.status;
        if (result.status == DEVICE_STATUS_AVAILABLE) {
            /* A probe may narrow declared capabilities, never widen. */
            entry->capabilities =
                result.capabilities & entry->declared_capabilities;
            if (entry->capabilities == 0) {
                entry->status = DEVICE_STATUS_UNKNOWN;
                copy_reason(entry->reason, "probe claimed no capabilities");
                continue;
            }
            entry->reason[0] = '\0';
            available++;
        } else {
            entry->capabilities = 0;
            copy_reason(entry->reason, result.reason);
            if (!entry->reason[0])
                copy_reason(entry->reason,
                            result.status == DEVICE_STATUS_UNAVAILABLE
                                ? "measured absent"
                                : "probe could not tell");
        }
    }
    device_probe_state.scan_count++;
    device_probe_state.last_scan_ms = now_ms;
    return available;
}

agi_status device_probe_lookup(const char* name, DeviceProbeEntry* entry_out) {
    DeviceProbeEntry* entry;
    if (!entry_out || !name_is_valid(name)) return AGI_ERR_INVALID;
    entry = find_entry(name);
    if (!entry) return AGI_ERR_NOT_FOUND;
    *entry_out = *entry;
    return AGI_OK;
}

int device_probe_available(const char* name, uint32_t required_capabilities) {
    DeviceProbeEntry* entry = find_entry(name);
    if (!entry || required_capabilities == 0 ||
        (required_capabilities & ~DEVICE_CAP_KNOWN_MASK) != 0)
        return 0;
    return entry->status == DEVICE_STATUS_AVAILABLE &&
           (entry->capabilities & required_capabilities) ==
               required_capabilities;
}

int device_probe_count(void) {
    return device_probe_state.count;
}

int device_probe_available_count(void) {
    int available = 0;
    int i;
    for (i = 0; i < device_probe_state.count; i++) {
        if (device_probe_state.devices[i].status == DEVICE_STATUS_AVAILABLE)
            available++;
    }
    return available;
}

int device_probe_handle_message(const Message* msg) {
    DeviceProbeCommand cmd;
    if (!msg || msg->is_remote || msg->type != MSG_REQUEST ||
        msg->size != sizeof(cmd))
        return -1;
    memcpy(&cmd, msg->data, sizeof(cmd));
    if (cmd.magic != DEVICE_PROBE_COMMAND_MAGIC) return -1;
    if (cmd.op == DEVICE_PROBE_OP_SCAN) {
        if (cmd.required_capabilities != 0 || cmd.name[0] != '\0') return -1;
        return device_probe_scan(cmd.now_ms) >= 0 ? 0 : -1;
    }
    if (cmd.op == DEVICE_PROBE_OP_QUERY) {
        if (cmd.now_ms != 0 || !name_is_valid(cmd.name)) return -1;
        return device_probe_available(cmd.name, cmd.required_capabilities)
                   ? 0
                   : -1;
    }
    return -1;
}

DeviceProbeState* device_probe_module_state(void) {
    return &device_probe_state;
}

Module* device_probe_module(void) {
    static Module m = {0};
    if (!m.name[0])
        module_create(&m, "device_probe", &device_probe_state,
                      device_probe_init, device_probe_run,
                      device_probe_cleanup);
    return &m;
}
