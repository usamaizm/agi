# Persistence — current application lifecycle

**CLI lifecycle wording updated against current source on 2026-12-29.** Stage D
store details (taught-knowledge atomic save + merge, memory v2, LTM reload,
`warning_mask`, migration) were verified against main `61fa1bd` and re-checked
against main `aa27608` on 2026-12-10. The teach-path
persistence contract below was added against main `4a64f21f` on 2026-12-16
(teach/query validation slice). The application
persistence coordinator is `state_manager.c`; the individual stores still
own their formats and serializers. All default paths are relative to the
process working directory.

## Stores saved by the application coordinator

`state_manager_save()` writes ten stores. It is used by the one-shot
`agi save` command and by the shutdown path after `agi run --mode reactor`,
`agi run --mode autonomous`, and one-shot command execution. Plain `agi` is a
read-only status command and does not start the runtime. The terminal REPL and
experimental `-i` / `-a` switches are retired.

| Store | File | Format | Save path | Load path |
|---|---|---|---|---|
| Cognition | `cognition.dat` | Versioned binary snapshot (`AGICOGN1`, little-endian fields, payload checksum); v2 adds scored-prediction counters and v3 adds persisted goal/plan lifecycle and bounded-agency state; v4 adds a 16-entry agency decision ledger with explicit abstentions and verified action outcomes. v1/v2/v3 still load; older goal/plan state is migrated and agency remains disabled | `state_manager_save` / `cognition_save` | `state_manager_load` / `cognition_load` |
| Taught knowledge | `knowledge.dat` | Text, count followed by one fact per line | `state_manager_save` / `knowledge_save` (atomic temp+rename+fsync) | `knowledge_init` at startup; `state_manager_reload` merges via `knowledge_load_merge` (facts learned since startup survive; a malformed file leaves live state untouched) |
| General memory | `memory.dat` | Versioned text records (`AGI_MEMORY 2`; v1 files load with `wall_time` 0 and `source_assertion_id` -1) | `state_manager_save` / `memory_save` | `state_manager_load` / `memory_load` |
| Working memory | `wm.dat` | Text | `state_manager_save` / `wm_save` | `state_manager_load` / `wm_load` |
| Episodic memory | `episodes.dat` | Text | `state_manager_save` / `episodic_save` | `state_manager_load` / `episodic_load` |
| Counterfactual memory | `counterfactuals.dat` | Text | `state_manager_save` / `counter_factual_save` | `state_manager_load` / `counter_factual_load` |
| Semantic web | `semantic_web.dat` | Pipe-delimited text, `# AGI-WEB 2` header (v1 loads with edges derived=0/method=learned); fields escaped, per-edge derived/method columns | `state_manager_save` / `semantic_web_save` (atomic temp+rename+fsync) | `semantic_web_init` during module initialization; strict load reported via `semantic_web_load_status` |
| Long-term memory | `ltm.dat` | Binary records | `state_manager_save` / `ltm_save` | `state_manager_load` / `ltm_init`; explicit reload via `ltm_reload` (a failed reload keeps the live pool; a missing file is not an error) |
| Knowledge graph | `knowledge_graph.dat` | Escaped TSV, 18 columns, `# AGI-KG 2` header (v1 files migrate in memory to legacy-provenance assertions with status PROPOSED — owner decision 2026-12-10: all legacy imports enter as PROPOSED, including v1-triple upgrades; disputes in a trailing `# DISPUTES` section) | `state_manager_save` / `kg_save` | `knowledge_graph_init` during module initialization; explicit reload via `knowledge_graph_reload` |
| Learning | `learning.dat` | Versioned sectioned binary (`AGILRN1`, v1): header (magic, version, payload length, FNV-1a checksum) plus (tag, length, payload) sections — tag 1 `LearningState`, tag 2 curiosity UCB state, tag 3 metacognition counters, tag 4 SHA-256 digest over preceding sections (verified on load; legacy digest-less files still load); unknown tags skipped on load; atomic temp+rename+fsync save | `state_manager_save` / `learning_save` | `state_manager_load` / `learning_load` |

Cognition, taught knowledge, general memory, knowledge-graph, semantic-web, and learning saves use temporary-file
replacement paths; the other store implementations do not all provide the
same crash-atomic replacement guarantee. The coordinator saves stores
sequentially, not as one cross-store transaction.

`StatePersistenceReport` carries `warning_mask` alongside `loaded_mask`,
`missing_mask`, and `failed_mask`: a store is in `warning_mask` when it
loaded but its loader reported skipped or degraded records — currently the
semantic web when `semantic_web_load_status().skipped_lines > 0`. Loaded
with warnings is distinguishable from loaded clean and from failed.

Memory v2 records carry `wall_time` (when the item was stored) and
`source_assertion_id` (the canonical assertion the item cites, or -1).
When a canonical assertion is retracted, verbatim memory items citing it
are forgotten through the retraction hook (`memory_retraction_forget`,
installed in `main.c`); retraction itself stays human/maintainer-only.
The `forget <index>` REPL command forgets one verbatim memory item by
slot — it never deletes a canonical assertion.

## Teach-path persistence contract (dirty, not rollback)

