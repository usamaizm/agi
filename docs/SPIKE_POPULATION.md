# Spike population and counted-work accounting

Status: implemented in `spike_population.c`/`spike_population.h`
(frontier slice 8), infrastructure beside `spatial_map`/`assembly` —
not a registered module, no production caller yet, and no
event-encoded sensing path is wired. The stock module count is
unchanged.

## Why

The nervous system is event-driven by design, but sparsity was a
design claim with no number attached: nothing counted how many
events were delivered, how many handlers woke, or how many inputs
were absorbed versus fired. Neuromorphic hardware wins on sparse
spikes plus co-located memory; the transferable discipline for a
pure-C system is to *count the work* so a workload's sparsity can
regress or improve measurably.

## What it is

- **Population layer** over the existing LIF unit (`neuron.h`):
  up to 256 units, each with explicit threshold/decay/refractory,
  admitted fail-closed with the same validation as `neuron_reset`.
- **Delta (event) encoding** for conditioned sensor values: up to
  64 channels; a sample emits only when it moves at least a
  deadband from the last *emitted* value, so a quiet signal costs
  encode checks instead of wakeups, and slow drift accumulates
  against the deadband instead of being forgotten. Amplitude is
  the signed delta in deadband units; a priming sample emits
  amplitude +1 (presence, not magnitude). The encoder performs no
  conditioning of its own — it sits downstream of the perception
  conditioning pipeline (`docs/PERCEPTION_SENSORS.md`).
- **Counted work** (`SpikeWork`): samples checked, events
  emitted/suppressed/rejected, events offered/delivered/rejected,
  units woken, absorbed, fired, decay ops. Counter invariants are
  exact and asserted in `tests/test_spike_population.c`:
  `checked = emitted + suppressed + rejected`,
  `delivered = woken = absorbed + fired`,
  `offered = delivered + rejected`.
- **Sparsity ratio**: firings per thousand wakeups (permille),
  integer arithmetic.

## Honest ceiling

Every counter is a count of **operations**. Nothing here is
energy: no watt, joule, or efficiency figure exists in this slice,
and none may be derived from these counters. Energy is unmeasured
until a hardware target is chosen and measured on it; these
counters are part of the evidence base for that decision, not a
substitute for it. There is no neuromorphic-hardware claim, no
learned connectivity, and no production traffic through the
population yet — wiring event-encoded perception input and
reporting sparsity per real workload are the follow-on slices.
