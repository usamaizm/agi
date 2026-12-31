# Best practices audit (2026-12-29, main `b2fc198`)

Measured, not aspirational. Counts from the tree at the baseline above.

## Already strong

- `-std=c11 -Wall -Wextra -Wpedantic -Werror -O2` on every compile.
- `.clang-format` + `.editorconfig` present; no tabs in C sources.
- Include guards on all headers (`x_macros.h` is intentionally guardless:
  it errors unless `MODULE_ENTRY` is defined).
- Fail-closed handlers, counted abstention, generated-file freshness gates
  (`check-source-manifest`, `check-self-containment`).

## Findings, ranked

1. **Duplicate test entry (fixed in this change).** `TEST_BINS` listed
   `tests/test_interface_handlers` twice: 134 entries, 133 unique — one
   test ran twice, suite looked one test larger than it is. Removed, and
   `build_support/check_test_bins.py` (wired into `make test` as
   `check-test-bins`) now fails on duplicates or missing test sources.
2. **Unbounded string copies.** 1,174 `strcpy` call sites in 184 files.
   Most copy into fixed fields from bounded sources, but nothing enforces
   that. Slice: replace with a bounded copy helper cluster by cluster,
   starting with externally influenced input (`ai.c`, language, io).
3. **Warning coverage gaps.** No `-Wshadow`, `-Wconversion`,
   `-Wformat=2`, or `-Wstrict-prototypes`. Slice: enable one at a time,
   fix fallout, keep `-Werror`; never blanket-suppress.
4. **Format drift.** 501 lines over the 100-column limit, 37 files with
   trailing whitespace, 37 without a final newline; no CI format check.
   Slice: `clang-format --dry-run` gate on changed files first, then a
   one-time reformat commit separate from behavior changes.
5. **Makefile complexity.** 632 lines, longest line 3,545 chars; test
   rules recompile ~200 sources per binary instead of reusing objects.
   Slice: link tests against built objects / `libagi.a` (also the
   biggest contributor speed win).
6. **Complexity hotspots.** `harness.c` 2,433 lines, `cognition.c`
   2,412, `knowledge_graph.c` 1,131, `main.c` 1,088. Slice: split by
   responsibility behind existing headers, no behavior change.
7. **Nondeterminism.** `rand()`/`srand(time(NULL))` in `curiosity.c`,
   `episodic_memory.c`, `evolve.c`, `inference.c`, `language.c`.
   Slice: seeded deterministic PRNG with explicit seed state.
8. **Headerless sources.** `interconnect_bus.c` and `self_improvement.c`
   have no matching `.h`. Slice: add headers or fold into owners.
9. **Root sprawl.** 705 source/header files and 22 Markdown files flat in
   the root. Slice: documented layout map first; move only with build
   support updated in the same change.
10. **Stale markers.** 11 TODO/FIXME/XXX/HACK in C sources; triage into
    issues or delete.

## Rules for fix slices

- One ranked item per change; no behavior change mixed with reformat.
- Every slice: focused test first, full build `-Werror` clean, exact
  commands reported. Never claim an unrun check passed.
