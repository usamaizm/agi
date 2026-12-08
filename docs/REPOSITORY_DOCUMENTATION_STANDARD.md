# Repository documentation standard

This standard applies to every maintained documentation surface: Markdown,
C headers and comments, Python tools, Makefiles, Windows batch scripts, JSON
manifests and schemas, and GitHub Actions workflows.

## 1. One canonical owner per fact

Use the existing document map; do not create another copy of a fact merely to
make it easier to find.

| Information | Canonical owner |
|---|---|
| Public project purpose and quick start | `README.md` |
| Intended architecture and design goals | `ARCHITECTURE.md` and the relevant design document |
| Current runtime paths and source navigation | `SYSTEM_MAP.md` |
| Actual message contracts and connected paths | `docs/PROTOCOLS.md` |
| State ownership and persistence behavior | `docs/PERSISTENCE.md` |
| Build commands, test targets, and CI behavior | `docs/BUILD_AND_TESTING.md` |
| Error return conventions | `docs/ERROR_HANDLING.md` |
| Public C declaration and file comments | `docs/CODE_DOCUMENTATION_STANDARD.md` |
| C implementation practices | `docs/C_ENGINEERING_STANDARD.md` |
| Registered module names | Generated `MODULES.md` |
| Module maturity and support boundary | Generated `MODULE_MATURITY.md` |
| Measured capability evidence | `EVALUATION.md` and focused test sources |
| Research hypotheses and proposals | The relevant research/design record |
| Active work and decisions | GitHub issues and pull requests |

When a fact belongs to another owner, link to it. If a new document is needed,
first identify which existing document owns adjacent facts and update the
navigation index.

## 2. Accuracy and evidence

- Label statements as current behavior, intended design, hypothesis, or
  historical assessment. Do not blend these categories.
- Prefer source code and tests for current behavior; use CI output for the
  exact revision tested. A passing build does not prove every module works.
- Include dates and commit/revision scope in assessments that can become stale.
- Quantitative claims must state their method and scope. Avoid treating grep
  counts, registry entries, or filenames as proof of runtime reachability.
- Mark unavailable, unsupported, simulated, and unverified behavior honestly.
- Remove or revise stale instructions in the same change that invalidates them.

## 3. Structure and writing

- Start with purpose and scope, then the minimum information needed to act.
- Use descriptive headings, concise paragraphs, and task-oriented navigation.
- Define unfamiliar terms once. Prefer precise names and links over repeated
  glossary paragraphs.
- Keep tables for comparisons and inventories, not long prose.
- Keep code examples executable or label them as pseudocode. State the working
  directory and required tools for commands.
- Include expected outcomes and failure behavior for operational procedures.
- Use relative links for repository-local files. Check that every local target
  exists after moving or renaming a file.
- Avoid duplicated long command lists; point to the canonical build guide.

## 4. Rules by file type

### C headers and source comments

Follow [CODE_DOCUMENTATION_STANDARD.md](CODE_DOCUMENTATION_STANDARD.md):
document public contracts, ownership, units, sentinels, thread safety, and
non-obvious invariants. Comments must describe the implementation that exists,
not an aspirational design.

### Python tools

Use module and function docstrings to explain purpose, inputs, outputs, side
effects, and failure behavior. Keep scripts deterministic where possible,
validate inputs, return nonzero on failure, and avoid hidden network or
filesystem side effects. Generated output must identify its generator.

### Makefiles and Windows batch scripts

Comment non-obvious dependencies, generated inputs, platform assumptions, and
cleanup behavior. Keep commands synchronized with the build guide. Do not
silently ignore compiler, linker, or validation failures.

### JSON manifests and schemas

Use a schema for structured records when practical. Keep field names,
enumerations, defaults, and version semantics explicit. Provide representative
valid and invalid examples in the owning guide or schema tests. Do not duplicate
the schema's field definitions in prose unless explaining their meaning.

### GitHub Actions and other YAML

Name jobs and steps by the behavior they verify. Pin third-party actions and
tool versions where reproducibility requires it. State what a green job does
and does not establish. Do not describe a workflow as covering checks it does
not run.

### Markdown guides and research records

Keep current behavior separate from design proposals and research hypotheses.
Use a canonical owner, date/version scope for time-sensitive assessments, and
links to source code, tests, issues, and evidence. Preserve negative results
and unresolved disagreements rather than rewriting history as consensus.

## 5. Generated and derived documentation

- Generated files must contain a generator notice and be updated through their
  generator, never by manual edits.
- Keep one canonical input for each derived inventory. Check generated output
  for freshness in the build or CI.
- Do not hand-maintain two copies of the same source list, module list, or
  schema-derived table.

## 6. Change checklist

- [ ] The canonical owner for each changed fact is clear.
- [ ] The text describes the current implementation or is labeled as design.
- [ ] Commands, paths, symbols, and file names were checked against the branch.
- [ ] Local links and examples resolve.
- [ ] Generated content was regenerated and freshness-checked.
- [ ] Related documents link to the canonical page rather than duplicating it.
- [ ] Any remaining uncertainty, historical scope, or unsupported behavior is explicit.
