# Homeostasis regulation and watchdog monitor

Two bounded self-management modules, registered as
`homeostasis_regulation` and `watchdog_monitor` (full underscore
names), with real handlers installed by the harness alongside the
substrate cluster.

## `homeostasis_regulation`

A bounded table (16) of named regulated variables — energy,
temperature, load, queue depth. Each variable has a setpoint, an
acceptable band `[low, high]`, proportional/integral gains, a hard
per-step correction cap, and an integral limit.

- Observations are caller-measured values with caller-supplied
  timestamps; the module reads no clock and fabricates no readings.
- Inside the band the correction is exactly zero (deadband) and the
  integral bleeds to zero, so recovery does not overshoot.
- Outside the band, correction is a bounded PI step clamped to
  `max_step`, with the integral clamped first (anti-windup).
- The correction is a recommendation for the caller's own actuator;
  this module drives no hardware and claims no device.
- Unknown names, non-finite values, invalid bands/gains, and
  backwards timestamps reject with state untouched; rejections are
  counted. Status (`UNOBSERVED`/`IN_BAND`/`LOW`/`HIGH`), in/out-of-band
  counts, worst normalized deviation, and observation age are exact.
- Handler: `MSG_NOTIFY` `HomeostasisRegulationCommandMsg`
  (`CONFIGURE` / `OBSERVE`, magic-checked, remote-origin rejected).

## `watchdog_monitor`

A bounded table (32) of named liveness watches. Each watch expects a
heartbeat at least every `interval_ms`.

- A never-beaten watch is `UNKNOWN`, never assumed alive; it expires
  from its registration time.
- `watchdog_monitor_check(now)` expires watches past their deadline,
  counting each expiry episode exactly once (latched until a
  heartbeat revives the watch to `ALIVE`).
- Time is caller-supplied monotonic ms; backwards timestamps,
  non-positive intervals, and unknown names fail closed.
- Expiry records the fact as data; restarting anything is the
  caller's decision, never this module's.
- Handler: `MSG_NOTIFY` `WatchdogMonitorCommandMsg`
  (`REGISTER` / `BEAT` / `CHECK`, magic-checked, remote-origin
  rejected).

## Limits

No production caller feeds either module yet: no sensor, lane, or
producer is wired to observe/beat, and no actuator consumes
corrections. The modules are verified components
(`tests/test_homeostasis_watchdog.c`), not yet integrated behavior.
