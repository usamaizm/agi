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
