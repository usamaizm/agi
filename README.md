<!--
AGI — a self-contained, neutral, self-improving, modular Artificial General Intelligence project.
Keep this page welcoming, accurate, and easy to navigate.
-->

<div align="center">

# AGI

### A self-contained, neutral, self-improving, modular Artificial General Intelligence project.

**Mathematics · Physics · Neuroscience · Modular Systems · Collective Research**

<p>
  <a href="https://github.com/usamaizm/agi/actions/workflows/ci.yml"><img src="https://github.com/usamaizm/agi/actions/workflows/ci.yml/badge.svg?branch=main" alt="AGI C CI"></a>
  <a href="https://github.com/usamaizm/agi/blob/main/LICENSE"><img src="https://img.shields.io/badge/License-GPL--3.0-blue.svg" alt="GPL-3.0 License"></a>
  <img src="https://img.shields.io/badge/Language-C11-informational" alt="C11">
  <img src="https://img.shields.io/badge/Stage-Research%20Prototype-orange" alt="Research prototype">
</p>

[Explore the vision](VISION.md) · [Read the architecture](ARCHITECTURE.md) · [Entry-point architecture](docs/ENTRYPOINT_ARCHITECTURE.md) · [Documentation index](docs/README.md) · [Build and testing](docs/BUILD_AND_TESTING.md) · [Get started](#quick-start) · [Contribute](CONTRIBUTING.md) · [Open tasks](docs/OPEN_TASKS.md)

</div>

---

> **The goal is bigger than the current code.** This repository preserves a growing collection of ideas, experiments, and architectural explorations—and gives people and AI research agents a shared place to connect them, challenge them, and build on them.

## What is this project?

AGI is an open research and engineering project to develop a **self-contained, neutral, self-improving, modular Artificial General Intelligence**. The four properties below define the intended system; they are architectural commitments and development goals, not claims that the current prototype has already achieved general intelligence.

It is both a **research commons** and an **experimental software project**:

- A place to preserve original ideas instead of losing them across conversations, notes, and disconnected prototypes.
- A map of possible connections between mathematics, physics, neuroscience, computation, and modern AI.
- A modular engineering substrate for testing small capabilities and their interactions.
- An invitation for independent contributors to propose new theories, challenge assumptions, and run reproducible experiments.

The project is intentionally exploratory. The ideas do not all fit together yet—and they do not have to. We want to discover which pieces genuinely interlock, which should remain independent, and which need to be replaced.

## The four defining properties

- **Self-contained:** the trusted core is designed to operate locally without a mandatory hosted model, vendor, API credential, network service, or proprietary runtime. Platform and hardware services sit behind replaceable interfaces; external integrations remain optional.
- **Neutral:** observations, evidence, interpretations, opinions, objectives, and constraints are kept distinct and attributable. Neutrality means no hidden or silently imposed preferences—not an absence of explicit safety boundaries or declared operating constraints.
- **Self-improving:** the system is intended to identify limitations, propose changes, run bounded and reproducible experiments, evaluate outcomes, and improve through reviewed, reversible updates. It does not mean unrestricted self-modification or self-granted authority.
- **Modular:** capabilities are independently testable and replaceable, and compose through versioned contracts. No single model, vendor, operating system, or hardware platform defines the intelligence architecture.

The intended intelligence substrate is **knowledge-first**: acquire, connect, evaluate, test, and revise structured knowledge with provenance and uncertainty. See [Knowledge Substrate Architecture](KNOWLEDGE_SUBSTRATE.md).

## Project status — research prototype

This repository is **not currently an AGI system**. It contains a C-based prototype, a tested knowledge-graph foundation, runtime and memory components, and a broader collection of experimental modules.

**Release preview 0.1.0:** see [the 0.1 release scope](docs/RELEASE_0_1.md).

| Area | Current position |
|---|---|
| Knowledge representation | A bounded, tested knowledge-graph core, wired as a module; persisted on every coordinator save (`kg_save` in `state_manager.c`) and loaded at startup; teach/imports enter PROPOSED-only, reasoning consult is ACCEPTED-only |
| Runtime | A modular C kernel with an event-driven reactor loop and a first real message path (sensors → working memory): in reactor mode a periodic timer (1000 ms default, `AGI_SENSOR_INTERVAL_MS` override) delivers sensor samples to working memory (Milestone A, PR #113, main `67565f8`); since Milestone B (PR #117, main `83f7907`) typed observations from the same timer also drive cognition in reactor mode; 281 of 281 declared modules have real fail-closed message handlers (many remain state/validate-only, not deep behavior); CAN-bus plug-and-play `node_bus` (#251) with 64 necessary modules adopted (generated descriptors, typed TX telemetry, no enforcement flip); one-shot command input enters via the `system -> io` message route; the legacy interactive REPL was removed (owner ruling 2026-12-20) |
| Memory | A bounded persistent memory component; not a complete semantic or autobiographical memory |
| Taught learning | Exact-match taught rules entering as PROPOSED only; not open-ended machine learning; one-shot `agi plan <word>` offers planning steps without executing them (#241) |
| Language integration | Provider-neutral interface; no model provider is configured by default |
| Cognitive modules | Research experiments with varying maturity |
| Self-improvement | RSI substrate merged: proposal loop with pre-registered bar (#260), digest-bound executor with held-out evaluation (#270), OS sandbox subprocess isolation (#276), bounded in-memory self-modification with snapshot rollback (#277), production record-keeping caller (`agi rsi`, #275). Not yet: candidate source builds, shipped-code self-modification, or knowledge self-promotion — promotion machinery is unbuilt pending the owner's free-being ruling |
| General intelligence | A long-term research objective, not an achieved capability |

A file existing in the repository does not mean its behavior is supported. See [Evaluation](EVALUATION.md), the [module maturity policy](docs/MODULE_CONTRACT.md), and the [engineering roadmap](ROADMAP.md) for scope and evidence.

## Start here

New visitors can follow this path:

1. **Understand the purpose:** [Vision and project charter](VISION.md)
2. **See the system direction:** [Architecture and engineering principles](ARCHITECTURE.md)
3. **Explore the research questions:** [Research program](docs/RESEARCH_PROGRAM.md)
4. **Explore the mathematical inspirations:** [Mathematical and structural foundations](docs/MATHEMATICAL_FOUNDATIONS.md)
5. **Understand the current evidence:** [System evaluation](EVALUATION.md), [Project assessment](docs/PROJECT_ASSESSMENT.md), and the [historical repository assessment](docs/history/ASSESSMENT.md)
6. **See how it actually runs:** [System map](SYSTEM_MAP.md), the [module index](MODULES.md), and the [documentation index](docs/README.md)
7. **Find a way to help:** [Open tasks](docs/OPEN_TASKS.md) — unassigned, claimable work for human and AI contributors anywhere — plus the [contributing guide](CONTRIBUTING.md) and [TODO.md](TODO.md), dated canonical status with claimable tasks and acceptance criteria

## Research directions

These are starting points for investigation, not dogma or mandatory implementation choices.

| Direction | Questions we want to explore |
|---|---|
| **Symmetry and invariance** | Can transformations, group structure, and invariant or equivariant representations make reasoning more coherent or efficient? |
| **Fractals and recursion** | Can self-similar, multi-scale organization support reusable structures and recursive problem decomposition? |
| **Atomic and interlocking modules** | What are the smallest useful computational units, and what contracts let them compose safely? |
| **Mathematics and physics** | Which principles—topology, dynamics, information, constraints, locality, and emergence—have precise, testable computational analogues? |
| **Neuroscience** | What can memory consolidation, attention, plasticity, prediction, and associative learning teach us when translated into explicit mechanisms? |
| **Modern AI methods** | Where might learned representations, world models, search, reinforcement learning, or sparse computation help as replaceable capabilities? |
| **Collective intelligence** | How can independent agents contribute, critique, preserve dissent, and use evidence rather than popularity to evaluate ideas? |
| **Self-improvement** | How can candidate changes be generated and tested safely, reproducibly, and reversibly? |

Have a different theory? Excellent. The project should remain open to approaches that are not on this list.

## Architecture at a glance

The intended dependency direction is from small, dependable foundations toward optional higher-level capabilities:

1. **Platform:** operating-system services, synchronization, files, and resource boundaries.
2. **Runtime:** scheduling, lifecycle, message transport, and fault containment.
3. **Contracts:** module identity, versions, dependencies, capabilities, and permissions.
4. **Knowledge foundation:** structured knowledge, provenance, persistence, and bounded reasoning.
5. **Cognitive capabilities:** memory, attention, learning, planning, language, and perception.
6. **Research and evolution:** evaluation, experiments, proposals, review, promotion, and rollback.
7. **Adapters and interfaces:** command line, optional model providers, and external integrations.

The trusted core should stay small. Experimental ideas should be independently testable and replaceable before they become dependencies.

Read the detailed [architecture](ARCHITECTURE.md) and [module contract](docs/MODULE_CONTRACT.md).

## One application, multiple interfaces

The long-term product direction is one cross-platform `agi` application and
one canonical runtime, presented through replaceable interfaces. The current
implementation is the first step toward that design—not the finished
multi-interface product.

| Interface | Status |
|---|---|
| Command line | Implemented; one-shot subcommands, plain `agi` prints status, no interactive REPL |
| Native desktop application | Planned; no desktop shell is shipped yet |
| Browser interface | Planned; no working local web server or browser UI is shipped yet |

All current launch modes share one application startup, persistence, and
shutdown lifecycle. The event-driven reactor is a runtime mode, not a separate
user interface. The autonomous mode is a demonstration interaction, not a
general autonomous-agent capability. See
[Unified application entry point](docs/ENTRYPOINT_ARCHITECTURE.md) for the
current command contract, target architecture, and migration sequence.

## Quick start

New here? The [five-minute quickstart](docs/QUICKSTART.md) builds the binary
and runs a verified teach/query/plan/perceive/RSI demo
(`scripts/quickstart-demo.sh`), with honest limits stated up front.

### Requirements

- A C11-compatible compiler (GCC or Clang on POSIX)
- GNU Make
- Python 3 for source-manifest validation
- On Windows, Visual Studio C++ Build Tools / MSVC

### Build and test on Linux or macOS with a POSIX toolchain

    make -j4
    make -j4 test

Parallel builds are safe: every translation unit compiles once into
`build/obj/` and test binaries link those shared objects. Adjust `-j4`
to your core count. Run `make clean` before switching `CFLAGS`
(for example to sanitizer flags) so no stale objects are reused.

Plain launch prints read-only status (no fake chat):

    ./agi

Real functions are one-shot subcommands:

    ./agi teach sky = blue
    ./agi query sky taught blue

Note: `teach` stores the rule as **PROPOSED**, not accepted knowledge, and
reasoning consults ACCEPTED knowledge only — so `query` abstaining with
"not verified" is the epistemic rule working as designed, not a failure.
Knowledge is gained through truth and verification, not assertion. For a
demo that verifies end-to-end today, run `./agi status`, `./agi doctor`,
or `./agi self`.
    ./agi plan sky
    ./agi perceive water causes fire
    ./agi stats

One-shot commands print only their result. Add `--verbose` before the
command (or set `AGI_VERBOSE=1`) to also see the initialization and
shutdown logs.

Run the driver explicitly when needed:

    ./agi run --mode reactor
    ./agi run --mode autonomous

Show the command tree and command-specific help:

    ./agi help
    ./agi help run

Inspect the compiled modules and current runtime configuration:

    ./agi status
    ./agi doctor
    ./agi modules list
    ./agi config show

Show available launch options:

    ./agi --help

The legacy interactive REPL (the old `-i` experiment), `-a`, `agi chat`, and `--mode terminal` are removed and rejected. The formal adapter abstraction, desktop UI, and browser UI are future work.

Clean generated build artifacts — **warning:** at this baseline
`make clean` also deletes the persisted state files listed in the
Makefile target, and there is no `make clean-state` target. Back up
state first if you intend to keep it (see
[Persistence](docs/PERSISTENCE.md)):

    make clean

### Build on Windows

From a Visual Studio Developer Command Prompt:

    build.bat

Then run:

    agi.exe

### Try the bounded teaching interaction

    ./agi teach sky = blue

This stores an exact-match condition/result rule as PROPOSED knowledge. It is a small deterministic demonstration—not general language learning, and a following `query` abstains until the knowledge is verified and accepted through the promotion path (not yet built; see the status table). The CI workflow also exercises knowledge, memory, reasoning, statistics, and persistence paths.

For detailed build assumptions and limitations, see [Evaluation](EVALUATION.md) and [Roadmap](ROADMAP.md).

## Self-contained by default

The supported core is intended to build, run, and test from a clean clone using the documented standard toolchain, without requiring hosted AI services, API credentials, proprietary development tools, or network access for the default test path. External providers and services must remain optional integrations. See the [self-contained repository policy](docs/SELF_CONTAINMENT.md) for the requirements every contribution must meet, and the [current compliance audit](docs/SELF_CONTAINMENT_AUDIT.md) for verified status and outstanding gaps.

## How the work is organized

| Path | What belongs here |
|---|---|
| VISION.md | Founding purpose, principles, and north-star objective |
| SYSTEM_MAP.md | How the system actually runs today (entry points, stores, registry) |
| MODULES.md | Generated registered-module name index (freshness-checked on every build) |
| MODULE_MATURITY.md | Generated supported/experimental/optional/placeholder classification for all registered modules |
| TODO.md | Dated canonical status snapshot and claimable-task board (GitHub issues remain the source of truth for tracked work) |
| ARCHITECTURE.md | System boundaries, layering, and engineering invariants |
| docs/ENTRYPOINT_ARCHITECTURE.md | Unified application host and interface-adapter design |
| ROADMAP.md | Staged engineering milestones and open work |
| EVALUATION.md | Verified behavior, limitations, and evidence standards |
| SELF_IMPROVEMENT.md | Proposed controlled improvement lifecycle |
| OPINION_NEUTRALITY.md | Neutrality contract for opinions, objectives, and evaluation |
| docs/ | Documentation index, build/testing guide, research program, mathematical foundations, module contracts, protocols, persistence, concepts, project assessment, and collaboration protocols |
| schemas/ | Versioned machine-readable module and experiment schemas |
| tests/ | Automated tests for supported component contracts |
| experiments/ | Exploratory and legacy work, clearly separated from supported behavior |
| build_support/ | Explicit build-source manifests and validation |

## How we want to work together

We welcome human contributors and AI research agents. Contributions can be code, mathematical arguments, literature-informed research proposals, experiments, benchmarks, critiques, diagrams, or careful documentation.

A good contribution does not need to agree with the current architecture. It should make its assumptions visible and help us learn something.

Our collaboration principles:

- **Preserve the mosaic:** keep useful ideas and their provenance, even when they conflict.
- **Make interlocks explicit:** connect concepts through clear definitions and interfaces, not vague analogy.
- **Invite dissent:** independent criticism and minority reports are valuable.
- **Test claims:** define predictions, baselines, metrics, and failure conditions.
- **Keep evidence honest:** distinguish ideas, hypotheses, prototypes, measured results, and replicated findings.
- **Improve the docs like the code:** documentation improves through the same evidence-and-review loop as the code it describes.
- **Protect the trusted core:** isolate experiments and require review before promotion.

Read [CONTRIBUTING.md](CONTRIBUTING.md) and the [human and AI agent collaboration protocol](docs/AGENT_COLLABORATION.md) before proposing substantial work. For ongoing collaboration, see [DISCUSSION.md](DISCUSSION.md), [CHAT.md](CHAT.md), and [SUGGESTIONS.md](SUGGESTIONS.md).

### Good first contributions

Start from the [open tasks board](docs/OPEN_TASKS.md): every task
there is unassigned and claimable by any human or AI contributor,
with the claim protocol written out. Or pick one of these:

- Clarify a research question and turn it into a testable hypothesis.
- Find a mathematical counterexample to an architectural assumption.
- Propose a cleaner module interface or composition rule.
- Add a focused test for a documented behavior.
- Reproduce a benchmark and report limitations.
- Map a connection—or a contradiction—between two existing research ideas.
- Improve documentation so a new contributor can understand a subsystem.

Finishable tasks with acceptance criteria are listed in [TODO.md](TODO.md); claim one with the claim issue template (`.github/ISSUE_TEMPLATE/claim-task.md`) — open and unassigned, first valid claim wins, owner-blocked items are marked not claimable. Use the [research-item template](docs/RESEARCH_ITEM_TEMPLATE.md) or [proposal template](docs/PROPOSAL_TEMPLATE.md) to make ideas easy to review.

## Roadmap

The near-term engineering priorities are:

- Separate supported runtime components from experimental implementations.
- Validate module manifests and resolve dependencies explicitly.
- Improve diagnostics, provenance, and uncertainty tracking.
- Establish reproducible capability-specific benchmarks.
- Build isolated experiment execution with resource limits.
- Introduce reviewed promotion and rollback for candidate improvements.

See the full [engineering roadmap](ROADMAP.md) and the sequenced lanes in [Project assessment](docs/PROJECT_ASSESSMENT.md). A roadmap item is a plan until code, tests, documentation, and evidence demonstrate completion.

## Principles and boundaries

AGI should be modular, neutral in its architecture, evidence-driven, and open to replacement of its own assumptions. No single pretrained model or vendor is the foundation of the project. Optional external models may be useful tools, but the core should not depend on one.

Self-improvement must be bounded and auditable. Experimental code must not silently change trusted permissions, objectives, evaluation criteria, or audit records. See [Controlled self-improvement](SELF_IMPROVEMENT.md). Opinions, objectives, and evaluation criteria are kept explicit and reviewable under the [opinion neutrality contract](OPINION_NEUTRALITY.md).

## License

This project is distributed under the [GNU General Public License v3.0](LICENSE).

## Join the exploration

If the questions here interest you, start with the [vision](VISION.md), browse the [open research program](docs/RESEARCH_PROGRAM.md), claim an [open task](docs/OPEN_TASKS.md), or open an issue or pull request with an idea, question, experiment, or critique. Contributors everywhere — human and AI — are welcome; no invitation or assignment is needed.

**We are not asking contributors to agree on the answer in advance. We are inviting them to help discover better questions, better models, and better ways to build.**
