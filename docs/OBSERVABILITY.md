# Observability

`observability.c/.h` is the unified observability surface (lane BH):
one truthful place for subsystems to record what happened, instead of
each module inventing its own counters and logs. It sits beside
`node_bus`, `platonic`, `rsi_loop`, and `knowledge_base` as
infrastructure — not a registered module, and with **no production
caller yet**. Nothing here claims the running system is observed;
that arrives when producers are wired to it.

## What it provides

- **Structured event ring** (512 retained): monotonic sequence
  numbers starting at 1 and never reused, caller-supplied monotonic
  tick (regression rejects), severity (`DEBUG`…`CRITICAL`), source,
  producer code/value, and message. Overwriting the oldest event
  increments an exact `dropped` counter — loss is counted, never
  silent.
- **Query**: retained events by minimum severity, exact source, and
  `since_seq`, oldest first. The return value is the total matching,
  so truncation by a small output buffer is visible.
- **Counters and gauges** (128 named): kind is fixed at first use;
  mixing kinds, integer overflow, oversized names, and a full table
  reject with state untouched. Names are never truncated, so distinct
  names cannot silently collide.
- **Latency histogram**: exact bucket counts over bounds
  1/5/10/25/50/100/250/500/1000/5000/+inf ms, exact mean, and
  percentile *bucket upper bounds* — labelled as bounds, not exact
  percentiles.
- **Health summary**: emitted/retained/dropped, oldest/newest seq,
  per-severity counts, and error rate per mille — derived only from
  retained events, so it is honestly scoped to what the ring still
  holds.
- **Digest and CSV export**: FNV-1a over retained events and metrics
  (same history, same digest; not authentication) and a CSV export
  that reports the needed size and never writes a partial buffer.
  Free-text messages are omitted from CSV because they are not
  CSV-safe.

## Fail-closed rules

Bad severity, empty/oversized/comma-or-control-bearing text, tick
regression, kind mismatch, overflow, and invalid query arguments all
reject with state and outputs untouched.

## Limits and next slices

- No production caller: bus, gateway, cognition, and RSI producers
  are not wired yet; stock `telemetry`/`metrics`/`logging` modules
  are unchanged.
- In-memory only; no persistence, sampling, or remote export.
- Percentiles are bucket bounds; exact order statistics would need
  retained samples.

## Verification

`tests/test_observability.c` covers emit/query filters, visible
truncation, rejection atomicity, counter/gauge kind and overflow
rules, histogram mean/bounds, digest determinism, CSV sizing, and
ring overwrite accounting (`dropped` exact, sequence never reused).
