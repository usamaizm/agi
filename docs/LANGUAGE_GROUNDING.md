# Language Grounding

Status: implemented and unit-tested (`language_grounding.c`/`.h`,
`tests/test_language_grounding.c`); infrastructure beside
`platonic`/`node_bus`/`knowledge_base`, not a registered module, no
production caller yet. This document describes only what the code does.

## Idea

A word means what it is bound to. Language grounding binds surface
forms — words and short phrases — to referents elsewhere in the system:
concepts, modules, capabilities, places, objects, actions. A binding
is a claim, so it follows the same epistemic rule as the knowledge
graph: taught or observed bindings enter as PROPOSED, and no single
signal grounds one.

## What is implemented

- **Bindings** (`lg_teach`): normalized surface form (ASCII lowercase,
  whitespace collapsed, edge punctuation stripped; non-ASCII and
  empty/oversize input rejected) bound to a referent with a kind, one
  evidence class, and up to four context tags. Duplicate
  surface+referent pairs are rejected, a kind change on the same pair
  is a conflict, and state is untouched on any failure.
- **Evidence classes**: definitional, ostensive (pointing/sensor
  presence), contextual, operational (successful use), cross-modal,
  and self (self_map/self_model). **GROUNDED requires at least two
  independent classes**; repeating one class never counts twice.
  Failed uses exceeding successes demote a grounded binding back to
  PROPOSED; successes restore it.
- **Resolution abstains** (`lg_resolve`): an unknown surface resolves
  to nothing — never an invented referent. A homonym (one surface,
  several referents, e.g. "bank") is AMBIGUOUS unless caller-supplied
  context tags match exactly one candidate best with non-zero overlap;
  ties and zero overlap abstain. Synonyms (several surfaces, one
  referent) are ordinary and countable (`lg_synonym_count`).
  Accounting invariant: `queries == resolved + ambiguous + unknown`.
- **Phrase grounding** (`lg_ground_phrase`): greedy longest match
  (up to four words per form) over live bindings, so "river bank"
  wins over "bank" alone. Unknown tokens and ambiguous forms are
  items in the result, counted, never silently skipped or guessed.
  Pure-punctuation tokens are invalid input, not dropped.
- **Retraction is retained**: a retracted binding is excluded from
  resolution and re-teaching it does not un-retract it, matching the
  knowledge-graph rule.

## Verification

`tests/test_language_grounding.c` pins normalization, PROPOSED entry,
repeat-class non-grounding, two-class grounding, homonym abstention
and context disambiguation (including tie and zero-overlap
abstention), unknown abstention, the accounting invariant,
failure demotion and success restoration, synonyms, longest-match
phrase grounding with counted unknowns, invalid-phrase output
untouched, and retained retraction.

## Limits

- Evidence is caller-asserted: the module checks class independence,
  not whether the pointing or definition was truthful.
- ASCII surface forms only; no morphology, stemming, or embeddings —
  platonic alignment is the geometric counterpart, not wired here.
- No production caller: cognition/language do not consult the lexicon
  yet, and grounding a word promotes no knowledge-graph assertion.
  Wiring a caller is follow-up work and must keep the abstention
  rule — an ungrounded or ambiguous word is reported, not guessed.
