# Environment interface and tool use

Two registered modules form the agent's honest boundary with the
world outside it. Both are bounded, fail-closed, and refuse to
fabricate: no observation is invented, no action or tool result is
faked, and unavailable capability is reported as unavailable and
counted.

## `environment_interface`

The observation/action seam.

- Channels are declared explicitly as observe or act, each with a
  finite numeric range (`environment_interface_declare_channel`).
  Names are `[a-z][a-z0-9_]*`, unique, at most 32 channels.
- Observations are recorded only from caller-measured values inside
  the declared range, with non-decreasing caller timestamps
  (`environment_interface_observe`). Out-of-range and non-finite
  values are rejected and counted, never clamped. The latest value
  is unknown — reported as not-found, never defaulted to zero —
  until something is actually measured. A bounded 64-entry history
  keeps recent observations in sequence order.
- Action requests are validated against the declared range before
  anything else (`environment_interface_act`). With no backend
  registered the request returns
  `ENVIRONMENT_INTERFACE_ERR_UNAVAILABLE` and is counted; nothing
  executes. A caller may register an in-process backend callback
  (`environment_interface_set_backend`) — a device shim, simulator,
  or test fixture — whose return value is recorded verbatim as
  executed or failed. Registering a backend is the caller's
  assertion that it reaches the world; the module does not vouch
  for it. No backend is registered by default and no device is
  claimed.
- Handler: `MSG_NOTIFY` totals-only exact-match report;
  `MSG_REQUEST` typed observe/act commands; remote-origin commands
  reject.

## `tool_use`

The tool registry and invocation discipline.

- Tools are declared with an effect class (read, write, execute)
  and a bounded numeric argument schema: at most 4 arguments, each
  with a finite range (`tool_use_declare`). At most 32 tools.
- Invocation validates argument count, finiteness, and range before
  anything runs (`tool_use_invoke`). Write and execute tools
  additionally require explicit caller confirmation. With no
  executor registered, invocation returns `TOOL_USE_ERR_UNAVAILABLE`
  and no result is produced. An executor callback
  (`tool_use_set_executor`) is the caller's assertion that it really
  performs the effect; its failure is recorded as failure.
- Every invocation outcome — executed, failed, unavailable,
  rejected — is appended to a bounded 64-entry audit ring with a
  monotonic sequence number, so tool use is accountable after the
  fact.
- Handler: `MSG_NOTIFY` totals-only exact-match report;
  `MSG_REQUEST` typed invoke command; remote-origin and
  unconfirmed write/execute commands reject.

## Limits

Numeric channels and arguments only; no string/file/network tools,
no persistence, no production caller yet, and no registered
backend or executor in the shipped binary — so in the shipped
binary every action and tool invocation is honestly unavailable
until a real integration registers one. Test:
`tests/test_environment_tool_use.c`.
