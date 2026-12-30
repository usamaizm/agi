# Quickstart: five minutes from clone to a running demo

This page gets a new contributor — human or agent — from a fresh clone to a
built binary and a short, verified tour of what the prototype actually does
today. Every command and output line below was run against the tree this
page ships with; the demo script asserts on those lines, so if behavior
changes, the script fails instead of the documentation silently drifting.

**Honest framing first:** this is a research prototype, not a finished AGI.
The demo shows real, bounded mechanisms — one-shot commands, PROPOSED-only
knowledge entry, an abstaining query, a self-model that reports its own
limits, and RSI proposal record-keeping. It does not show general
intelligence, open-ended learning, or autonomous self-modification. See
[Evaluation](../EVALUATION.md) for evidence and
[module maturity](../MODULE_MATURITY.md) for classification.

## Requirements

- A C11-compatible compiler (GCC or Clang on POSIX) and GNU Make
- Python 3 (source-manifest validation during the build)
- Windows: Visual Studio C++ Build Tools / MSVC, then `build.bat`
  (the demo script below is POSIX `sh`; on Windows run the commands by hand)

## The one-command demo

```sh
scripts/quickstart-demo.sh
```

The script builds `./agi` if needed (`--no-build` skips that), then runs
each step below inside a throwaway state directory, so it never reads or
overwrites the `*.dat` state files in your working tree. It prints only the
result lines — one-shot commands print only their result by default
(`--verbose` / `AGI_VERBOSE=1` restores the module-registration log) —
and exits nonzero if any expected line is missing.

Timing: the first build compiles every module. On a small 1.5-CPU VM that
took about 2 minutes 40 seconds with `make -j4`; on a typical desktop it is
faster, and later builds reuse unchanged objects. The demo steps themselves
take a few seconds in total.

## Step by step

Build, then look at what you have:

```sh
make -j4
./agi status
./agi doctor
```

```text
Application: AGI Kernel v0.1.0
Compiled module IDs: 269
Interface: one-shot commands (no interactive REPL)
[Doctor] NOT AVAILABLE: desktop and browser adapters are not implemented.
```

`status` is read-only and `doctor` states plainly what is not implemented —
there is no fake chat and no desktop UI. Plain `./agi` prints status too.

Teach one rule, then ask about it:

```sh
./agi teach sky = blue
./agi query sky taught blue
```

```text
[AGI] I will remember the complete rule: sky = blue
[AGI] ask: sky taught blue -> not verified (chain consult abstained)
```

That abstention is the design working, not a bug to hide: taught knowledge
enters **PROPOSED-only**, and reasoning consults **ACCEPTED** knowledge
only, so a just-taught rule is a candidate, not a verified fact. Knowledge
is gained through truth-seeking and verification, not assertion. Promotion
from PROPOSED to ACCEPTED is deliberately not wired up yet.

Plan:

```sh
./agi plan sky
```

```text
[Plan] Ask what sky means.
[Plan] Step offered, not executed or advanced; it advances only on a verified outcome.
```

Planning offers steps without executing them.

Perceive one line (the demo runs this before teaching; order does not
matter for the point being made):

```sh
./agi perceive water causes steam
```

```text
[AGI] Water relates to steam.
```

Perception routes one line through the message bus into cognition. It is
crude pattern handling, not open-ended language understanding: the related
word is picked at random from connected concepts, so repeated runs may
print "causes" instead of "steam". The demo script therefore asserts only
the stable `[AGI] Water relates to ` prefix.

Ask the system about itself:

```sh
./agi self
./agi goals
```

```text
[Self] self_map nodes=275 edges=5 (tiers unclaimed: audit not compiled in)
[Self] world_model facts proposed=0 accepted=0 (none invented by this command)
       capability knowledge-promotion level=3 evidence=0 limit: teach/import enter PROPOSED only; promotion undecided
```

The self-model reports capabilities with evidence counts and named limits,
and invents no world facts. Treat any capability line as a claim to check
against [Evaluation](../EVALUATION.md), not as proof.

Recursive self-improvement, as it exists today:

```sh
./agi rsi status
./agi rsi propose demo-target abc123 0.01 0 10
```

```text
[RSI] proposals=0 ledger=0 (record-keeping only; promotion integrates no code, state is in-process)
[RSI] Proposal 1 recorded at stage proposed with pre-registered bar (in-process only, nothing executed).
```

This is the proposal-record slice: a candidate change is recorded against a
pre-registered bar (minimum gain, maximum regressions, minimum samples).
Nothing is executed, evaluated, promoted, or integrated by these commands,
state does not persist across invocations, and there is no
`agi rsi cycle` command in this tree. The wider loop design is in
[RSI game plan](RSI_GAMEPLAN.md) and [RSI loop](RSI_LOOP.md); read those
for what is designed versus what is implemented.

One synthetic self-check:

```sh
./agi platonic check
```

```text
[Platonic] synthetic-anchor alignment mean_cosine=1.000000 min_cosine=1.000000 (machinery check only; no external model space claimed)
```

## What this demo does not prove

- **Not general intelligence.** Exact-match taught rules, pattern perception,
  and offered plan steps are bounded mechanisms.
- **Not verified knowledge.** Everything taught or perceived here is
  PROPOSED; the query abstention above is the system refusing to treat
  assertion as truth.
- **Not self-modification.** RSI commands record proposals in-process only.
  No shipped code is changed, built, or evaluated by the demo.
- **Not module capability.** 269 compiled module IDs is an inventory count.
  Many handlers are state/validate-only; see
  [module maturity](../MODULE_MATURITY.md).
- **Not hardware readiness.** Nothing here measures a target device.

## Next steps

- Run the test suite: `make test` (see [Build and testing](BUILD_AND_TESTING.md)).
- Read the [agent guide](AGENT_GUIDE.md) for task-to-file navigation, and
  [agent onboarding](AGENT_ONBOARDING.md) for lane claims and proposals.
- Pick work from the [contributing guide](../CONTRIBUTING.md); keep changes
  narrow, verified, and honest about limits.
