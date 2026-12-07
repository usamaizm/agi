# Evidence, decision, and governance primitives

This change adds four bounded caller-owned APIs:

- **Hypothesis engine** stores explicit statements and source-labelled supporting
  or refuting evidence. It reports whether the current record is open, supported,
  refuted, or mixed. Weights are caller-supplied and are not calibrated
  probabilities; this is not an automated scientific discovery system.
- **Decision engine** ranks named alternatives using caller-supplied normalized
  criterion values and positive weights. Missing criteria are excluded from an
  individual recommendation's weighted average. This is a transparent scoring
  aid, not an autonomous policy or utility learner.
- **Approval manager** requires distinct approvers other than the requester,
  supports multi-party approval, explicit rejection, and expiry. It records
  authorization decisions only; it does not execute the requested action or
  enforce approval at operation sites.
- **Artifact integrity** stores caller-supplied opaque digest strings, versions
  them, and compares observations. It does not calculate cryptographic hashes,
  authenticate the manifest, or protect it from tampering. Integrators must use
  a trusted cryptographic implementation and protected storage.

All APIs have fixed capacities, reject overflow, and perform no external I/O.
No module treats absence of evidence as proof, invents measurements, or takes
actions on the user's behalf.
