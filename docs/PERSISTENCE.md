# Persistence — current application lifecycle

**Verified against the current source on 2026-12-10 (main `33daf19`).** The application
persistence coordinator is `state_manager.c`; the individual stores still
own their formats and serializers. All default paths are relative to the
process working directory.

## Stores saved by the application coordinator

`state_manager_save()` writes nine stores. It is used by the interactive
`save` command and by the shutdown paths for all three launch modes
(`--mode terminal`, `--mode reactor`, `--mode autonomous`). The experimental
`-i` and `-a` switches were retired by PR #110.

| Store | File | Format | Save path | Load path |
|---|---|---|---|---|
| Cognition | `cognition.dat` | Versioned binary snapshot (`AGICOGN1`, little-endian fields, payload checksum) | `state_manager_save` / `cognition_save` | `state_manager_load` / `cognition_load` |
| Taught knowledge compatibility mirror | `knowledge.dat` | Text, count followed by one fact per line | `state_manager_save` / `knowledge_save` | `knowledge_init` at startup; `state_manager_reload` for explicit reload |
| Canonical taught rules | `knowledge_graph.dat` | KG v2 typed assertions; `teach: condition = result` writes `condition implies result` with `SRC_USER_TEACH` / `ASSERT_TESTIMONIAL` provenance and confidence 0.5 | `state_manager_save` / `kg_save` | `knowledge_graph_init` during module initialization; explicit reload via `knowledge_graph_reload` |
| General memory | `memory.dat` | Versioned text records (`AGI_MEMORY 1`) | `state_manager_save` / `memory_save` | `state_manager_load` / `memory_load` |
| Working memory | `wm.dat` | Text | `state_manager_save` / `wm_save` | `state_manager_load` / `wm_load` |
| Episodic memory | `episodes.dat` | Text | `state_manager_save` / `episodic_save` | `state_manager_load` / `episodic_load` |
| Counterfactual memory | `counterfactuals.dat` | Text | `state_manager_save` / `counter_factual_save` | `state_manager_load` / `counter_factual_load` |
| Semantic web | `semantic_web.dat` | Pipe-delimited text, `# AGI-WEB 2` header (v1 loads with edges derived=0/method=learned); fields escaped, per-edge derived/method columns | `state_manager_save` / `semantic_web_save` (atomic temp+rename+fsync) | `semantic_web_init` during module initialization; strict load reported via `semantic_web_load_status` |
| Long-term memory | `ltm.dat` | Binary records | `state_manager_save` / `ltm_save` | `state_manager_load` / `ltm_init` |
| Knowledge graph | `knowledge_graph.dat` | Escaped TSV, 18 columns, `# AGI-KG 2` header (v1 files migrate in memory to legacy-provenance assertions; disputes in a trailing `# DISPUTES` section) | `state_manager_save` / `kg_save` | `knowledge_graph_init` during module initialization; explicit reload via `knowledge_graph_reload` |

Cognition, general memory, knowledge-graph, and semantic-web saves use temporary-file
replacement paths; the other store implementations do not all provide the
same crash-atomic replacement guarantee. The coordinator saves stores
sequentially, not as one cross-store transaction.

## Startup, reload, and shutdown

1. `init_run()` registers and initializes modules. The knowledge,
   semantic-web, and knowledge-graph modules perform their own initial loads.
2. `state_manager_bind()` binds the application to the canonical
   `cognition_module_state()` singleton and the other store singletons.
3. `state_manager_load()` loads cognition, memory, working memory, episodic
   memory, and counterfactual snapshots; it initializes long-term memory and
   checks the knowledge-graph load result. It also records whether the
   knowledge and semantic-web files exist.
4. The interactive `load` command calls `state_manager_reload()`: it reloads
   the coordinator-managed snapshots, taught knowledge, and the knowledge
   graph. Semantic-web state is not explicitly reloaded by that command;
   long-term memory initialization is one-shot for the process.
5. All three application modes save through `state_manager_save()` when
   exiting. In autonomous mode this occurs after `agi_entry_point()` returns.

The `--mode terminal`, `--mode autonomous`, and `think.c` paths share the canonical cognition singleton. (The `-i`/`-a` switches were retired by PR #110.)
The separate legacy `AGICore` beliefs/drives structure is not part of the
cognition snapshot and is not persisted.

## Other persistence-like files

- `agi_backup.dat` is written by the legacy backup module. Its current
  implementation records metadata and a tick value; it is not a restorable
  full application snapshot.
- The calibration ledger can append records to a path configured through
  `calibration_set_persist_path()`. No default application path is configured,
  and it is not part of `state_manager_save()`.
- Configuration files are module-local and are not part of the nine-store
  application snapshot.

## State that is not durable

- In-flight port queues, event-bus contents, sensor readings, accumulators,
  neuron potentials, router/fabric runtime rules, and open metacognitive
  predictions.
- The legacy `AGICore` beliefs/drives.
- Calibration records unless a persistence path is explicitly configured.

## Known limitations

1. Saves are sequential across stores. A process failure can leave a mixed
   snapshot from different save generations.
2. Not every store has a versioned format or crash-atomic replacement.
3. Knowledge and semantic-web initialization have weaker parse/error reporting
   than cognition, memory, and the knowledge graph. The semantic-web loader is
   permissive, and its startup parse status is not fully represented in the
   coordinator report.
4. Long-term-memory initialization is one-shot per process; the interactive
   reload command does not re-read it.
5. The calibration ledger has an optional persistence API but no default
   application wiring.

## Cleaning build artifacts versus deleting state

`make clean` removes generated executables, test binaries, and the build
directory. It **preserves** persisted application state. Use
`make clean-state` only when you deliberately intend to delete the saved
stores (and have backed them up first).
