# Format hygiene

The tree enforces the format rules it already declares, so cleanup
does not drift back in one trailing space at a time.

## Rules and where they come from

| Rule | Source | Enforcement |
| --- | --- | --- |
| LF line endings | `.editorconfig` `end_of_line = lf` | Absolute |
| Final newline in every text file | `.editorconfig` `insert_final_newline` | Absolute |
| No trailing whitespace | `.editorconfig` `trim_trailing_whitespace` | Absolute, except Markdown |
| Lines at most 100 columns in `.c`, `.h`, `.py` | `.clang-format` `ColumnLimit: 100` | Baseline ratchet |

Markdown is exempt from the trailing-whitespace rule because
`.editorconfig` sets `trim_trailing_whitespace = false` for `*.md`:
trailing spaces are a hard line break there. Generated files
(`.inc`, `.json`, Markdown tables) are exempt from the line-length
rule because their width is not hand-maintained; fix their generators
instead. Binary files are skipped.

## The long-line ratchet

At adoption the tree carried 605 lines over 100 columns in 218
`.c`/`.h`/`.py` files. Reflowing all of them in one change would
bury real diffs, so `build_support/format_hygiene_baseline.json`
records the per-file count and the gate fails only when a file gains
long lines or a new file arrives with any. Wrapping existing long
lines always passes; run

```sh
python3 build_support/check_format_hygiene.py --write-baseline
```

afterwards to lock the improvement in. Raising a baseline count to
make a change pass defeats the ratchet: wrap the new lines instead.

## Running the gate

`make check-format-hygiene` runs the checker directly. It is also a
prerequisite of `make all` and `make test`, so CI enforces it through
the existing make targets with no workflow change.
`tests/test_format_hygiene.py` proves each rule actually fails on a
violating fixture and that the exemptions pass.

This gate is hygiene, not formatting: it never rewrites code layout,
so it cannot fight `.clang-format`. Indentation, brace style, and
include order remain `.clang-format` territory and are not gated here.
