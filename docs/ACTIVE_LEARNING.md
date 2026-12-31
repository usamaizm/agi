# Active learning and experiment runner

Two registered modules close the curiosity loop: decide what is
worth testing, test it under a criterion fixed in advance, and
record the result as evidence — never as accepted fact.

## Where this sits

- `curiosity` owns the exploration drive and the UCB policy over
  words. It does not choose which uncertain claim to test.
- `active_learning` is that choice layer: acquisition ranking
  over candidate claims.
- `experiments` is a ledger of draft records with baseline and
  candidate scores and snapshot rollback. It runs nothing.
- `experiment_runner` is the bounded lifecycle that ledger was
  missing, and can attach its runs to the ledger.

## active_learning

A candidate is a subject/predicate/object claim with a current
belief probability in (0,1), a caller-assessed value in (0,10],
and a caller-assessed cost in [0,1000]. The table holds at most
64 candidates; duplicate live triples reject.

Acquisition score:

```
score = value * H(belief) / (1 + cost)
```

`H` is binary entropy in bits, so expected information gain is
highest at belief 0.5 and near zero for claims already settled
either way. Ranking is deterministic (score descending, then
lower cost, then lower id). `active_learning_select_next` picks
the best open candidate that clears a caller-set score bar and
fits a caller-set cost budget; when nothing qualifies it
**abstains and counts the abstention** rather than lowering the
bar or overspending.

Candidates can be seeded from the knowledge graph
(`active_learning_seed_from_knowledge_graph`): only `PROPOSED`
and `DISPUTED` assertions are seeded, with belief starting at
the assertion confidence. `ACCEPTED` claims need no test and
`RETRACTED` claims are settled history, so neither is seeded.
Seeding writes nothing to the graph and dedupes by assertion id.

A scored outcome (`active_learning_record_outcome`) folds into
the belief by Bayes' rule, given the observation channel's
reliability in (0.5, 1]. A channel no better than chance is
rejected — it carries no information. Realized gain is
KL(posterior ‖ prior) in bits; a posterior leaving [0.05, 0.95]
resolves the candidate. The realized gain is reported to
curiosity through `curiosity_record_outcome`, the only path by
which a scalar reward reaches the UCB policy: the reward is the
measured information gained, not the outcome's polarity, because
learning a claim is false is worth as much as learning it true.

## experiment_runner

A run is proposed with its criterion fixed **before** any trial:
minimum trials, maximum trials (at most 10000), and the
success-rate threshold. The lifecycle is
`PROPOSED → RUNNING → CONCLUDED` (or `ABORTED`); every other
transition rejects, trials beyond the registered maximum reject,
and conclusion happens exactly once.

The verdict compares the Wilson score interval (95%) of the
observed success rate with the pre-registered threshold:

| Verdict | Condition |
|---|---|
| `SUPPORTED` | interval lower bound ≥ threshold |
| `REFUTED` | interval upper bound < threshold |
| `INCONCLUSIVE` | otherwise, including fewer than `min_trials` |

Too few trials is inconclusive however lopsided the early
results look — no optional stopping. Inconclusive is a counted
abstention and writes no assertion.

A supported or refuted verdict writes exactly one assertion to
the knowledge graph, always **`PROPOSED`** (refuted as the
polarity twin `NOT <predicate>`), category empirical, source
`SRC_LEARNING`, method and run id in the provenance, confidence
from the Beta(1,1) posterior. Nothing in either module accepts
or promotes knowledge; promotion remains gated on the
free-being ruling. Knowledge is gained through truth: an
experiment result is evidence for a proposal, never an
assertion of fact.

Integration points, all optional and explicit:

- `experiment_runner_propose_from_candidate` copies an
  active-learning candidate's triple and marks it selected;
  conclusion folds the verdict back into the candidate's belief
  with reliability derived from the Wilson interval width.
- `experiment_runner_attach_ledger` creates an `experiments`
  draft for the run; conclusion completes it with the observed
  rate.

## Messages

Both modules install typed local `MSG_REQUEST` command handlers
in the harness (active-learning cluster, separate readiness).
Remote-origin commands reject. `active_learning` accepts
add/select/outcome commands; `experiment_runner` accepts
start/trial/conclude/abort by run id (proposing carries a full
hypothesis and stays an API call). Unknown ops and malformed
payloads reject with state untouched.

## Honest limits

- No production caller yet drives selection or trials on its
  own: candidates, values, costs, and trial outcomes are
  caller-supplied. The modules decide and record; they do not
  sense, act, or fabricate outcomes.
- Belief, value, and cost are caller assessments, not measured
  quantities; ranking quality is bounded by their honesty.
- State is in-memory only; nothing persists across restarts.
- The Wilson interval assumes independent Bernoulli trials;
  correlated trials would overstate the evidence.
