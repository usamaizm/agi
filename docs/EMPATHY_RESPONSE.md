# Empathy response planning

`empathy_response.c/.h` plans an empathic response from a
caller-asserted appraisal of the *other* agent or person. It follows
the line in [Cognition upgrade](COGNITION_UPGRADE.md): empathy is
simulation with self–other tagging. The simulated appraisal is
reported with its confidence, never merged into this system's own
affect state (`emotion.c` is untouched), and never phrased as the
system's own feeling.

## Contract

- Input: simulated valence (−1..1), arousal, distress, need for
  help, appraisal confidence (each 0..1), an evidence count, and
  context flags (grief, danger, help asked, celebration, wants
  space) supplied from observed evidence only.
- Output: a stance (abstain/clarify, acknowledge, acknowledge
  mixed, support, celebrate, practical help, give space, safety
  first), permitted actions, bounded intensity (0..900 milli,
  scaled by confidence, never full), and the simulated appraisal
  echoed for tagged phrasing.
- Guardrails in every plan: self–other tagged, no claim of feeling,
  no diagnosis, no fabricated shared history.
- Safety outranks abstention, wants-space, and celebration; severe
  distress with signalled need also routes to safety first.
  Wants-space outranks support and celebration, never safety.
- Weak confidence (< 0.35) or zero evidence abstains to
  listen-and-ask; it asserts nothing about how the other feels.
- Mixed signals (strong positive valence with strong distress) are
  acknowledged as mixed, never averaged away.
- Help is offered in support stance only when need is signalled;
  grief alone gets reflection and listening, not an unsolicited fix.
- Fail-closed: NULL, non-finite, out-of-range, or unknown-flag
  inputs are rejected with the output untouched.

## Honest limits

Infrastructure beside `platonic`/`knowledge_base`: not a registered
module, no production caller yet, no generated prose, and no claim
that the system feels empathy. Appraisal signals are
caller-asserted; this slice checks their form and plans the
response, it does not verify the appraisal against the other.
Wiring into cognition's ask path, with phrasing that keeps the
simulation tag visible, is a later slice.
