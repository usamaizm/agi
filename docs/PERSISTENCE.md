# Persistence — what is saved, where, and when

Ground truth for durable state, verified against the code
(issue #18). If this document and the code disagree, the code
wins. All files are written to the process's working directory
unless noted.

## Stores wired into the application lifecycle

`save_all_stores()` in `main.c` is the single save path. It is
called by the interactive `save` command **and at shutdown**
(after both the reactor loop and the REPL exit), followed by
`module_registry_cleanup_all()` (every module's cleanup in
reverse registration order). Exception: `-a` mode returns via
`agi_entry_point` and does **not** pass through the shutdown
block, so `-a` sessions do not save on exit.

| Store | File | Format | Saved by | Loaded by |
|---|---|---|---|---|
| knowledge (taught facts) | `knowledge.dat` | text | `save_all_stores` | `knowledge_init` (at startup) |
| memory | `memory.dat` | binary | `save_all_stores` | startup (`main.c`) |
| working memory | `wm.dat` | text (`persistence.c`) | `save_all_stores` | startup (`main.c`) |
| episodic memory | `episodes.dat` | text (`persistence.c`) | `save_all_stores` | startup (`main.c`) |
| counterfactuals | `counterfactuals.dat` | text (`persistence.c`) | `save_all_stores` | startup (`main.c`) |
| long-term memory (ltm) | `ltm.dat` | binary | `save_all_stores` (`ltm_save`) | `ltm_init` (at startup) |
| semantic web | `semantic_web.dat` | text | **on every mutation** (5 call sites in `semantic_web.c`) | `semantic_web_init` |

Notes:

- The interactive `load` command reloads the first five stores
  (not ltm, not semantic web).
- Startup load failures are ignored (`(void)` casts in
  `main.c`): a missing or malformed file means starting empty,
  silently. `ltm` load is bounds-checked (truncated files are
  rejected — `tests/test_ltm_truncated.c`).
- `counterfactuals.dat` kept its pre-rename filename when the
  module became `counter_factual`, so existing saved data still
  loads.
- Saves are whole-file rewrites (not append, not atomic except
  where noted below). A crash mid-save can corrupt the file
  being written. `make clean` deletes all of the above plus
  `state.kb` (which nothing writes) and `agi_log.txt`.

## Stores with save/load code that is NOT wired in

| Store | Mechanism | State |
|---|---|---|
| knowledge graph (`kg_*`) | `kg_save`/`kg_load` (escaped text format, transactional load, atomic save) | Zero production callers in `main`. Wiring is draft PR #34's scope; do not document kg persistence as shipped until it lands. |
| calibration ledger | Optional append-only file via `calibration_set_persist_path()`; `calibration_load()` reads it back | No production caller sets a path → in-memory only. Append-only by design (never rewritten whole). |
| cognition (concepts/relations/hypotheses) | — | **Never persisted.** Every restart starts cognition empty. Canonical-ownership decision pending (see PROJECT_ASSESSMENT.md Lane E). |
| backup | `agi_backup.dat` written by `backup_run` on its interval (knowledge snapshot) | Runs as a module callback; not part of `save_all_stores`. |
| config | `config.c` read/write of its config path | Module-local; not an application store. |

## What is NOT durable

- In-flight port messages (queues die with the process).
- Accumulator values, neuron potentials, router rules (seeded
  fresh in `init.c` every start), event-bus contents, sensor
  readings, calibration records (unless a persist path is set),
  metacognition's open predictions.
- Anything learned in `-a` mode (separate Cognition instance,
  no shutdown save).

## Known gaps (honest list)

1. Cognition is never persisted (above).
2. No cross-store atomicity or transaction: stores save
   independently, in sequence.
3. Startup load failures are silent.
4. Whole-file rewrites are not crash-atomic (except `kg_save`,
   which is unwired).
5. No format versioning/migration in any store.
