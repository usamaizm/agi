# Mind command/query handlers (handler deepening tranche 2)

The eight mind-cluster handlers that were validate-only report
checkers — `knowledge_graph`, `knowledge`, `learning`, `learn`,
`metacognition`, `calibration`, `code_generation`, `migration` —
now also accept typed `MSG_REQUEST` command envelopes invoking
their existing explicit APIs. The `MSG_NOTIFY` report-sync
payloads are retained as consistency checks. Replies ride
`MSG_RESPONSE` echoing the request's correlation id
(`Message.user_data`), per [Protocols](PROTOCOLS.md).

## Contract

- Fixed-size envelopes, exact size, zero-padded strings,
  unused fields zero; malformed payloads reject (`-1`) with
  state untouched. Remote-origin commands (`is_remote`) reject.
- A query that finds nothing replies with an empty result and
  returns `-1`; a found query replies with the measured value.
- **Knowledge writes are PROPOSED-only.** `KG_COMMAND_ADD_PROPOSED`,
  `KNOWLEDGE_COMMAND_TEACH` (canonical mirror), and
  `MIGRATION_COMMAND_IMPORT_TRIPLE` store assertions as
  `ASSERT_PROPOSED` (or `DISPUTED` on conflict). There is no
  accept/promote command; promotion stays gated on the
  free-being ruling. Query replies carry the assertion status
  explicitly, so a PROPOSED hit is never presented as ACCEPTED.
- No file path is accepted by message: migration file
  import/audit stay explicit user-invoked actions. The migration
  command converts/imports a single legacy triple; an exact
  duplicate counts skipped and is never re-imported.
- Learning practice is recorded, never treated as mastery; no
  command records a scored outcome or marks a skill learned.
- Metacognition orphan outcomes are counted, never fabricated
  into calibration records.
- Code generation commands carry a bounded program spec
  (≤16 instructions, ≤4 constants, ≤4 inputs, no strings, so
  accumulator/KG ops reject in validation). The experiment-id
  gate is unchanged; no native code is emitted or executed.

## Commands

| Module | Commands | Reply |
|---|---|---|
| `knowledge_graph` | `ADD_PROPOSED`, `QUERY` (status-filtered) | first-match id/status/object, match count |
| `knowledge` | `TEACH`, `QUERY` | teach status / found, fact count |
| `learning` | `ACQUIRE_SKILL`, `PRACTICE_SKILL`, `QUERY_SKILL` | proficiency, usage count |
| `learn` | `ADD_CONCEPT`, `RECALL`, `ADD_TEACHER`, `FROM_TEACHER` | index/counts |
| `metacognition` | `OBSERVE_PREDICTION`, `OBSERVE_OUTCOME`, `SHOULD_ABSTAIN` | open count; abstain flag + reason |
| `calibration` | `RECORD`, `QUERY_BRIER` | Brier score (-1 = none), record count |
| `code_generation` | `VALIDATE`, `INTERPRET` | output count, first output, steps |
| `migration` | `IMPORT_TRIPLE`, `AUDIT_TRIPLE` | assertion status/id |

Envelope and reply types are declared beside each handler in
the module header (`*CommandMsg` / `*CommandReplyMsg`).

## Verification

`tests/test_mind_command_handlers.c` pins: PROPOSED add and
status-explicit query-back (ACCEPTED query finds nothing),
duplicate handling, remote/malformed rejection with state
untouched, teach mirror PROPOSED-only, skill acquire/practice/
query, teacher/concept/recall, prediction/outcome/orphan/
abstain, calibration record and Brier query, bounded program
interpretation with the experiment-id gate, and migration
audit/import/duplicate-skip. Existing report-sync tests
(`test_knowledge_handlers`, `test_integrity_handlers`) are
unchanged.
