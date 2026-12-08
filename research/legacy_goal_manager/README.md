# Archived unconnected goal and emotion modules

These implementations are retained as research history, not as part of the
supported application runtime.

## Why they were isolated

The production registry previously initialized and scheduled both the
`goal` and `goals` modules, and both `emotion` and `emotions` modules.
Repository-wide symbol searches showed:

- `goal_module_state()` has consumers in the CLI, shell, command, notes, and
  the singular `emotion` module. `goals_module_state()` had no consumers
  outside the generated registry.
- `emotion_module_state()` has consumers in `gut` and `heart`.
  `emotions_module_state()`, `emotions_feel()`, and the discrete emotion
  model had no consumers outside their own implementation and the registry.
- Both plural modules independently ran and emitted actions, creating a
  second goal/emotion behavior path without a caller-owned integration
  contract or focused tests.

The active `goal` and `emotion` implementations remain registered. The
plural implementations are preserved here so their ideas and data structures
are not lost, but they are no longer compiled into the application or
scheduled by the runtime.

## Reconsideration criteria

Do not move either module back into the runtime registry solely because its
source compiles. A future proposal must define a distinct responsibility,
name the owning state, identify real callers, specify how it relates to the
active singular module, and add deterministic behavior and integration tests.
