# Unified application entry point

## Purpose

AGI should have one application host and one canonical runtime, with user
interfaces treated as replaceable adapters. A user should not need to know
which internal loop or subsystem implements a conversation.

The first entry-point change makes the interactive terminal interface the
default launch and gives runtime modes explicit names. It is
an incremental foundation, not a claim that every planned interface exists.

## Current launch contract

| Command | Current behavior |
|---|---|
| `agi` / `agi chat` | Start the interactive terminal interface |
| `agi run --mode terminal` | Explicitly start the terminal interface |
| `agi run --mode reactor` | Run the event-driven reactor without a prompt |
| `agi run --mode autonomous` | Run the autonomous demonstration interaction |
| `agi help [command [subcommand]]` | Print root or command-specific help |
| `agi version` | Print the application version |
| `agi status` / `agi doctor` | Read-only status and capability diagnostics |
| `agi modules list` | List module identifiers compiled into this build |\n| `agi modules count` | Print the count of compiled module identifiers |
| `agi models list` | Report the active provider; no model catalog exists yet |
| `agi config show` | Show supported launch configuration |\n| `agi config validate` | Validate supported environment configuration (same checks as `doctor`) |\n| `agi completion <bash|zsh|fish>` | Print shell completion definitions |
| `agi integrations list` | Report integration support status |
| `agi --mode <mode>` | Compatibility alias for the first-generation launch syntax |

The Windows executable follows the same contract (for example,
`agi.exe --mode terminal`). The default mode is terminal so a fresh launch
is immediately useful. Automation and service-style callers should select a
mode explicitly rather than depend on an interactive default.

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
existing terminal REPL remains the interactive adapter and has not yet been
extracted behind a formal versioned adapter contract. The current reactor mode is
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

1. **Single host and predictable launch:** default to terminal interaction,
   parse named modes and registered commands, and route runtime modes through
   one startup/persistence/shutdown lifecycle. Retire the experimental `-i`
   and `-a` switches outright; do not reassign them.
2. **Adapter contract:** define typed requests, responses, events, lifecycle,
   cancellation, capabilities, and error semantics independent of terminal IO.
3. **Terminal adapter migration:** move REPL presentation and command parsing
   behind the adapter contract without changing cognition or persistence
   ownership.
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

The launch command parser has focused tests for default/chat launch, explicit
runtime modes, compatibility syntax, nested command dispatch, invalid and
conflicting options, retired switches, and explicit rejection of unsupported
background/module-management commands. The application smoke tests continue
to cover runtime startup and persistence. The full project
test suite and Windows build should be run before merging. Later adapter work
must add shared conformance tests before an adapter is classified as supported.
