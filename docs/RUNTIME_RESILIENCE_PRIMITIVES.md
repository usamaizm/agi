# Runtime resilience primitives

This change adds four fixed-capacity, caller-driven reliability utilities:

- **Circuit breaker**: closed/open/half-open transitions, failure threshold,
  cooldown, and a single half-open probe. Callers supply timestamps and report
  outcomes; it does not invoke or retry a service itself.
- **Rate limiter**: token-bucket admission control with configurable burst
  capacity and refill rate. The caller supplies monotonic milliseconds and
  consumes tokens before work. It is not a distributed quota service.
- **Idempotency store**: detects duplicate keys, in-progress requests, completed
  replays, and key/fingerprint conflicts. It is in-memory only; durable and
  cross-process idempotency requires persistent shared storage.
- **Trace context**: caller-supplied trace IDs and parent-linked spans with
  explicit start/end timestamps and status. It does not create IDs, collect
  telemetry automatically, or infer durations for unfinished spans.

These primitives do not run background threads or perform network/file I/O.
Integrators must wire them into actual call paths and choose trusted clocks,
persistent storage, and policy appropriate to the deployment.
