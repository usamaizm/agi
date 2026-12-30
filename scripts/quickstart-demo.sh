#!/bin/sh
# quickstart-demo.sh - five-minute build/run/teach/query/RSI demo.
#
# Builds ./agi if needed, then runs the one-shot commands documented in
# docs/QUICKSTART.md inside a throwaway state directory, so the demo never
# reads or overwrites state files (*.dat) in your working tree. Each step
# asserts on the exact line the current binary prints; if behavior changes,
# this script fails loudly instead of silently drifting from the docs.
#
# Usage:
#   scripts/quickstart-demo.sh [--no-build] [--keep-state]
#
# Honest limits (see docs/QUICKSTART.md): this is a research prototype, not
# a finished AGI. Taught rules enter PROPOSED-only, so `query` abstains
# rather than answering from unverified knowledge. RSI here is proposal
# record-keeping in-process only; nothing is executed or integrated, and
# there is no `agi rsi cycle` command in this tree.

set -eu

build=1
keep_state=0
for arg in "$@"; do
    case "$arg" in
        --no-build) build=0 ;;
        --keep-state) keep_state=1 ;;
        -h|--help)
            sed -n '2,20p' "$0"
            exit 0
            ;;
        *)
            echo "quickstart-demo: unknown argument: $arg" >&2
            exit 2
            ;;
    esac
done

repo_root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$repo_root"

if [ "$build" -eq 1 ]; then
    echo "== Building (make -j4; first build compiles every module) =="
    make -j4 >/dev/null
    echo "build: OK"
fi

if [ ! -x ./agi ]; then
    echo "quickstart-demo: ./agi not found; run without --no-build first" >&2
    exit 1
fi
agi="$repo_root/agi"

state_dir=$(mktemp -d)
if [ "$keep_state" -eq 0 ]; then
    trap 'rm -rf "$state_dir"' EXIT INT TERM
fi
echo "== Demo state directory (isolated): $state_dir =="

failures=0

# run_step <label> <expected-substring> <args...>
# Runs one command in the state directory, prints only the lines that carry
# the result (one-shot output is quiet by default; --verbose restores logs), and
# checks that the expected line is present.
run_step() {
    label=$1
    expected=$2
    shift 2
    echo
    echo "-- $label"
    echo "   \$ ./agi $*"
    output=$(cd "$state_dir" && "$agi" "$@" 2>&1) || {
        echo "   FAIL: command exited nonzero"
        failures=$((failures + 1))
        return
    }
    printf '%s\n' "$output" \
        | grep -E '^\[(AGI|Plan|Self|RSI|Platonic|Doctor)\]|^Application:|^Compiled module IDs:|^Interface:|capability ' \
        | sed 's/^/   /' || true
    case "$output" in
        *"$expected"*) echo "   OK" ;;
        *)
            echo "   FAIL: expected line not found: $expected"
            failures=$((failures + 1))
            ;;
    esac
}

run_step "Status: what is compiled in" \
    "Compiled module IDs: 269" status

run_step "Doctor: supported vs unavailable, stated plainly" \
    "[Doctor] NOT AVAILABLE: desktop and browser adapters are not implemented." \
    doctor

# The related word is chosen at random from connected concepts
# (semantic_web_random_connected), so assert only the stable prefix.
run_step "Perceive one line through the bus" \
    "[AGI] Water relates to " \
    perceive water causes steam

run_step "Teach one rule (stored PROPOSED-only)" \
    "[AGI] I will remember the complete rule: sky = blue" \
    teach sky = blue

# Knowledge enters PROPOSED and reasoning reads ACCEPTED only, so the
# honest answer to a just-taught rule is an abstention, not a verification.
run_step "Query it back: abstains, because PROPOSED is not verified" \
    "[AGI] ask: sky taught blue -> not verified (chain consult abstained)" \
    query sky taught blue

run_step "Plan: a step is offered, not executed" \
    "[Plan] Step offered, not executed or advanced" \
    plan sky

run_step "Self-model: capabilities with evidence and limits" \
    "capability knowledge-promotion" \
    self

run_step "RSI status: record-keeping only" \
    "[RSI] proposals=0 ledger=0 (record-keeping only" \
    rsi status

run_step "RSI propose: pre-registered bar, nothing executed" \
    "[RSI] Proposal 1 recorded at stage proposed" \
    rsi propose demo-target abc123 0.01 0 10

run_step "Platonic self-check: synthetic anchors only" \
    "[Platonic] synthetic-anchor alignment" \
    platonic check

echo
if [ "$failures" -ne 0 ]; then
    echo "quickstart-demo: $failures step(s) FAILED"
    exit 1
fi
echo "quickstart-demo: all steps OK"
echo "Next: docs/QUICKSTART.md explains what each step does and does not prove."
if [ "$keep_state" -eq 1 ]; then
    echo "State kept in: $state_dir"
fi
