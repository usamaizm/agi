# Device probe and embodiment interface

Two registered modules give the system an honest body boundary:
`device_probe` discovers what hardware measurably exists, and
`embodiment_interface` gates commands to a body through that
measurement. Neither claims hardware that is not there.

## device_probe

- Providers register a full underscore name, a kind, declared
  capabilities (`DEVICE_CAP_READ/WRITE/STREAM/CONTROL`), and a
  probe function.
- `device_probe_scan(now_ms)` runs every probe and records
  exactly what it measured: `DEVICE_STATUS_AVAILABLE`,
  `DEVICE_STATUS_UNAVAILABLE` with the provider's reason, or
  `DEVICE_STATUS_UNKNOWN` when the probe failed or could not
  tell. A probe may narrow its declared capabilities, never
  widen them.
- Built-in providers measure this process's standard streams
  (`standard_input`, `standard_output`, `standard_error`) via
  `isatty`. A redirected stream is unavailable *as a terminal*;
  no microphone, speaker, or actuator is invented.
- First real device backend: `device_backend_video` registers
  `video_capture_0` for `/dev/video0` at init. On Linux the
  probe opens the node, requires a character device, and issues
  V4L2 `VIDIOC_QUERYCAP`; AVAILABLE only when the device's own
  capability bits report video capture (STREAM only when it
  also reports streaming), with measured driver/card/bus
  identity retained. A missing node or a non-V4L2 device is
  UNAVAILABLE with a reason; permission denied or an unexpected
  failure is UNKNOWN; on non-Linux platforms the backend scans
  UNAVAILABLE (unsupported). Discovery only — no frames are
  captured and no vision capability is claimed.
- Lookup of an unregistered device returns `AGI_ERR_NOT_FOUND`:
  absent hardware is the honest answer, not a fabricated entry.
- Further hardware joins by registering a provider whose probe
  talks to that hardware (a CAN bus node, an OS device, the one
  legacy bridge) and reports measured presence.
- Handler: local typed `MSG_REQUEST` `DeviceProbeCommand`
  (`SCAN` / `QUERY`); remote messages reject untouched.

## embodiment_interface

- Body channels (vision, hearing, speech, motor, touch,
  proprioception) bind to a `device_probe` device name plus an
  optional real executor callback.
- A command executes only when every gate holds: valid bounded
  command, interface explicitly enabled, emergency stop not
  latched, channel known, device measured available with the
  capability the operation needs, and an executor installed
  that returns `AGI_OK`.
- Every other path refuses with a recorded reason
  (`EMBODIMENT_REFUSED_*`), counted per channel and overall,
  and never reports execution. On a machine with no attached
  body, commands refuse `EMBODIMENT_REFUSED_UNAVAILABLE`.
- The emergency stop latches and disables; resetting it does
  not re-enable — enable is a separate deliberate act.
- Handler: local typed `MSG_REQUEST`
  `EmbodimentInterfaceCommandMsg`; remote messages reject
  untouched.

## Limits

No production caller binds channels or scans on a schedule yet;
the harness installs both handlers, and availability starts
unknown until a scan runs. One device backend exists (V4L2
video-capture discovery, above); it has not been measured
against attached camera hardware in this environment, captures
no frames, and no audio, actuator, CAN bus node, or legacy
bridge backend is implemented. This remains the
measured-discovery and command-gating contract those backends
must satisfy.
