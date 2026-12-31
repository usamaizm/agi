# Emergence population from real records

`emergence_population.c/.h` populates the emergence-RSI percolation
sweep (`emergence_rsi.c/.h`) from records the running system
actually produced, instead of a synthetic caller-supplied graph:

- **Nodes** are the assembly store's registered components
  (declared-route endpoints plus adopted stock nodes, as fed by the
  harness). The report retains id → name mapping so a candidate
  seed's member ids resolve back to modules.
- **Edges** are assembly bonds. Activation threshold derives from
  the bond record: strength, evidence-class count, and state
  (STABLE earlier, WEAKENING later). PROVISIONAL bonds enter as
  weak interactions only; inclusion confers no authority.
- **Route learning** contributes learned, allowed router rules:
  a rule with no bond adds an edge (threshold falls with
  declaration refcount); a rule over an existing bond strengthens
  it. Denied, advisory, explicit-policy, self, and
  unknown-endpoint rules are skipped and counted in the report —
  no node is invented for an unknown endpoint.

Node gain is a derived statistic of the record (stable degree,
other degree, observed exchange successes, seed status), capped
per mille. It is not measured capability and must not be quoted
as such; it only weights the sweep's continuous score.

## Gates

Candidate only, gates constant: the report and any seed always
carry `requires_sandbox = 1`, `requires_heldout = 1`,
`promotes = 0`, `knowledge_accepted = 0`. Emergence proposes,
gates dispose: a candidate may seed an ordinary RSI-loop
proposal, which must pass sandbox and held-out evaluation like
any other. Nothing here promotes code or accepts knowledge;
PROPOSED → ACCEPTED remains gated on the owner's free-being
ruling. No emergence is claimed: the sweep reports a crossover
candidate against continuous metrics, a threshold twin, and a
shuffled null (the Schaeffer control).

## Honest limits

- No production caller yet: the harness assembly store and router
  state are not yet fed into a sweep at runtime.
- Bond strength/evidence reflect declared structure and observed
  exchanges so far, which are sparse; thresholds inherit that
  sparsity.
- Gain weights are a defined statistic, not fitness evidence.
