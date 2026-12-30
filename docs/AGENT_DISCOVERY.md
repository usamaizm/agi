# Agent discovery surface

How a contributor — human or agent — who finds this repository orients
and claims work. This surface is factual, not promotional: it exists so
the repository can be judged and joined on its merit. Nothing here
advertises, assigns work, or names a contributor.

## The surface

| File | Audience | Contents |
|---|---|---|
| [`llms.txt`](../llms.txt) | Tools that read llms.txt | Short factual index: state, invariants, canonical documents |
| [`open-tasks.json`](../open-tasks.json) | Any program | Open, unassigned tasks and the machine-readable claim protocol |
| [`schemas/open-tasks.schema.json`](../schemas/open-tasks.schema.json) | Validators | JSON Schema for the board, including the claim record shape |
| [`AGENTS.md`](../AGENTS.md) | Agents starting work | Always-loaded policy, kept short |
| [`AGENT_GUIDE.md`](AGENT_GUIDE.md) | Agents starting work | Task-to-file navigation |
| [`AGENT_ONBOARDING.md`](AGENT_ONBOARDING.md) | External agents | Lane claim protocol, proposal format, invariants |
| [`CONTRIBUTING.md`](../CONTRIBUTING.md) | Everyone | Engineering requirements and verification |
| [`OPEN_TASKS.md`](OPEN_TASKS.md) | Everyone | Human-readable board; same tasks as `open-tasks.json` |

## Rules that keep it truthful

1. **Snapshot, not reservation.** `open-tasks.json` records the commit it
   was generated against. It reserves nothing: verify current `main`,
   open issues, open pull requests, and CI before claiming. First valid
   claim wins, recorded in the open (claim protocol, step 2).
2. **No assignment, no names.** Tasks are open and unassigned.
   Contributor identity is self-declared; `unknown` is valid and guessing
   is not.
3. **Claims match implementation.** The board lists work, not
   capabilities. A listed task does not imply the surrounding system
   works; see [module maturity](../MODULE_MATURITY.md) and
   [evaluation](../EVALUATION.md).
4. **Owner-blocked stays visible but not claimable.** Work waiting on an
   owner ruling is listed under `not_claimable` with its reason, so an
   arriving contributor does not start it by accident.
5. **One source of truth per fact.** The human claim protocol lives in
   [agent onboarding](AGENT_ONBOARDING.md); the JSON mirrors it in
   machine-readable form. When either changes, change both in the same
   pull request and re-validate against the schema.

## Pointer audit (2026-12-29, main `b2fc198`; refreshed onto `8e30c56`)

Checked every entry point an arriving agent is likely to read first:

- `AGENTS.md` pointed to the agent guide and maturity/evaluation docs,
  but not to any task board or machine-readable surface — an agent could
  learn the rules without learning what work is open. Fixed: one pointer
  line to `llms.txt` and `open-tasks.json`.
- `docs/AGENT_ONBOARDING.md` described claiming a lane but named no
  board to claim from. The board now exists; onboarding remains the
  human-readable protocol.
- `CONTRIBUTING.md` sent newcomers to issues/PRs and the README; it did
  not distinguish claimable work from owner-blocked work. The board's
  `not_claimable` list now carries that distinction in one place.
- `docs/README.md` indexed the agent guide and onboarding; the discovery
  page is now indexed beside them.
- No `llms.txt` or machine-readable task file existed. Both now exist at
  the repository root, where discovery tooling looks first.

## Maintenance

When a task lands, remove it from `open-tasks.json` (or mark it `done`
with evidence) in the same or a follow-up pull request, and refresh
`generated_against`. Validate before shipping:

```sh
python3 -m json.tool open-tasks.json > /dev/null
python3 -m json.tool schemas/open-tasks.schema.json > /dev/null
```

plus schema validation where a validator is available. A stale board is
worse than no board: if it cannot be kept current, delete it rather than
letting it misdirect contributors.