`knowledge_teach()` is the public teach path: it validates the
"condition = result" rule (including the 64-byte canonical
subject/object cap, so a rule is never half-taught), stores it in
memory, mirrors it into the canonical store as a PROPOSED assertion,
and saves both `knowledge.dat` and `knowledge_graph.dat`. The REPL
confirms the rule ("I will remember the complete rule") only when
`knowledge_teach()` reports OK; a duplicate is reported as already
known, and any other status is reported as a failure or a usage
error, never as a confirmation.

On a failed save the contract is **dirty, not rollback**: the fact
stays in memory, `knowledge_save()` marks the legacy store dirty
(`KnowledgeState.save_dirty`) when its save fails, and the next
successful save persists the dirty fact — nothing is silently
dropped. `knowledge_save()` and `kg_save()` are atomic
temp+rename+fsync replacements, so a failed save leaves the previous
good file on disk; a corrupt in-memory fact count refuses the save
and marks dirty instead of destroying the file; a malformed file on
load leaves live state untouched (`knowledge_load_file` loads into a
candidate first; `kg_load` rolls back count, next-id, and disputes).
`knowledge_load_merge()` appends only exact-new facts, so a reload
never drops facts learned since startup. No promotion happens on the
teach path: a taught fact stays PROPOSED until a promotion path is
defined and approved (none exists yet). Asserted by
`tests/test_teach_query_e2e.c`.

## Startup, reload, and shutdown

1. `init_run()` registers and initializes modules. The knowledge,
   semantic-web, and knowledge-graph modules perform their own initial loads.
2. `state_manager_bind()` binds the application to the canonical
   `cognition_module_state()` singleton and the other store singletons.
3. `state_manager_load()` loads cognition, memory, working memory, episodic
   memory, counterfactual, and learning snapshots; it initializes long-term memory and
   checks the knowledge-graph load result. It also records whether the
   knowledge and semantic-web files exist.
4. The one-shot `agi load` command calls `state_manager_reload()`: it reloads
   the coordinator-managed snapshots, merges taught knowledge
   (`knowledge_load_merge` — facts learned since startup survive a reload),
   re-reads long-term memory (`ltm_reload` — a failed reload keeps the live
   pool; a missing file is not an error), and reloads the knowledge graph.
   Semantic-web state is not explicitly reloaded by that command. The reload
   report's `warning_mask` records stores that loaded with warnings.
5. All three application modes save through `state_manager_save()` when
   exiting. In autonomous mode this occurs after `agi_entry_point()` returns.

The `agi run --mode reactor` and `agi run --mode autonomous` paths share the canonical cognition singleton. The redundant test-only `think.c` adapter and pseudo-thought `thinking.c` module have been removed. (The `-i`/`-a` switches were retired by PR #110.)
The separate legacy `AGICore` beliefs/drives structure is not part of the
cognition snapshot and is not persisted.

## Other persistence-like files

- The `migration` module (`migration.c`) upgrades stores without touching
  live state on load: nothing is auto-migrated. The explicit `migrate` REPL
  command imports `teach:` rules from `knowledge.dat` into the canonical
  store as PROPOSED assertions (owner decision 2026-12-10: teach: writes
  PROPOSED only, overriding the design's ACCEPTED position; a taught fact
  is a claim, not accepted evidence, until promoted — no promotion path
  is defined yet) (re-import is a no-op for rules already present); legacy
  v1 knowledge-graph triples upgraded by the loader or the migration
  module likewise enter as PROPOSED (owner decision 2026-12-10: all
  legacy imports enter as PROPOSED, including v1-triple upgrades), while
  current-format v2 records keep their explicitly persisted status. The
  module also audits v1 knowledge-graph and memory files and reports
  what would change. Legacy v1 records stay in `knowledge.dat` — the
  import mirrors them, it does not delete or rewrite the legacy file.
- `agi_backup.dat` is written by the legacy backup module. Its current
  implementation records metadata and a tick value; it is not a restorable
  full application snapshot.
- The calibration ledger appends records to `calibration.dat`, the default
  path configured at startup (`init.c`); the ledger is loaded once per
  process at startup and is not part of `state_manager_save()`. The
  one-shot `agi load` command does not re-load it: the ledger is
  append-only, and a second load would duplicate records.
- Configuration files are module-local and are not part of the ten-store
  application snapshot.

## State that is not durable

- In-flight port queues, event-bus contents, sensor readings, accumulators,
  neuron potentials, router/fabric runtime rules, and open metacognitive
  predictions.
- The legacy `AGICore` beliefs/drives.

## Known limitations

1. Saves are sequential across stores. A process failure can leave a mixed
   snapshot from different save generations.
2. Not every store has a versioned format or crash-atomic replacement.
   Working memory, episodic memory, and counterfactual memory still use
   direct writes.
3. Knowledge initialization ignores its load result: a malformed
   `knowledge.dat` at startup leaves the live list empty without reporting
   the failure. The semantic-web loader is permissive (malformed lines are
   skipped, not fatal); skipped lines are now reported in the coordinator
   report's `warning_mask`, but the web still loads with the surviving
   records.
4. Long-term memory is re-read only by the explicit reload command
   (`ltm_reload`); there is no background or automatic refresh.
5. The calibration ledger has a default application wiring
   (`calibration.dat`, loaded once at startup) but is not part of
   `state_manager_save()`; it is append-only, so the one-shot `agi load` command does not re-load it.

## Cleaning build artifacts versus deleting state

`make clean` removes generated executables, test binaries, and the build
directory. It **preserves** persisted application state. Use
`make clean-state` only when you deliberately intend to delete the saved
stores (and have backed them up first).
