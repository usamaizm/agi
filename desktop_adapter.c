#include "desktop_adapter.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char* desktop_adapter_state_str(DesktopAdapterState state) {
    switch (state) {
        case DESKTOP_STATE_UNKNOWN: return "unknown";
        case DESKTOP_STATE_UNAVAILABLE: return "unavailable";
        case DESKTOP_STATE_AVAILABLE: return "available";
        case DESKTOP_STATE_RUNNING: return "running";
    }
    return "unknown";
}

const char* desktop_adapter_session_kind_str(DesktopSessionKind kind) {
    switch (kind) {
        case DESKTOP_SESSION_NONE: return "none";
        case DESKTOP_SESSION_X11: return "x11";
        case DESKTOP_SESSION_WAYLAND: return "wayland";
        case DESKTOP_SESSION_WINDOWS: return "windows";
        case DESKTOP_SESSION_MACOS: return "macos";
        case DESKTOP_SESSION_UNKNOWN: return "unknown";
    }
    return "unknown";
}

const char* desktop_adapter_reason_str(DesktopUnavailableReason reason) {
    switch (reason) {
        case DESKTOP_REASON_NONE: return "none";
        case DESKTOP_REASON_NO_BACKEND_COMPILED:
            return "no_backend_compiled";
        case DESKTOP_REASON_NO_GRAPHICAL_SESSION:
            return "no_graphical_session";
        case DESKTOP_REASON_UNSUPPORTED_PLATFORM:
            return "unsupported_platform";
    }
    return "unknown";
}

/* A hint counts only when it carries non-whitespace content. The
 * value itself is never copied anywhere. */
static int hint_present(const char* value) {
    if (!value) return 0;
    while (*value) {
        if (!isspace((unsigned char)*value)) return 1;
        value++;
    }
    return 0;
}

static void fill_status(DesktopAdapterStatus* out,
                        DesktopSessionKind kind,
                        DesktopUnavailableReason reason,
                        int session_hint_present,
                        const char* detail) {
    memset(out, 0, sizeof(*out));
    out->contract_version = DESKTOP_ADAPTER_CONTRACT_VERSION;
    out->state = DESKTOP_STATE_UNAVAILABLE;
    out->session_kind = kind;
    out->reason = reason;
    out->session_hint_present = session_hint_present;
    out->backend_compiled = 0;
    out->window_open = 0;
    out->can_present = 0;
    out->can_receive_input = 0;
    snprintf(out->detail, sizeof(out->detail), "%s", detail);
}

