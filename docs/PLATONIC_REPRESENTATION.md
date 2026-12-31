# Platonic Representation Alignment

Status: implemented and unit-tested (`platonic.c`/`platonic.h`,
`tests/test_platonic.c`); production caller is the one-shot
`platonic check` synthetic-anchor self-check (Lane AI). This document
describes only what the code does.

## Idea

Different embedding spaces — different models, modules, or sensors — may
encode the same underlying concepts in different coordinate frames, the
"platonic representation" hypothesis. If so, the frames should be related
by an orthogonal transform (rotation/reflection), and concepts known in
one space should be recognizable, and even transplantable, in the other.

## What is implemented

- **Embedding spaces** (`PlatonicSpace`): keyed vectors up to
  `PLATONIC_MAX_DIM` (64) dimensions and `PLATONIC_MAX_KEYS` (256) keys,
  stored L2-normalized. Zero, non-finite, duplicate, and oversize-key
  inserts fail closed with no state change.
- **Orthogonal Procrustes alignment** (`platonic_align`): given anchor
  concepts present in both spaces, estimates the orthogonal transform
  minimizing squared anchor error, via the polar factor of `A^T B`
  (Newton iteration), and verifies orthogonality before returning.
  Requires at least `dim` anchors; too few, missing, duplicate, or
  degenerate (singular) anchors are rejected and the output is untouched.
  The missing directions are never invented.
- **Quality metric** (`PlatonicQuality`): mean and minimum anchor cosine
  after alignment plus RMS residual. The minimum is reported so one bad
  anchor cannot hide inside a good mean. Quality is measured, never
  assumed; a poor fit is reported as poor.
- **Key transplant** (`platonic_transplant`): inserts a source concept
  into the target space through the alignment, optionally gated on a
  caller-supplied minimum mean cosine. Absent keys, existing keys, and
  sub-threshold quality insert nothing.
- **Dark-memory probe** (`platonic_probe_dark`): aligns a source concept
  into the target frame and finds its nearest neighbour. Below the
  caller's cosine threshold the concept is *dark* in the target — known
  to the source, unrepresented in the target. The nearest neighbour and
  its cosine are still reported for inspection.

## Verification

`tests/test_platonic.c` builds a synthetic rotated space: deterministic
pseudo-random concept vectors in the source, the same concepts under a
known orthogonal transform (Givens rotations plus a reflection) in the
target, with some concepts withheld. It checks that alignment from 12
anchors recovers the transform on held-out concepts (cosine > 0.9999),
that withheld concepts probe dark and known concepts probe lit, that a
transplant makes a dark concept lit, that the quality gate refuses a
poor alignment, that degenerate anchors are singular, and that noisy
anchors lower the reported quality honestly.

## Limits

- Same dimension in both spaces; no dimension-changing maps.
- Anchors must be at least `dim` and span the space.
- Only caller is a synthetic self-check: nothing in cognition, memory,
  or the node bus consumes alignments yet. Wiring a real caller must
  keep the quality gate — a transplant is a claim about another mind's
  geometry, and it should only land when the fit earns it.

## Repository baseline for geometry research (issue #247 E1)

Baseline inspected: `main` at `892a2ab8b04ad0ce27e6399bdc9a81046929d198`.

- **Existing representation API:** `PlatonicSpace` stores keyed, L2-normalized
  `double` vectors with dimensions 1–64 and at most 256 keys. The alignment
  API estimates an orthogonal transform from shared anchors and reports mean
  cosine, minimum cosine, and RMS residual. Its only current callers are the
  unit test and the synthetic `platonic check` self-check; no cognition,
  memory, model-provider, or bus workflow supplies real learned
  representations to it.
- **Model boundary:** `model_provider.h` exposes a process-global text
  generation callback (conversation context + user input → text output).
  It has no tokenization, hidden-state, embedding, or activation-extraction
  interface. No production model is bundled or registered by default.
- **Other numeric substrate:** `tensor.h` provides fixed-size float
  Tensor2D/3D/4D containers and basic operations. It is not connected to a
  model forward pass or a learned representation export path.
- **Data and controls:** the Platonic unit test creates deterministic synthetic
  vectors and a known orthogonal transform. The core benchmark fixtures are
  synthetic task contracts, not embedding corpora. No versioned trained
  representation dataset, pretrained weights, or independent human-labelled
  anchor set was found in the inspected paths.
- **Evaluation infrastructure:** `benchmarks/run_suite.py` writes
  schema-validated experiment records and supports adapter-based cases, but
  no production adapters exist for the core suite. Its documented local
  harness requires POSIX `RLIMIT_AS`, uses per-case wall-time/address-space/
  output limits, and is explicitly not a filesystem/network/process sandbox.
  The repository CI includes deterministic evaluation-runner tests; that
  infrastructure does not provide a GPU allocation or a model embedding
  benchmark.
- **Available resource budget:** the benchmark runner's initial per-case
  limits are 2,000 ms, 64 MiB virtual address space, and 1 MiB input/output.
  These are harness guardrails, not measurements of a model's needs or a
  claim about resident memory. No model-training compute budget or hardware
  profile is defined for this experiment.

### E1 conclusion and E2 gate

E1 identifies a usable *alignment algorithm* and a deterministic synthetic
test path, but no real representation-producing system to probe. Therefore
E2 cannot yet make a claim about geometric structure in AGI's learned
representations. The next valid step is to add or identify a versioned,
reproducible source of actual activations/embeddings, pin its model and data
provenance, and compare trained representations against random/untrained
controls on fixed anchors and held-out concepts. Until then, synthetic
multi-seed tests validate the numerical alignment routine only.
