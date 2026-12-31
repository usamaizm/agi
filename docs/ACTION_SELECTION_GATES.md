# Action selection safety/ethics gates

`action_selection` picks the best-scoring candidate only through
two caller-supplied gates; with no gates installed it abstains
(counted) and never defaults to an action. `action_selection_gates`
wires the existing policy modules into that interface:

- **Safety gate** (`safety.c`): refuses on missing state, disabled
  safety policy (policy-off is not approval), non-finite or
  over-cap candidate risk, or a `safety_check` block
  (`self_modify` / `network` / `file_write` without permission,
  change cap exceeded). Blocks record violations as usual.
- **Ethics gate** (`ethics.c`): refuses on missing state, when no
  recorded principle matches the action (a neutral ethics score is
  not endorsement), on corrupt matching weights, or when the
  evaluated score does not exceed the configured floor. Matching
  uses `ethics_evaluate`'s rule: principle text contains the
  action name.

Install with `action_selection_gates_install` (caller-owned
contexts and states) or
`action_selection_gates_install_module_states` (process-wide
safety/ethics states; explicit `max_risk` and `score_floor`, never
silently widened). Gate contexts count allows and each refusal
reason.

## Limits

- Selection is a decision record only. Nothing is executed, and
  passing both gates is not execution approval: an executor such
  as the action gateway must apply its own checks.
- `action_selection` is carried here as an unregistered substrate
  (like `action_gateway`); registry/harness installation arrives
  with the integrated module set, at which point the harness
  should install these gates instead of leaving selection
  gate-less. Until then there is no production caller, and the
  module-state ethics table starts empty, so ethics refuses
  everything until principles are recorded through existing paths.
- Morals (`morals.c`) is not consulted by this adapter.
- Ethics matching is substring-based and principles are
  producer-reported; this is a fail-closed wiring of existing
  policy, not a claim of moral reasoning.

Verified by `tests/test_action_selection_gates.c`: selection
through both gates, policy/risk/disabled safety refusals,
no-principle/corrupt-weight/score-floor ethics refusals, no-gate
abstention, and invalid-install rejection.
