# Unified application entry point

## Purpose

AGI should have one application host and one canonical runtime, with user
interfaces treated as replaceable adapters. A user should not need to know
which internal loop or subsystem implements a conversation.

The legacy interactive REPL (an early experiment to check the system
compiled and could be talked to) was removed by owner ruling
2026-12-20. Plain launch prints status; real functions are one-shot
subcommands; the driver runs only via explicit `run --mode`.

## Current launch contract

| Command | Current behavior |
|---|---|
| `agi` | Print read-only status (no fake chat) |
| `agi teach/query/plan/perceive/know/stats/save/load ...` | One-shot command, then exit (teach enters PROPOSED-only; query abstains on unpromoted rules) |
| `agi self` / `agi goals` | self_map/self_model knowledge-base view / canonical goal records, then exit |
| `agi rsi status\|propose ...` | Record/inspect RSI proposals in-process, then exit (executes/integrates nothing) |
| `agi platonic check` | Synthetic platonic alignment self-check, then exit |
| `agi run --mode reactor` | Run the event-driven reactor driver |
| `agi run --mode autonomous` | Run the autonomous driver (world/object init, no REPL) |
| `agi help [command [subcommand]]` | Print root or command-specific help |
| `agi version` | Print the application version |
| `agi status` / `agi doctor` | Read-only status and capability diagnostics |
| `agi modules list` | List module identifiers compiled into this build |
| `agi modules count` | Print the count of compiled module identifiers |
| `agi modules command <module> [--timeout-ms <ms>] <payload...>` | Send one `MSG_REQUEST`, await the correlated reply; abstain (exit 3) on timeout |
| `agi models list` | Report the active provider; no model catalog exists yet |
| `agi config show` | Show supported launch configuration |
| `agi config validate` | Validate supported environment configuration (same checks as `doctor`) |
| `agi completion <bash|zsh|fish>` | Print shell completion definitions |
| `agi integrations list` | Report integration support status |
| `agi --mode <mode>` | Compatibility alias for the first-generation launch syntax |

The Windows executable follows the same contract. `agi chat`,
`--mode terminal`, `-i`, and `-a` are removed and rejected.

## Target architecture

The intended dependency direction is:

```text
                  Desktop adapter (planned)
                  Terminal adapter (current)
                  Browser adapter (planned)
                           |
                    Interface contract
                           |
                    Application host
             configuration / lifecycle / persistence
                           |
                    Canonical AGI runtime
         kernel / modules / cognition / memory / events
                           |
                  Platform and resources
```

### Application host

The host owns process startup and shutdown, configuration, module
registration, canonical application state, persistence, signal handling,
and runtime selection. It initializes the runtime once. Adapters must not
initialize a second cognition system or maintain private copies of canonical
AGI state.

### Runtime

The runtime owns cognition, memory, module lifecycle, event delivery, task
execution, and capability/permission boundaries. It must remain usable without
a graphical interface, browser, network listener, or external model provider.

### Interface adapters

An adapter translates user input into application requests and presents
runtime events and results. It owns presentation state only. It must not
directly mutate internal module globals or bypass runtime contracts.

The planned adapter contract should provide:

- a stable adapter identifier and contract version;
- initialization with a host-provided context;
- start, event/poll, and stop lifecycle operations;
- typed input/request delivery and output/event delivery;
- cancellation and shutdown propagation;
- capability declarations and permission checks;
- bounded buffers, diagnostics, and deterministic tests.

The process-level CLI now has a static command registry, strict argument
validation, command-specific help, and read-only inspection commands. The
one-shot CLI is the current adapter; it has not yet been extracted
behind a formal versioned adapter contract. The current reactor mode is
a runtime execution profile, not a graphical or browser interface. The existing
autonomous demonstration remains a separate interaction path for compatibility
and research; it should progressively become a runtime capability rather than
a second application architecture.

## What is not implemented yet

- There is no native desktop windowing adapter.
- There is no working local HTTP server or browser UI. The current server
  module reports unsupported operations, so the architecture must not imply
  that a web interface can already be launched.
- There is not yet a complete, versioned interface request/event contract
  shared by independently implemented adapters.

These are explicit follow-on milestones, not hidden assumptions.

## Migration sequence

1. **Single host and predictable launch:** plain launch prints status,
   one-shot commands and named driver modes route through one
   startup/persistence/shutdown lifecycle. The REPL, `-i`, and `-a`
   are removed outright; do not reassign them.
2. **Adapter contract:** define typed requests, responses, events, lifecycle,
   cancellation, capabilities, and error semantics independent of terminal IO.
3. **Adapter migration:** move one-shot command parsing behind the
   adapter contract without changing cognition or persistence ownership.
4. **Desktop adapter:** add a native shell that connects to the same host and
   runtime rather than embedding another AGI instance.
5. **Browser adapter:** implement a real local service with explicit loopback
   binding, authentication/CSRF protections as appropriate, bounded requests,
   and a browser client. Do not expose a listener by default.
6. **Conformance and parity:** run the same interaction and persistence
   contract tests against each adapter and verify that switching interfaces
   does not fork or reset canonical state.

## Invariants

- One canonical runtime per application process.
- One owner for each persistent store and lifecycle transition.
- Interfaces are optional; the core does not depend on a GUI toolkit or web
  framework.
- Headless operation remains possible for automation and deployment.
- No adapter may silently elevate capabilities or change objectives.
- Unsupported interfaces must fail clearly rather than simulate success.
- Retired experimental switches are rejected explicitly; short options are
  reserved for future stable, documented meanings.

## Verification expectations

The launch command parser has focused tests for plain-status launch, one-shot commands, explicit
runtime modes, compatibility syntax, nested command dispatch, invalid and
conflicting options, retired switches, and explicit rejection of unsupported
background/module-management commands. The application smoke tests continue
to cover runtime startup and persistence. The full project
test suite and Windows build should be run before merging. Later adapter work
must add shared conformance tests before an adapter is classified as supported.
