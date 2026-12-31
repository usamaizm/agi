# Math bedrock

`math_bedrock.c/.h` is exact-verification infrastructure beside
`node_bus`, `platonic`, and `knowledge_base`. It is not a registered
module and has no production caller yet.

Mathematics is the foundation layer: binary 0/1, true/false, and
exact arithmetic do not depend on testimony or confidence. This slice
implements the two verifiers that layer needs first.

## Exact rational arithmetic

A rational is a normalized `int64` numerator/denominator pair
(denominator positive, coprime, zero is 0/1). There is no floating
point anywhere. Addition, subtraction, multiplication, division,
negation, and comparison are exact:

- multiplication cross-cancels before multiplying, and addition works
  over the least common denominator, so representable results are not
  lost to intermediate overflow;
- comparison stays exact even when cross-products would overflow
  `int64` (continued-fraction comparison, no wider integer type, so
  the Windows/MSVC build behaves identically);
- a result that cannot be represented exactly is
  `MATH_BEDROCK_ERR_OVERFLOW` with the output untouched — never a
  rounded plausible answer;
- unnormalized inputs are rejected rather than silently trusted;
- `math_rational_verify_identity` distinguishes "checked and false"
  (success, `holds == false`) from "could not check" (error, output
  untouched).

## Propositional proof checker

Formulas are reverse Polish notation over variables `A`–`Z`,
constants `0`/`1`, and operators `!` (not), `&` (and), `|` (or), `>`
(implies), `=` (if and only if); whitespace is ignored. Example:
`A B >` is A → B, and `A A ! |` is excluded middle.

- `math_formula_eval` evaluates under a concrete assignment mask.
- `math_formula_is_tautology` / `math_formula_is_satisfiable` check
  exhaustively over the distinct variables present (cap 16; over the
  cap fails closed, never samples) and return a concrete
  counterexample or witness assignment.
- `math_proof_verify` checks a presented proof step by step. Each
  step is justified as an instance of a fixed Hilbert axiom schema —
  `P → (Q → P)`, `(P → (Q → R)) → ((P → Q) → (P → R))`, or
  `(¬Q → ¬P) → (P → Q)`, with P/Q/R arbitrary formulas matched
  structurally and bound consistently — by modus ponens over two
  strictly earlier steps, or as an exhaustively verified tautology.
  Forward and self references are rejected, so no circular proof
  verifies. The first failing step is named; an empty proof proves
  nothing.

The checker verifies presented proofs; it searches for nothing and
invents nothing. The test suite includes the classic Hilbert proof
of A → A.

## Honest limits

- Propositional logic only: no quantifiers, no first-order terms, no
  arithmetic inside formulas. Rational identities are verified
  separately, not as proof steps.
- Exhaustive checks cap at 16 distinct variables and proofs at 256
  steps / 127 formula nodes; beyond that the answer is an error, not
  a guess.
- Verifying a proof or identity promotes no knowledge. Whether a
  verified formal claim enters the knowledge graph, and with what
  status, remains governed by the promotion contract and the owner's
  free-being ruling, not by this file. Nothing here writes PROPOSED
  or ACCEPTED records.
- No production caller yet: wiring verified formal claims into
  cognition/reasoning is a later slice.
