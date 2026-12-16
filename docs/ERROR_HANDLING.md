# Error handling convention

Status: tranche 1 (2026-12-05). Applies to the supported core (the interactive
kernel entry point and the tested knowledge-graph core). Experimental
modules adopt it as they are touched; see "Rollout" below.

## The one status type

All fallible operations in the supported core return `agi_status`
(`error.h`):

| Value | Meaning |
|---|---|
| `AGI_OK` (0) | Success. |
| `AGI_ERR_INVALID` | Bad argument: NULL, empty, or out of range. |
| `AGI_ERR_NOMEM` | An allocation failed. |
| `AGI_ERR_IO` | File open/read/write/close failed, or on-disk data is truncated/corrupt. |
| `AGI_ERR_NOT_FOUND` | The requested item does not exist. |
| `AGI_ERR_FULL` | A fixed capacity is exhausted. |
| `AGI_ERR_STATE` | Called in the wrong state (e.g. before initialization). |

Rules:

- A function that can fail returns `agi_status`. `void` is only for
  operations that cannot fail (pure state updates, getters, cleanup of
  already-valid state).
- A missing state file on first run is **not** an error: load functions
  return `AGI_OK` with an empty store. A file that exists but cannot be
  parsed is `AGI_ERR_IO`.
- Partial progress is reported honestly: if some records loaded before a
  truncation, the function keeps them and returns the error status. It never
  reports `AGI_OK` for a partial load or save.
- Save functions check every write **and** the final `fclose` (a failed close
  can mean buffered data never reached disk).

## Caller obligations

- Callers must check the return value. Ignoring a status is a bug unless the
  call site documents why the result cannot matter (e.g. best-effort startup
  loads, where a missing file is expected).
- Report failures with `AGI_REPORT(status, "context")`, which prints one
  consistent line to stderr and returns the status unchanged:

  ```
  [AGI-ERROR] ltm_close: saving long-term memory: AGI_ERR_IO (long_term_memory.c:118)
  ```

- Report at the layer that decides what to do about the failure, not at every
  layer it passes through. Library-style functions return status silently;
  the caller that gives up, retries, or degrades reports it once.
- User-facing command handlers (e.g. `save`/`load` in `main.c`) aggregate the
  per-store results and print one summary line.

## Legacy int APIs

Older APIs return `int` with `0` = success and `-1` = failure
(`knowledge_save`/`knowledge_load`, `memory_save`/`memory_load`, the `kg_*`
core, `port_*`, `kernel_*`). They map onto the convention as
`0` → `AGI_OK`, `-1` → "some error". They are conformant enough to keep for
now and migrate to `agi_status` when next touched; new code must use
`agi_status`. A few APIs document richer int semantics (`kg_load` returns
1/0/-1; `agi_model_generate` returns 1/0/-1) — those keep their documented
contract until their own migration.

## What tranche 1 changed

- The convention lives in `error.h` (originally a standalone
  `agi_error.h` in tranche 1; consolidated into the error module
  2026-12-05): the `agi_status` enum, `agi_status_str`, and the
  `AGI_REPORT` reporting helper (still header-only, so test binaries
  that link individual `.c` files need no build changes).
- `ltm_init` / `ltm_save` (long_term_memory): `void` → `agi_status`; every
  `fwrite` and the `fclose` are now checked; a truncated/corrupt store file
  is `AGI_ERR_IO` instead of silently empty.
- `semantic_web_init` / `semantic_web_save`: `void` → `agi_status`; every
  `fprintf` and the `fclose` are checked. All six former fire-and-forget
  callers (ecc, inference ×3, language cleanup) now report failures.
- Init path: `module_registry_init_by_name` returns 0/-1 and
  `module_registry_init_all` returns the count of registered modules with no
  initializer, reporting each by name. Previously a registered module with
  no entry in the init chain was silently never initialized. `init.c`
  reports the count and continues (behavior preserved; visibility added).
- `module_init(NULL)` is reported instead of silently ignored.

Behavior is otherwise unchanged: no output strings changed on the success
path, and the new stderr lines appear only where a failure was previously
invisible.

## Rollout (later tranches)

- General memory persistence (`memory_save` / `memory_load`) is migrated in PR #177: typed `agi_status` results distinguish invalid input, missing files, allocation failure where reported, and I/O/corruption; v1/v2 file compatibility is preserved.
- Tranche 2: migrate the legacy int save/load APIs (`knowledge_*`,
  `memory_*`, working-memory/episodic/counterfactual stores) to
  `agi_status`, splitting `AGI_ERR_NOT_FOUND` (missing file) from
  `AGI_ERR_IO` (corrupt file) so startup loads can report real corruption
  without first-run noise. Convert `ModuleInit` to return `agi_status` so
  per-module init failure propagates instead of only being counted. Wire up
  the six registered modules that tranche 1's reporting exposed as having
  no initializer and no state lookup (`complaints`, `health`,
  `working_memory`, `counterfactual`, `theory_of_mind`, `autonomous`) —
  each init function gets read and verified before it runs for the first
  time. **Done 2026-12-06** (generated registry chains; all six init
  functions were read and verified safe first). Adoption at
  2026-12-06: 16 files use `agi_status`, 13 use `AGI_REPORT` — the
  legacy-API migration (issue #10) is mostly still owed.
- Tranche 3: sweep the remaining modules as they are fleshed out — every
  module that gains real behavior adopts the convention in the same change.
