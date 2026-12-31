# Desktop adapter: honest probe and status model

Status: implemented in `desktop_adapter.c`/`desktop_adapter.h`
(slice 1, base `b2fc198`), infrastructure beside the one-shot CLI.
No new module is registered; the stock module count is unchanged.
There is **no production caller yet** and **no windowing backend**:
nothing in this slice can open a window, present output, or receive
input, and it never pretends otherwise. There is no fake window
and no REPL — the legacy interactive REPL was removed by owner
ruling 2026-12-20 and is not resurrected here.

## Why

[Entry-point architecture](ENTRYPOINT_ARCHITECTURE.md) plans a
native desktop shell as migration step 4, behind the same host and
runtime as the CLI, with the invariant that unsupported interfaces
fail clearly rather than simulate success. Before a backend exists,
callers such as `agi status`/`doctor` still need a truthful answer
to "is a desktop available, and if not, why?" — as data, not as a
hard-coded string that drifts from reality. This slice is that
contract: a status data model plus a probe, so the future backend
lands behind an already-tested surface.

## Status model

`DesktopAdapterStatus` carries:

- `contract_version` (currently 1)
- `state` — `UNKNOWN` / `UNAVAILABLE` / `AVAILABLE` / `RUNNING`.
  The last two exist for the future backend and are **unreachable**
  in this slice; tests assert the probe never returns them.
- `session_kind` — `none` / `x11` / `wayland` / `windows` /
  `macos` / `unknown`
- `reason` — why unavailable: `no_backend_compiled`,
  `no_graphical_session`, or `unsupported_platform`
- `session_hint_present` — a hint was seen; never proof of a
  reachable display server
- `backend_compiled`, `window_open`, `can_present`,
  `can_receive_input` — capability flags, all `0` in this slice
- `detail` — bounded human-readable reason. Environment values are
  never copied into it, so display names cannot leak into logs.

## Probe

`desktop_adapter_probe_for(platform, display, wayland_display,
xdg_session_type, &out)` is pure and deterministic; the live
`desktop_adapter_probe(&out)` supplies the compile-time platform
and the process environment. A successful probe returns `0` with
the status filled — `UNAVAILABLE` is a result, not an error. Only
a NULL `out` returns `-1`.

POSIX session classification:

- `WAYLAND_DISPLAY` set (non-empty, non-whitespace) → `wayland`.
  Wayland wins over X11 because XWayland sets `DISPLAY` inside
  Wayland sessions.
- Else `DISPLAY` set → `x11`.
- Else `XDG_SESSION_TYPE` of `wayland`/`x11` classifies the
  session; `tty`/`unspecified` are explicitly not graphical; any
  other value records an unrecognized hint (`unknown`) and claims
  nothing graphical.
- No hints at all → `none`, reason `no_graphical_session`.

Whenever a graphical hint exists, the reason is
`no_backend_compiled`: the session may be real, but this build has
nothing that could connect to it. On Windows/macOS the session
kind is named from the platform, session presence is not probed
(a headless service or SSH session must not be claimed as a
desktop), and the reason is likewise `no_backend_compiled`. Other
platforms report `unsupported_platform`.

`desktop_adapter_available()` is `0` in this slice by construction:
it requires an `AVAILABLE` state with a compiled backend that can
present, which the probe cannot currently produce.

## Lifecycle

`desktop_adapter_init` probes and arms counters.
`desktop_adapter_start` re-probes (so the reported reason is
current), then fails closed with `-1`; attempts and rejections
are counted exactly. `desktop_adapter_poll` likewise returns `-1`
and is counted — there is no event source, and no event is ever
fabricated. `desktop_adapter_stop` is idempotent and leaves the
state `UNAVAILABLE` rather than claiming a lifecycle ran.
Uninitialized or NULL adapters are rejected without mutation;
`desktop_adapter_status` leaves its output untouched on error.

## Honest limits

- No window, rendering, input, clipboard, notification, tray, or
  accessibility support exists. This is a probe and a data model.
- Environment hints can lie in both directions (stale `DISPLAY`,
  forwarded X11, a compositor that has exited). The probe reports
  hints as hints.
- No production caller yet: `agi status`/`doctor` do not consume
  this status in this slice, so user-visible behavior is unchanged.
- A real backend (per-platform native shell connecting to the same
  host/runtime, never a second AGI instance) plus shared adapter
  conformance tests are required before any `AVAILABLE` claim, per
  the entry-point migration sequence.

## Verification

`tests/test_desktop_adapter.c` covers: no-hint and
empty/whitespace hints, X11 and Wayland classification, Wayland
precedence, `XDG_SESSION_TYPE` graphical/tty/unspecified/unknown
values, Windows/macOS/other/invalid platforms, display-value
non-leakage, NULL handling, stringifiers, and the fail-closed
lifecycle with exact counters. Every probe result is asserted
never-available with all capability flags `0`.
