# Handler contracts

Every registered module handler declares its message contract in
[`build_support/handler_contracts.json`](../build_support/handler_contracts.json),
and [`build_support/check_handler_contracts.py`](../build_support/check_handler_contracts.py)
enforces the declaration against the handler source. The gate runs as
part of `make` and `make test` (`check-handler-contracts`); no CI
workflow file is edited for it.

## Contract vocabulary

| Kind | Wire type | Meaning |
|---|---|---|
| `notify` | `MSG_NOTIFY` | Fire-and-forget notice or report; no reply. |
| `command` | `MSG_REQUEST` | Ask the module to do something. Reply is `none`, or `response` for one acknowledgement. |
| `query` | `MSG_REQUEST` | Ask the module a question. Reply must be `response`. |
| `timer` | `MSG_TIMER` | Timer wakeup payload set by whoever armed the timer. |
| `observation` | `MSG_OBSERVATION` | Typed sensor observation (`Observation` payload). |
| `broadcast` | `MSG_BROADCAST` | Fan-out traffic. |
| `error` | `MSG_ERROR` | Failure notice. |

`reply: "response"` means exactly the [protocols](PROTOCOLS.md)
discipline: one `MSG_RESPONSE` back to the requester's port, echoing
the request's correlation id (`proto_respond`). `reply: "none"` means
the handler never responds.

`unknown: "absorb"` (default `"reject"`) marks the two handlers that
deliberately absorb undeclared message types without a handler
failure: `event_bus` and `working_memory`. Every other handler is
expected to reject undeclared types fail-closed.

## What the gate enforces

The checker fails the build when:

- a registered module ([MODULES.md](../MODULES.md)) has no declared
  contract, a contract names an unregistered module, or a contract is
  duplicated;
- the harness installs no handler for a registered module, installs
  one twice, or installs a different handler than declared;
- a declared handler has no definition in the root sources;
- the message types measured from `msg->type` comparisons in the
  handler body differ from the declared kinds — undeclared acceptance
  and stale declarations both fail;
- the handler body has no fail-closed reject path (null-message guard
  plus `return -1`);
- reply discipline drifts: a declared `response` reply the handler
  never sends, a response the contract does not declare, or a `query`
  without a `response` reply.

Acceptance is measured from `msg->type` comparisons, not from every
`MSG_*` token in the body: payload structs legitimately range-check
their own type fields, and `MSG_RESPONSE` in a body is reply emission,
not acceptance.

## Measured state at introduction

281/281 registered handlers declared (269 original plus the
12 new necessary modules). By kind: `notify` 269,
`command` 68 (handler tranches 1-9, new-module command handlers,
plus `goal`, `io`,
`safety`, `speech`, `working_memory`), `timer` 2
(`cognition`, `sensors`), `observation` 1
(`cognition`), `broadcast` 1 and `error`
1 (`event_bus`). 25 handlers declare a
`response` reply (correlated MSG_RESPONSE). No handler declares
`query` yet — the vocabulary exists so handler-deepening tranches
can claim it, and the gate then requires the reply.

## Honest ceiling

This is contract enforcement, not capability depth. A declared
`notify`-only contract says nothing about whether the handler does
real work or only records caller-asserted state; most handlers are
still state/validate-only, and deepening tranches are what change
that. What the gate guarantees is narrower and mechanical: the
declared surface is complete, current, fail-closed, and reply-honest,
and it cannot silently drift.

## Changing a contract

When a handler learns a new message kind, update its entry in
`handler_contracts.json` in the same change. The checker names the
module and the declared-vs-measured types when they disagree.
