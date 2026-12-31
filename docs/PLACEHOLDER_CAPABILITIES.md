# Placeholder capabilities: unavailable, with reasons

Eighteen registered modules name an external capability this code
does not implement: `hearing`, `http`, `https`, `i2p`, `internet`,
`ip`, `ipv4`, `ipv6`, `motor`, `network`, `networks`, `p2p`,
`server`, `socket`, `sockets`, `speech`, `tcp`, `vision`
(classification: [MODULE_MATURITY.md](../MODULE_MATURITY.md),
`placeholder`).

No microphone, camera, synthesiser, actuator, or network stack is
run by these modules. What exists is local bookkeeping only:
producer-reported descriptors recorded exactly, labels stored,
in-memory plans advanced. A handler accepting a report is not a
backend, and no report may be read as a detection, connection, or
actuation that happened here.

## Reporting contract

`placeholder_capability.h` is the single table that says so, per
module: the named capability, why it is unavailable, the exact
scope of the local bookkeeping, and the status operation APIs
return (`-2`, the per-module `*_ERR_UNSUPPORTED`, where an
operation API exists; `0` where there is bookkeeping only and no
operation to refuse — `ip`, `motor`, `speech`).

- `placeholder_capability_count/at/find/unavailable` expose the
  table; entries are sorted by module name.
- `agi doctor` prints one `NOT AVAILABLE` line per entry with its
  reason and local scope.
- `tests/test_unavailable_integrations.c` probes representative
  operation APIs against the table, so probe and handler agree:
  unsupported returns the recorded explicit status, never a
  simulated success.

## Removing an entry

Adding a real backend means removing the entry in the same change
that wires the backend, its handler, and its tests — never before.
Until then the honest answer is unavailable-with-reason, and any
surface that needs the capability must abstain or degrade out
loud, not fabricate.
