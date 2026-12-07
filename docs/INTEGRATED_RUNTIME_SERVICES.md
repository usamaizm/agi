# Integrated runtime services

This change adds five caller-driven runtime services. They are intentionally
small, bounded APIs rather than claims of a fully autonomous runtime.

- `runtime_orchestrator`: ordered lifecycle startup, one-step dispatch, and
  reverse-order shutdown. A failing callback stops already-started components.
  It does not replace the event-driven reactor or introduce a polling loop.
- `task_executor`: bounded task queue, synchronous callback execution,
  deadlines, retry limits, cancellation, and explicit result states. It does
  not spawn threads or enforce a hard execution timeout; callbacks must return.
- `permission_manager`: exact action/resource allow rules. Unknown rules deny
  by default. Resource strings are compared literally; this is not path
  canonicalization or a complete authorization model.
- `sandbox`: policy facade over the permission manager. **It is not an OS
  sandbox** and does not isolate processes, files, syscalls, or network access.
  Production untrusted-code execution still requires OS-level isolation.
- `health_monitor`: caller-submitted heartbeats and explicit status updates.
  Missing heartbeats remain unknown until first observed; stale status is
  derived only from supplied timestamps. It does not probe modules itself.

All storage is caller-owned and fixed-capacity. No component fabricates
measurements, starts background threads, or performs external I/O.
