#include "../desktop_adapter.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void assert_never_available(const DesktopAdapterStatus* s) {
    assert(s->contract_version == DESKTOP_ADAPTER_CONTRACT_VERSION);
    assert(s->state == DESKTOP_STATE_UNAVAILABLE);
    assert(s->reason != DESKTOP_REASON_NONE);
    assert(s->backend_compiled == 0);
    assert(s->window_open == 0);
    assert(s->can_present == 0);
    assert(s->can_receive_input == 0);
    assert(s->detail[0] != '\0');
    assert(strlen(s->detail) < DESKTOP_ADAPTER_DETAIL_MAX);
}

int main(void) {
    DesktopAdapterStatus s;

    /* POSIX, no hints: no graphical session. */
    assert(desktop_adapter_probe_for(DESKTOP_PLATFORM_POSIX,
                                     NULL, NULL, NULL, &s) == 0);
    assert_never_available(&s);
    assert(s.session_kind == DESKTOP_SESSION_NONE);
    assert(s.session_hint_present == 0);
    assert(s.reason == DESKTOP_REASON_NO_GRAPHICAL_SESSION);

    /* Empty and whitespace-only hints count as absent. */
    assert(desktop_adapter_probe_for(DESKTOP_PLATFORM_POSIX,
                                     "", "  ", "\t", &s) == 0);
    assert_never_available(&s);
    assert(s.reason == DESKTOP_REASON_NO_GRAPHICAL_SESSION);
    assert(s.session_hint_present == 0);

    /* X11 hint: session classified, backend still the blocker,
     * and the display value never leaks into the status. */
    assert(desktop_adapter_probe_for(DESKTOP_PLATFORM_POSIX,
                                     "secret-host:99", NULL, NULL,
                                     &s) == 0);
    assert_never_available(&s);
    assert(s.session_kind == DESKTOP_SESSION_X11);
    assert(s.session_hint_present == 1);
    assert(s.reason == DESKTOP_REASON_NO_BACKEND_COMPILED);
    assert(strstr(s.detail, "secret-host") == NULL);

    /* Wayland wins over X11 (XWayland sets DISPLAY too). */
    assert(desktop_adapter_probe_for(DESKTOP_PLATFORM_POSIX,
                                     ":0", "wayland-1", "x11",
                                     &s) == 0);
    assert_never_available(&s);
    assert(s.session_kind == DESKTOP_SESSION_WAYLAND);

    /* XDG_SESSION_TYPE alone classifies both graphical kinds. */
    assert(desktop_adapter_probe_for(DESKTOP_PLATFORM_POSIX,
                                     NULL, NULL, "wayland", &s) == 0);
    assert(s.session_kind == DESKTOP_SESSION_WAYLAND);
    assert(s.session_hint_present == 1);
    assert(desktop_adapter_probe_for(DESKTOP_PLATFORM_POSIX,
                                     NULL, NULL, "x11", &s) == 0);
    assert(s.session_kind == DESKTOP_SESSION_X11);
    assert(s.session_hint_present == 1);

    /* tty / unspecified are explicitly not graphical. */
    assert(desktop_adapter_probe_for(DESKTOP_PLATFORM_POSIX,
                                     NULL, NULL, "tty", &s) == 0);
    assert_never_available(&s);
    assert(s.session_kind == DESKTOP_SESSION_NONE);
    assert(s.reason == DESKTOP_REASON_NO_GRAPHICAL_SESSION);
    assert(desktop_adapter_probe_for(DESKTOP_PLATFORM_POSIX,
                                     NULL, NULL, "unspecified",
                                     &s) == 0);
    assert(s.reason == DESKTOP_REASON_NO_GRAPHICAL_SESSION);

    /* Unrecognized session type: hint recorded, nothing claimed. */
    assert(desktop_adapter_probe_for(DESKTOP_PLATFORM_POSIX,
                                     NULL, NULL, "mir", &s) == 0);
    assert_never_available(&s);
    assert(s.session_kind == DESKTOP_SESSION_UNKNOWN);
    assert(s.session_hint_present == 1);
    assert(s.reason == DESKTOP_REASON_NO_BACKEND_COMPILED);

    /* Windows/macOS: kind named, session not probed or claimed. */
    assert(desktop_adapter_probe_for(DESKTOP_PLATFORM_WINDOWS,
                                     NULL, NULL, NULL, &s) == 0);
    assert_never_available(&s);
    assert(s.session_kind == DESKTOP_SESSION_WINDOWS);
    assert(s.session_hint_present == 0);
    assert(s.reason == DESKTOP_REASON_NO_BACKEND_COMPILED);
    assert(desktop_adapter_probe_for(DESKTOP_PLATFORM_MACOS,
                                     NULL, NULL, NULL, &s) == 0);
    assert_never_available(&s);
    assert(s.session_kind == DESKTOP_SESSION_MACOS);
    assert(s.session_hint_present == 0);

    /* Other / invalid platform values fail closed. */
    assert(desktop_adapter_probe_for(DESKTOP_PLATFORM_OTHER,
                                     ":0", NULL, NULL, &s) == 0);
    assert_never_available(&s);
    assert(s.reason == DESKTOP_REASON_UNSUPPORTED_PLATFORM);
    assert(desktop_adapter_probe_for((DesktopPlatform)99,
                                     NULL, NULL, NULL, &s) == 0);
    assert_never_available(&s);
    assert(s.reason == DESKTOP_REASON_UNSUPPORTED_PLATFORM);

    /* NULL out is an error, never a crash. */
    assert(desktop_adapter_probe_for(DESKTOP_PLATFORM_POSIX,
                                     NULL, NULL, NULL, NULL) == -1);
    assert(desktop_adapter_probe(NULL) == -1);

    /* Live probe: whatever this machine is, never available. */
    assert(desktop_adapter_probe(&s) == 0);
    assert_never_available(&s);
    assert(desktop_adapter_available() == 0);

    /* Stringifiers cover every value and reject garbage. */
    assert(strcmp(desktop_adapter_state_str(
                      DESKTOP_STATE_UNAVAILABLE),
                  "unavailable") == 0);
    assert(strcmp(desktop_adapter_state_str((DesktopAdapterState)99),
                  "unknown") == 0);
    assert(strcmp(desktop_adapter_session_kind_str(
                      DESKTOP_SESSION_WAYLAND),
                  "wayland") == 0);
    assert(strcmp(desktop_adapter_session_kind_str(
                      (DesktopSessionKind)99),
                  "unknown") == 0);
    assert(strcmp(desktop_adapter_reason_str(
                      DESKTOP_REASON_NO_BACKEND_COMPILED),
                  "no_backend_compiled") == 0);
    assert(strcmp(desktop_adapter_reason_str(
                      (DesktopUnavailableReason)99),
                  "unknown") == 0);

    /* Lifecycle: start/poll fail closed and are counted; stop is
     * idempotent; no window ever opens. */
    {
        DesktopAdapter a;
        DesktopAdapterStatus out;
        memset(&a, 0, sizeof(a));

        /* Uninitialized: rejected without mutation. */
        assert(desktop_adapter_start(&a) == -1);
        assert(desktop_adapter_poll(&a) == -1);
        assert(a.start_attempts == 0 && a.rejected_starts == 0);
        memset(&out, 0x5a, sizeof(out));
        assert(desktop_adapter_status(&a, &out) == -1);
        assert(out.contract_version == 0x5a5a5a5a);

        desktop_adapter_init(&a);
        assert(a.initialized == 1);
        assert(desktop_adapter_status(&a, &out) == 0);
        assert_never_available(&out);

        assert(desktop_adapter_start(&a) == -1);
        assert(desktop_adapter_start(&a) == -1);
        assert(a.start_attempts == 2);
        assert(a.rejected_starts == 2);
        assert(a.status.window_open == 0);
        assert(a.status.state == DESKTOP_STATE_UNAVAILABLE);

        assert(desktop_adapter_poll(&a) == -1);
        assert(a.rejected_polls == 1);

        desktop_adapter_stop(&a);
        desktop_adapter_stop(&a);
        assert(desktop_adapter_status(&a, &out) == 0);
        assert_never_available(&out);
    }

    /* NULL adapter handling. */
    desktop_adapter_init(NULL);
    desktop_adapter_stop(NULL);
    assert(desktop_adapter_start(NULL) == -1);
    assert(desktop_adapter_poll(NULL) == -1);
    assert(desktop_adapter_status(NULL, &s) == -1);

    printf("test_desktop_adapter: OK\n");
    return 0;
}
