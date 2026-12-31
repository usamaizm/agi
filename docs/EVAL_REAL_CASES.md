# Evaluation corpus cases (real, public domain)

Real cases on top of the [corpus machinery](EVAL_CORPUS.md),
beside the [synthetic seed cases](EVAL_CASES.md): four reasoning
families — logic, geometry, number, probability — each with 2
train, 1 dev, and 4 held-out cases (28 total). Every case is
registered with origin `real` and originates in a named
public-domain work: a published syllogism, theorem, problem, or
result, reworded rather than quoted, with the source's own
parameters and answer.

Each case carries auditable provenance in `eval_real_cases.c`:
source author, title, year, the public-domain basis (every work
predates 1930; most authors died centuries ago), and an adaptation
note stating what was changed. `eval_real_cases_validate()`
enforces complete provenance, unique ids/prompts, the
2/1/4 split per family, and the pre-1930 bound.
`eval_real_cases_provenance_at()` enumerates provenance without
prompt or expected answer, for audit.

`eval_real_cases_build()` registers the synthetic seed and the
real cases into one corpus and seals it: 8 families, 56 cases,
32 held-out (16 synthetic, 16 real), held-out digest pinned.
Access is purpose-gated through `eval_corpus_access`, so training
access to a held-out case is refused and counted as leakage.
`eval_real_cases_score_answer()` records exact-match outcomes for
held-out cases (1000/0 permille; NULL, empty, or `abstain` records
a counted abstention). The [RSI wiring](EVAL_WIRE.md) scores both
synthetic and real held-out cases.

## Sources

| Family | Works |
| --- | --- |
| logic | Aristotle, *Prior Analytics* (c. 350 BC); De Morgan, *Formal Logic* (1847); Boole, *Laws of Thought* (1854); Venn, *Symbolic Logic* (1881); Carroll, *Symbolic Logic* (1896) |
| geometry | Euclid, *Elements* (c. 300 BC); Archimedes, *Measurement of a Circle*, *On the Sphere and Cylinder* (c. 250–225 BC); Lobachevsky (1829); Dudeney, *The Canterbury Puzzles* (1907) |
| number | Euclid, *Elements*; Brahmagupta (628); Fibonacci, *Liber Abaci* (1202); Fermat (1640); Abel (1824); Dedekind (1888); Cantor (1891) |
| probability | Cardano, *Liber de Ludo Aleae* (1663); Pascal–Fermat correspondence (1654); Pascal (1665); Bernoulli, *Ars Conjectandi* (1713); de Moivre (1733); Bayes (1763); Laplace (1812) |

## Honest limits

- These are famous public cases. "Held-out" is split discipline
  inside this corpus, not secrecy: a candidate, or its training
  data, may have memorized them. Scores here establish **no
  generalization** and are not capability evidence.
- The set is small (16 real held-out), exact-match only, and
  skewed to classical mathematics and logic. It is a first real
  bar beside the synthetic seed, not a benchmark.
- Provenance records the basis for treating each work as public
  domain; prompts are reworded, so no source text is reproduced.
- Production caller: `agi eval run` ([EVAL_RUNNER.md](EVAL_RUNNER.md)).
  Knowledge promotion is untouched and
  remains gated on the free-being ruling.