int desktop_adapter_probe_for(DesktopPlatform platform,
                              const char* display,
                              const char* wayland_display,
                              const char* xdg_session_type,
                              DesktopAdapterStatus* out) {
    if (!out) return -1;

    switch (platform) {
        case DESKTOP_PLATFORM_WINDOWS:
            /* Session presence is not probed; the missing backend
             * is the blocker either way. */
            fill_status(out, DESKTOP_SESSION_WINDOWS,
                        DESKTOP_REASON_NO_BACKEND_COMPILED, 0,
                        "no desktop windowing backend is compiled "
                        "into this build");
            return 0;
        case DESKTOP_PLATFORM_MACOS:
            fill_status(out, DESKTOP_SESSION_MACOS,
                        DESKTOP_REASON_NO_BACKEND_COMPILED, 0,
                        "no desktop windowing backend is compiled "
                        "into this build");
            return 0;
        case DESKTOP_PLATFORM_OTHER:
            fill_status(out, DESKTOP_SESSION_NONE,
                        DESKTOP_REASON_UNSUPPORTED_PLATFORM, 0,
                        "desktop adapter is not supported on this "
                        "platform and no backend is compiled in");
            return 0;
        case DESKTOP_PLATFORM_POSIX:
            break;
        default:
            fill_status(out, DESKTOP_SESSION_UNKNOWN,
                        DESKTOP_REASON_UNSUPPORTED_PLATFORM, 0,
                        "desktop adapter is not supported on this "
                        "platform and no backend is compiled in");
            return 0;
    }

    /* POSIX session hints. Wayland first: XWayland sets DISPLAY
     * inside Wayland sessions, so DISPLAY alone would misclassify. */
    if (hint_present(wayland_display)) {
        fill_status(out, DESKTOP_SESSION_WAYLAND,
                    DESKTOP_REASON_NO_BACKEND_COMPILED, 1,
                    "graphical session hint present, but no desktop "
                    "windowing backend is compiled into this build");
        return 0;
    }
    if (hint_present(display)) {
        fill_status(out, DESKTOP_SESSION_X11,
                    DESKTOP_REASON_NO_BACKEND_COMPILED, 1,
                    "graphical session hint present, but no desktop "
                    "windowing backend is compiled into this build");
        return 0;
    }
    if (hint_present(xdg_session_type)) {
        if (strcmp(xdg_session_type, "wayland") == 0) {
            fill_status(out, DESKTOP_SESSION_WAYLAND,
                        DESKTOP_REASON_NO_BACKEND_COMPILED, 1,
                        "graphical session hint present, but no "
                        "desktop windowing backend is compiled into "
                        "this build");
            return 0;
        }
        if (strcmp(xdg_session_type, "x11") == 0) {
            fill_status(out, DESKTOP_SESSION_X11,
                        DESKTOP_REASON_NO_BACKEND_COMPILED, 1,
                        "graphical session hint present, but no "
                        "desktop windowing backend is compiled into "
                        "this build");
            return 0;
        }
        if (strcmp(xdg_session_type, "tty") == 0 ||
            strcmp(xdg_session_type, "unspecified") == 0) {
            fill_status(out, DESKTOP_SESSION_NONE,
                        DESKTOP_REASON_NO_GRAPHICAL_SESSION, 0,
                        "no graphical session hint and no desktop "
                        "windowing backend is compiled into this "
                        "build");
            return 0;
        }
        /* Unrecognized session type: a hint exists, but it proves
         * nothing graphical; the missing backend still blocks. */
        fill_status(out, DESKTOP_SESSION_UNKNOWN,
                    DESKTOP_REASON_NO_BACKEND_COMPILED, 1,
                    "unrecognized session hint, and no desktop "
                    "windowing backend is compiled into this build");
        return 0;
    }

    fill_status(out, DESKTOP_SESSION_NONE,
                DESKTOP_REASON_NO_GRAPHICAL_SESSION, 0,
                "no graphical session hint and no desktop windowing "
                "backend is compiled into this build");
    return 0;
}

static DesktopPlatform current_platform(void) {
#if defined(_WIN32)
    return DESKTOP_PLATFORM_WINDOWS;
#elif defined(__APPLE__)
    return DESKTOP_PLATFORM_MACOS;
#elif defined(__unix__) || defined(__linux__)
    return DESKTOP_PLATFORM_POSIX;
#else
    return DESKTOP_PLATFORM_OTHER;
#endif
}

int desktop_adapter_probe(DesktopAdapterStatus* out) {
    if (!out) return -1;
    return desktop_adapter_probe_for(current_platform(),
                                     getenv("DISPLAY"),
                                     getenv("WAYLAND_DISPLAY"),
                                     getenv("XDG_SESSION_TYPE"),
                                     out);
}

int desktop_adapter_available(void) {
    DesktopAdapterStatus status;
    if (desktop_adapter_probe(&status) != 0) return 0;
    return status.state == DESKTOP_STATE_AVAILABLE &&
           status.backend_compiled && status.can_present;
}

void desktop_adapter_init(DesktopAdapter* adapter) {
    if (!adapter) return;
    memset(adapter, 0, sizeof(*adapter));
    desktop_adapter_probe(&adapter->status);
    adapter->initialized = 1;
}

int desktop_adapter_start(DesktopAdapter* adapter) {
    if (!adapter || !adapter->initialized) return -1;
    adapter->start_attempts++;
    /* Re-probe so the reported reason is current, then fail
     * closed: no backend means no window, ever, in this slice. */
    desktop_adapter_probe(&adapter->status);
    adapter->rejected_starts++;
    return -1;
}

int desktop_adapter_poll(DesktopAdapter* adapter) {
    if (!adapter || !adapter->initialized) return -1;
    /* No event source exists; never fabricate an event. */
    adapter->rejected_polls++;
    return -1;
}

void desktop_adapter_stop(DesktopAdapter* adapter) {
    if (!adapter || !adapter->initialized) return;
    /* Idempotent: nothing was opened, nothing to close. State
     * stays UNAVAILABLE rather than claiming a lifecycle ran. */
    adapter->status.window_open = 0;
}

int desktop_adapter_status(const DesktopAdapter* adapter,
                           DesktopAdapterStatus* out) {
    if (!adapter || !adapter->initialized || !out) return -1;
    *out = adapter->status;
    return 0;
}
