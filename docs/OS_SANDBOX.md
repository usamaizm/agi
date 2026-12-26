# OS sandbox

Lane AS. Infrastructure beside `rsi_loop`, not a registered stock
module, no production caller yet.

The stock `sandbox.c` is a policy gate only and says so in its
header: "this is NOT an OS process, filesystem, or network
sandbox." `os_sandbox.c/.h` is the process-isolation layer under
that gate, intended as the execution boundary for RSI candidate
build/test/evaluation runs.

## Enforced (POSIX)

- argv execution only, never a shell; `argv[0]` must be absolute,
  so PATH lookup cannot substitute a different program.
- Child in its own session/process group; on wall-clock timeout
  the whole group is SIGKILLed, so grandchildren cannot outlive
  the run.
- stdin from `/dev/null`; stdout+stderr merged into a capped
  caller buffer. Excess is drained, counted, and reported as
  truncation — a chatty child can neither block on a full pipe
  nor grow memory without bound.
- rlimits: CPU seconds, address space, file size, open files;
  core dumps off. Environment cleared except a fixed `PATH`.
- Optional absolute working directory; fail-closed (exit 126)
  if it cannot be entered. Missing program is exit 127 evidence,
  not a hang.
- Invalid policy/argv fails closed before anything runs; a
  nonzero child exit is evidence returned in the result, not an
  API error.

## Honest limits

- Resource/process isolation, **not** a filesystem or network
  jail: the child runs as the same user and can reach whatever
  that user can. Namespace/seccomp/landlock confinement is a
  later slice and is not claimed.
- Windows: `os_sandbox_available()` is 0 and runs fail closed
  rather than pretending isolation exists.
- No production caller yet: wiring RSI executor candidate runs
  through this boundary is the next slice.
