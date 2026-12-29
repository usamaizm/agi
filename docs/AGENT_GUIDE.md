# Agent guide: minimum context, maximum signal

Use this as a routing index, not a reading list. Read only the section and files needed for the task. The root [AGENTS.md](../AGENTS.md) contains the binding policy.

## 1. Start small

1. Read the issue/PR and inspect the current branch, default branch, relevant open work, and latest CI.
2. Identify the exact symbol, file, caller, and test involved. Search first; do not dump whole directories or generated inventories.
3. Read the implementation, its header, direct callers, and focused test. Expand outward only when a dependency or contract requires it.
4. State the behavior to change and the smallest test that can prove it.
5. Search open PRs for the same behavior or paths. If work already exists, coordinate with that PR instead of creating a parallel implementation; stack changes only when the dependency is explicit.\n6. Before adding a module, registry, store, cache, abstraction, or configuration layer, identify the existing owner and explain why it cannot own the behavior.\n7. Make one focused change on a topic branch.

Do not automatically read the full README, SYSTEM_MAP, MODULES, ROADMAP, project assessments, research notes, or long design documents. They are indexes or background, not mandatory context. Prefer relevant headings, symbol searches, and narrow file ranges.

## 2. Context budget

- Orientation: this guide plus the task/PR. No architecture tour.
- Implementation: target source/header, direct callers, and relevant tests.
- Contract: add one canonical subsystem/policy document only when the changed behavior depends on it.
- Deep research: load design papers, research synthesis, or historical assessments only when the task is explicitly about that design question.

Avoid copying the same architecture, status tables, or caveats into multiple files. Link to one canonical source. Do not carry long summaries forward between tasks; record only decisions and exact paths needed for handoff.

## 3. Reality before design

AGI is an experimental C11 research prototype. A module's name, registration, or presence in the build is not proof that it works. Use these distinctions:

- Implemented: a code path exists.
- Tested: a named test exercises the behavior.
- Supported: its contract, tests, platform/build coverage, and limitations are documented.
- Proposed: design or roadmap only.

Implementation and executable tests outrank aspirational documentation. When they disagree, verify the code and tests, then update the canonical document.

## 4. File routing

| Task | Read first | Expand only if needed |
|---|---|---|
| Build, compiler, CI | [BUILD_AND_TESTING.md](BUILD_AND_TESTING.md), Makefile, relevant workflow | build_support script and failing job log |
| Runtime, lifecycle, message flow | [PROTOCOLS.md](PROTOCOLS.md), target source/header, focused test | [SYSTEM_MAP.md](../SYSTEM_MAP.md), kernel/reactor/port callers |
| Persistence | [PERSISTENCE.md](PERSISTENCE.md), store implementation, persistence test | serialization helpers and callers |
| Module registration | [MODULE_CONTRACT.md](MODULE_CONTRACT.md), target module, registry generator | x_macros.h, manifests, generated registry |
| Module capability/status | [MODULE_MATURITY.md](../MODULE_MATURITY.md), target implementation and tests | [EVALUATION.md](../EVALUATION.md), maturity generator |
| Error handling | [ERROR_HANDLING.md](ERROR_HANDLING.md), target API and callers | error tests and related contracts |
| Security / external integrations | [SELF_CONTAINMENT.md](SELF_CONTAINMENT.md), target adapter, tests | threat-specific policy and audit |
| Cognition research/design | [COGNITION_UPGRADE.md](COGNITION_UPGRADE.md) only for the relevant section | linked research sources only when required |
| Documentation-only change | target document and its inbound links | index pages only if navigation changes |

Generated MODULES.md and SYSTEM_MAP.md are navigation aids, not implementation truth. Avoid loading the complete generated module list for a single-module task.

## 5. Repository-specific traps

- Module registration is generated and spans source manifests, X-macros, registry declarations, and generated chains. Follow MODULE_CONTRACT.md; do not guess the steps or hand-edit generated chains.
- The default message handler rejects unhandled messages. A successful send is not proof that a receiver processed the message. See PROTOCOLS.md.
- Singleton accessors and similarly named singular/plural modules may refer to different state or roles. Search callers before assuming ownership.
- A registered or compiled module may still be experimental, optional, or a placeholder. Check the maturity inventory and behavior tests.
- Persistence differs by execution mode and store. Verify PERSISTENCE.md before changing save/load behavior.

These are pointers, not a substitute for inspecting the current branch. Remove or revise a trap when the underlying implementation changes.

## 6. Verification and handoff

Run the narrowest relevant test first. Then run repository checks appropriate to the change:

- POSIX build and full suite: make && make test
- Windows build: build.bat
- Generated-file/source-manifest checks: included in the Makefile targets.

If a command cannot run, state why and provide the exact command for a maintainer to run. Do not treat an open/mergeable PR as merged or released.

Every PR or agent handoff should state:

1. Goal — one sentence.
2. Changed paths — each file and reason.
3. Behavior — what changed and what did not.
4. Verification — exact commands and pass/fail/unavailable outcomes.
5. Risks / follow-up — known gaps and next action.

Keep the handoff concise. Link to canonical docs instead of pasting their contents.
