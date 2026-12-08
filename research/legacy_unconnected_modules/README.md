# Archived unconnected module prototypes

These modules are retained as research history, not compiled into or scheduled
by the supported application runtime.

## Why they were isolated

A repository-wide symbol-reference review found no consumers outside each
module's own implementation and generated registry dispatch for the following
module APIs:

| Archived module | Active registry counterpart or related implementation | Evidence |
|---|---|---|
| `goals` | `goal` | `goal_module_state()` has CLI, shell, command, notes, and emotion consumers; `goals_module_state()` had none. |
| `emotions` | `emotion` | `emotion_module_state()` has gut and heart consumers; `emotions_module_state()` and its discrete API had none. |
| `agent` | None currently integrated | Its state accessor and public mutation/query APIs had no external callers. |
| `agents` | None currently integrated | Its collection accessor and create/remove/get/tick APIs had no external callers. |
| `dream` | None currently integrated | Its state and lifecycle APIs had no external callers; its run path also uses unseeded random values. |
| `dreams` | None currently integrated | Its state and record/recall/analyze APIs had no external callers; its run callback is a no-op. |
| `sleep` | None currently integrated | Its state and sleep lifecycle APIs had no external callers. |
| `sleeping` | None currently integrated | Its state and stage APIs had no external callers. |
| `dream` | None currently integrated | Its state and lifecycle APIs had no external callers; its run path also uses unseeded random values. |
| `dreams` | None currently integrated | Its state and record/recall/analyze APIs had no external callers; its run callback is a no-op. |
| `sleep` | None currently integrated | Its state and sleep lifecycle APIs had no external callers. |
| `sleeping` | None currently integrated | Its state and stage APIs had no external callers. |

The plural `goals` and `emotions` modules were independently registered,
initialized, and assigned autonomous callbacks despite lacking external
integration contracts or focused tests. The singular `goal` and `emotion`
modules remain registered.

The `agent` and `agents` modules represent distinct possible concepts
(single-agent state and an agent collection), so they are not being merged.
They are isolated because neither currently has an integration contract or
external consumer. Their source is preserved for future research.

## Reconsideration criteria

Do not restore any of these modules to the runtime registry merely because
their source compiles. A promotion proposal must define its responsibility,
authoritative state owner, actual callers, lifecycle and message contracts,
behavior tests, and how it avoids duplicating an existing supported path.

## Retired legacy cognition model

The former `core.c` / `core.h` `AGICore` structure is preserved here as
historical research. It duplicated belief, drive, goal, and causal state beside
the canonical `Cognition` object. Only `core_init()` was called by the
application; the other model APIs had no external callers. The old
`beliefs` and `drives` commands displayed static initial values rather than
state updated by the live cognition cycle. They now read hypotheses,
observed relations, curiosity, and feedback response from the canonical
cognition state. No parallel `AGICore` state is initialized in the runtime.
