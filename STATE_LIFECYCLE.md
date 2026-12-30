# State ownership and persistence lifecycle

This document describes the implemented application-state lifecycle. It is
intentionally narrower than the long-term architecture: it records what the
current code actually coordinates and what remains unresolved.

## Canonical state root

`AGIState` in `state_manager.h` is the application-level root for the
supported cognition and memory stores. `state_manager_bind()` obtains
borrowed pointers from the existing `*_module_state()` accessors:

- cognition
- knowledge
- bounded persistent memory
- working memory
- episodic memory
- counterfactual memory

The module implementations remain the owners of their storage. The root
does not allocate shadow copies or transfer ownership. Application lifecycle
code should use the bound root instead of inventing another instance.

One-shot commands and the `run --mode reactor|autonomous` drivers share
the cognition module singleton. The legacy REPL and `-i`/`-a` switches were
removed (#248); plain `agi` prints read-only status. Do not instantiate a local `Cognition`
or call `cognition_init()` from an entry point. Module initialization is the
single initialization point. The duplicate `AGICore` beliefs/drives structure
has been retired from runtime; the `beliefs` and `drives` commands read from
the canonical cognition state.

## Lifecycle

1. `init_run()` initializes the module registry. The knowledge, semantic-web,
   and knowledge-graph modules perform their startup loading during this phase.
2. `state_manager_bind()` binds the canonical singleton pointers.
3. `state_manager_load()` initializes the long-term resource store once,
   then loads existing `memory.dat`, `wm.dat`, `episodes.dat`, and
   `counterfactuals.dat` snapshots. Missing files are expected on first run
   and are reported separately from malformed or unreadable files.
4. The one-shot `save` and `load` commands use the same coordinator.
5. Normal shutdown calls `state_manager_save()`.
   Save failures are reported with a per-store bit mask rather than being
   silently discarded.

The coordinator currently saves ten stores (bit positions from
`state_manager.h`):

| Bit | Store | File / owner |
|---|---|---|
| 0 | Knowledge facts | `knowledge.dat` |
| 1 | Bounded persistent memory | `memory.dat` |
| 2 | Working memory | `wm.dat` |
| 3 | Episodic memory | `episodes.dat` |
| 4 | Counterfactual memory | `counterfactuals.dat` |
| 5 | Semantic web | `semantic_web.dat` |
| 6 | Long-term resource memory | `ltm.dat` |
| 7 | Cognition | `cognition.dat` (versioned snapshot) |
| 8 | Knowledge graph triples | `knowledge_graph.dat` |
| 9 | Learning | `learning.dat` (versioned sectioned binary, SHA-256 digest section) |

Semantic-web loading still occurs inside its module initializer. Knowledge
is also initialized there, then explicitly reloaded by `state_manager_reload()`
when its snapshot exists so the one-shot `load` command restores taught
facts. The LTM loader treats a missing file as an empty store and is attempted
only once per process.

## Failure semantics and limitations

This is a coordinated best-effort lifecycle, **not a cross-store transaction**.
Cognition has its own versioned checksummed snapshot and replacement write,
but the legacy stores still write independently. If one store fails to save,
the other stores are still attempted and the report identifies the failure.
The coordinator does not roll back stores already written, and no generation
manifest yet makes a mixed set of legacy files recoverable after a crash.

The following work remains deliberately open:

- Cognition is serialized by `cognition_persistence.c` using a versioned,
  fixed-width little-endian schema, a payload checksum, candidate-state
  validation, and a temporary-file/rename write. Version 1 covers concepts,
  relations, hypotheses, goals, plans, behaviors, scalar learning state, and
  profiling counters. Future schema changes must increment the format version
  and retain an explicit migration or reject unsupported versions.
- The knowledge store currently persists facts, not all patterns,
  associations, categories, and inference metadata.
- Several serializers now use durable atomic saves (temp file, checked
  writes, fsync, rename, parent-directory fsync — #278 for working-memory,
  episodic, and counterfactual stores; knowledge, semantic-web, memory,
  cognition, learning, and kg writers have their own atomic paths), but
  formats and validation still differ per store and there is no common
  versioned contract across all ten.
- The knowledge graph remains a distinct triple store alongside the fact
  store and semantic web; persistence is wired into the application lifecycle,
  but those stores are not yet one unified knowledge substrate.
- The archived `AGICore` source is research history; it is neither initialized nor persisted as application state.
- There is no multi-process locking or thread-safety guarantee for these
  singleton stores. The current coordinator assumes one application process
  owns the files.

## Adding a store

When adding a persistent store:

1. Decide which module owns its in-memory state and expose one canonical
   state accessor.
2. Add a borrowed pointer to `AGIState`; do not create another copy.
3. Add a store bit and include it in load/save reporting.
4. Treat a missing file as a normal first-run state, but treat malformed
   existing data as a load failure.
5. Add tests for round-trip, malformed/truncated input, failed writes, and
   first-run behavior.
6. Update this document and [docs/PERSISTENCE.md](docs/PERSISTENCE.md).

Avoid adding persistence calls directly to new one-shot branches or scattered
module callbacks. Route application lifecycle operations through the
coordinator.
