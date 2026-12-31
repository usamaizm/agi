# Historical documents

Dated snapshots and superseded suggestion lists live here so the repository
root carries only canonical, current documents. Nothing here is current
status; do not cite these files for present capability, counts, or plans
without re-verifying against the tree. Files are preserved, never deleted,
for provenance.

| Document | What it is |
|---|---|
| [ASSESSMENT.md](ASSESSMENT.md) | Frozen repository audit at `3eda5f3` (2026-12-06) |
| [AGI_FIX_SUGGESTIONS.md](AGI_FIX_SUGGESTIONS.md) | Historical fix suggestions (2026-12-06); current proposals live in [SUGGESTIONS.md](../../SUGGESTIONS.md) |

## Root Markdown inventory (2026-12-29, main `b2fc198`)

The root held 22 Markdown files. Classification and disposition:

**Canonical, stays in root** (entry points, contracts, or policy that
contributors and agents load first): `README.md`, `AGENTS.md`,
`CONTRIBUTING.md`, `CONTRIBUTOR_PROTOCOL.md`, `CHAT.md`, `DISCUSSION.md`,
`VISION.md`, `ARCHITECTURE.md`, `SYSTEM_MAP.md`, `KNOWLEDGE_SUBSTRATE.md`,
`OPINION_NEUTRALITY.md`, `SELF_IMPROVEMENT.md`, `STATE_LIFECYCLE.md`,
`EVALUATION.md`, `ROADMAP.md`, `TODO.md`, `SUGGESTIONS.md`, `CHANGELOG.md`.

**Generated, stays in root** (build-checked; moving them means changing
`build_support/gen_modules_md.py` / `gen_module_maturity.py` and every
link, for no reader benefit): `MODULES.md`, `MODULE_MATURITY.md`.

**Historical, moved here**: `ASSESSMENT.md`, `AGI_FIX_SUGGESTIONS.md`.
Both already carried explicit historical banners; all inbound links were
updated in the same change.

Future rule: a new root Markdown file must be an entry point, a contract,
or generated. Dated audits, snapshots, and superseded lists go to
`docs/history/` with a banner naming the revision and date they describe.
