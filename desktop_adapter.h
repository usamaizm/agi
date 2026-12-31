#ifndef DESKTOP_ADAPTER_H
#define DESKTOP_ADAPTER_H

/*
 * Desktop adapter slice 1: honest probe and status data model.
 *
 * Infrastructure beside the one-shot CLI, not a registered stock
 * module and with no production caller yet. This slice deliberately
 * contains no windowing backend: it cannot open a window, present
 * output, or receive input, and it never pretends otherwise. There
 * is no fake window and no REPL (the legacy interactive REPL was
 * removed by owner ruling 2026-12-20 and is not resurrected here).
 *
 * What it does provide is the contract a real native shell will
 * later sit behind (docs/ENTRYPOINT_ARCHITECTURE.md, migration
 * step 4):
 *   - a status data model (state, session kind, unavailable reason,
 *     capability flags) that callers such as `agi status`/`doctor`
 *     can report without inventing a desktop that is not there
 *   - a probe that classifies graphical-session hints
 *     (WAYLAND_DISPLAY / DISPLAY / XDG_SESSION_TYPE on POSIX) and
 *     always reports UNAVAILABLE with a specific reason in this
 *     slice, because no backend is compiled in
 *   - a lifecycle (init/start/poll/stop) that fails closed:
 *     start and poll are rejected and counted, stop is idempotent,
 *     and window_open can never become true
 *
 * Honest limits: environment variables are hints, not proof of a
 * reachable display server; their values are never copied into the
 * status (no display names leak into logs). Session presence on
 * Windows/macOS is not probed at all in this slice. AVAILABLE and
 * RUNNING states exist in the data model for the future backend
 * and are unreachable until one lands with conformance tests.
 */

#define DESKTOP_ADAPTER_CONTRACT_VERSION 1
#define DESKTOP_ADAPTER_DETAIL_MAX 128

typedef enum {
    DESKTOP_PLATFORM_POSIX = 0,
    DESKTOP_PLATFORM_WINDOWS,
    DESKTOP_PLATFORM_MACOS,
    DESKTOP_PLATFORM_OTHER
} DesktopPlatform;

typedef enum {
    DESKTOP_STATE_UNKNOWN = 0,
    DESKTOP_STATE_UNAVAILABLE,
    DESKTOP_STATE_AVAILABLE, /* future backend only; unreachable here */
    DESKTOP_STATE_RUNNING    /* future backend only; unreachable here */
} DesktopAdapterState;

typedef enum {
    DESKTOP_SESSION_NONE = 0,
    DESKTOP_SESSION_X11,
    DESKTOP_SESSION_WAYLAND,
    DESKTOP_SESSION_WINDOWS,
    DESKTOP_SESSION_MACOS,
    DESKTOP_SESSION_UNKNOWN /* a hint exists but is unrecognized */
} DesktopSessionKind;

typedef enum {
    DESKTOP_REASON_NONE = 0,
    DESKTOP_REASON_NO_BACKEND_COMPILED,
    DESKTOP_REASON_NO_GRAPHICAL_SESSION,
    DESKTOP_REASON_UNSUPPORTED_PLATFORM
} DesktopUnavailableReason;

typedef struct {
    int contract_version;
    DesktopAdapterState state;
    DesktopSessionKind session_kind;
    DesktopUnavailableReason reason;
    int session_hint_present; /* env/platform hint only, never proof */
    int backend_compiled;     /* always 0 in this slice */
    int window_open;          /* always 0 in this slice */
    int can_present;          /* always 0 in this slice */
    int can_receive_input;    /* always 0 in this slice */
    char detail[DESKTOP_ADAPTER_DETAIL_MAX];
} DesktopAdapterStatus;

typedef struct {
    DesktopAdapterStatus status;
    int initialized;
    int start_attempts;
    int rejected_starts;
    int rejected_polls;
} DesktopAdapter;

const char* desktop_adapter_state_str(DesktopAdapterState state);
const char* desktop_adapter_session_kind_str(DesktopSessionKind kind);
const char* desktop_adapter_reason_str(DesktopUnavailableReason reason);

/* Pure probe over an explicit platform and POSIX session hints.
 * Any hint may be NULL; empty or whitespace-only values count as
 * absent. Wayland wins over X11 when both are set (XWayland sets
 * DISPLAY inside Wayland sessions). Returns 0 with *out filled
 * (UNAVAILABLE is a successful probe result, not an error), or -1
 * for a NULL out, which is then untouched. */
int desktop_adapter_probe_for(DesktopPlatform platform,
                              const char* display,
                              const char* wayland_display,
                              const char* xdg_session_type,
                              DesktopAdapterStatus* out);

/* Probe this process: compile-time platform plus environment hints.
 * Same return convention as desktop_adapter_probe_for. */
int desktop_adapter_probe(DesktopAdapterStatus* out);

/* 1 only if a backend could actually open a window; always 0 in
 * this slice. */
int desktop_adapter_available(void);

/* Lifecycle. init probes and arms the counters (NULL is a no-op).
 * start/poll fail closed with -1 and are counted; they never open
 * a window or fabricate an event. stop is idempotent. status
 * copies the last probe; NULL/uninitialized arguments return -1
 * with *out untouched. */
void desktop_adapter_init(DesktopAdapter* adapter);
int desktop_adapter_start(DesktopAdapter* adapter);
int desktop_adapter_poll(DesktopAdapter* adapter);
void desktop_adapter_stop(DesktopAdapter* adapter);
int desktop_adapter_status(const DesktopAdapter* adapter,
                           DesktopAdapterStatus* out);

#endif
