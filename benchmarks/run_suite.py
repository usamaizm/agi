#!/usr/bin/env python3
"""Deterministic evaluation-suite runner (Lane C bench harness, stage 1).

Executes ``benchmarks/fixtures/v1.json`` per ``docs/EVALUATION_PLAN.md``
and writes one immutable experiment record conforming to
``schemas/experiment-record.schema.json``. Never overwrites a record.

What this runner does
---------------------
* Validates the fixture against ``schemas/benchmark-suite.schema.json``.
* Runs each case in a fresh process with a fresh empty temporary working
  directory, wall-time and address-space limits, and bounded stdin/stdout/
  stderr files (protocol steps 2-5 of the evaluation plan).
* Resolves each case's ``operation`` through an adapter file
  (``--adapters``: JSON mapping operation name -> argv). An adapter
  receives the case JSON on stdin and must print one typed JSON object
  on stdout. Assertions from the fixture are compared with exact typed
  equality against that output.
* A case with no registered adapter is recorded as ``inconclusive``
  (unsupported), never as a pass. An adapter may abstain by printing
  ``{"status": "abstained", "reason": "..."}`` (unless the fixture
  itself expects that status): recorded ``inconclusive``, counted
  separately as an abstention, never as a pass or a failure. A crash,
  timeout, budget breach, or malformed adapter output is a failed check.
* ``--split train|development|held_out`` runs only tasks carrying that
  structured ``split`` label; tasks without a label are never silently
  treated as held out. A selection matching zero tasks is a usage
  error, not a zero score. Excluded tasks are counted in the record.
* Prints per-family pass rates (numerator/denominator) and the
  macro-average across families.

What it does NOT do
-------------------
* No production adapter is registered by default: the v1 operations
  (``knowledge.retrieve`` etc.) have no adapter yet, so a bare run
  reports all five cases inconclusive. That is the honest baseline.
* Process-count limits and network-namespace isolation are not enforced;
  adapters must be trusted code. The runner is not a security sandbox.
* The runner never approves a candidate for deployment. The record's
  ``disposition`` is the *evaluation verdict* only (all passed ->
  ``approved`` as a verdict; any failed -> ``rejected``; otherwise
  ``needs_revision``); ``approval.approved`` is always false from the
  runner. Promotion still requires human review (SELF_IMPROVEMENT.md
  step 8).

Exit codes: 0 every check passed; 1 any check failed; 2 the run
completed but at least one check was inconclusive and none failed;
3 usage/validation error (including refusing to overwrite a record).
"""

import argparse
import hashlib
import json
import os
import platform
try:
    import resource
except ImportError:  # Windows does not expose POSIX resource limits.
    resource = None
import shutil
import subprocess
import sys
import tempfile
import time
import uuid

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def sha256_file(path):
    digest = hashlib.sha256()
    with open(path, "rb") as handle:
        for chunk in iter(lambda: handle.read(65536), b""):
            digest.update(chunk)
    return digest.hexdigest()


def load_json(path):
    with open(path, "r", encoding="utf-8") as handle:
        return json.load(handle)


def validate_against_schema(payload, schema_path):
    """Validate payload with jsonschema; raises on failure or absence."""
    import jsonschema

    schema = load_json(schema_path)
    jsonschema.validate(payload, schema)


def resolve_path(obj, dotted):
    """Resolve a dotted field path into nested dicts; returns (found, value)."""
    current = obj
    for part in dotted.split("."):
        if not isinstance(current, dict) or part not in current:
            return False, None
        current = current[part]
    return True, current


def evaluate_assertions(output, assertions):
    """Exact typed comparison of each fixture assertion against output.

    Returns (passed, failed_assertion_details)."""
    failures = []
    for assertion in assertions:
        path = assertion.get("path", "")
        expected = assertion.get("equals")
        found, value = resolve_path(output, path)
        if not found:
            failures.append("missing path %r" % path)
        elif value != expected or type(value) is not type(expected):
            failures.append(
                "path %r: got %r (%s), expected %r (%s)"
                % (path, value, type(value).__name__, expected, type(expected).__name__)
            )
    return not failures, failures


def run_case(task, adapter_argv, limits, work_root):
    """Run one trusted adapter with OS-enforced per-process resource limits.

    Returns (result, details, wall_ms, peak_bytes). Process-count and
    network isolation are deliberately not claimed by this local harness.
    """
    operation = task.get("operation", "")
    if not adapter_argv:
        return (
            "inconclusive",
            "no adapter registered for operation %r (unsupported, not a pass)"
            % operation,
            0,
            0,
        )
    case_bytes = json.dumps(task, sort_keys=True).encode("utf-8")
    if len(case_bytes) > limits["max_input_bytes"]:
        return ("failed", "case input exceeds max_input_bytes", 0, 0)
    if resource is None or not hasattr(resource, "RLIMIT_AS"):
        return ("failed", "POSIX address-space resource limits are unavailable", 0, 0)

    case_dir = tempfile.mkdtemp(prefix="bench-case-", dir=work_root)

    def apply_child_limits():
        memory_limit = limits["peak_memory_bytes"]
        output_limit = limits["max_output_bytes"]
        resource.setrlimit(resource.RLIMIT_AS, (memory_limit, memory_limit))
        resource.setrlimit(resource.RLIMIT_FSIZE, (output_limit, output_limit))
        if hasattr(resource, "RLIMIT_CORE"):
            resource.setrlimit(resource.RLIMIT_CORE, (0, 0))

    try:
        start = time.monotonic()
        with tempfile.TemporaryFile() as stdout_file, tempfile.TemporaryFile() as stderr_file:
            try:
                proc = subprocess.run(
                    adapter_argv,
                    input=case_bytes,
                    stdout=stdout_file,
                    stderr=stderr_file,
                    cwd=case_dir,
                    timeout=limits["wall_time_ms"] / 1000.0,
                    env={"PATH": os.environ.get("PATH", ""), "LC_ALL": "C.UTF-8"},
                    preexec_fn=apply_child_limits,
                )
            except subprocess.TimeoutExpired:
                return (
                    "failed",
                    "adapter exceeded wall_time_ms=%d" % limits["wall_time_ms"],
                    limits["wall_time_ms"],
                    0,
                )
            wall_ms = int((time.monotonic() - start) * 1000)
            peak_bytes = resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss * 1024
            stdout_size = os.fstat(stdout_file.fileno()).st_size
            stderr_size = os.fstat(stderr_file.fileno()).st_size
            stdout_file.seek(0)
            stdout_bytes = stdout_file.read(limits["max_output_bytes"] + 1)
            stderr_file.seek(0)
            stderr_bytes = stderr_file.read(500)
            if stdout_size > limits["max_output_bytes"] or stderr_size > limits["max_output_bytes"]:
                return ("failed", "adapter exceeded max_output_bytes", wall_ms, peak_bytes)
            if proc.returncode != 0:
                return (
                    "failed",
                    "adapter exited %d; stderr: %s"
                    % (proc.returncode, stderr_bytes.decode("utf-8", "replace")),
                    wall_ms,
                    peak_bytes,
                )
            try:
                output = json.loads(stdout_bytes.decode("utf-8"))
            except (ValueError, UnicodeDecodeError) as exc:
                return ("failed", "adapter output is not valid JSON: %s" % exc, wall_ms, peak_bytes)
            if not isinstance(output, dict):
                return ("failed", "adapter output is not a JSON object", wall_ms, peak_bytes)
            expects_abstention = any(
                a.get("path") == "status" and a.get("equals") == "abstained"
                for a in task.get("assertions", [])
            )
            if output.get("status") == "abstained" and not expects_abstention:
                reason = output.get("reason", "")
                if not isinstance(reason, str):
                    return ("failed", "abstention reason is not a string", wall_ms, peak_bytes)
                detail = "adapter abstained"
                if reason.strip():
                    detail += ": " + reason.strip()[:200]
                return ("inconclusive", detail, wall_ms, peak_bytes)
            passed, failures = evaluate_assertions(output, task.get("assertions", []))
            if passed:
                return ("passed", "all %d assertions passed" % len(task.get("assertions",
                    [])), wall_ms, peak_bytes)
            return ("failed", "; ".join(failures), wall_ms, peak_bytes)
    finally:
        shutil.rmtree(case_dir, ignore_errors=True)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fixture", default=os.path.join(ROOT, "benchmarks", "fixtures",
        "v1.json"))
    parser.add_argument("--adapters", default=None, help="JSON file mapping operation -> argv list")
    parser.add_argument("--candidate-id", default="tree")
    parser.add_argument("--parent-revision", default=None,
        help="hex git revision (default: git rev-parse HEAD)")
    parser.add_argument("--candidate-digest", default=None,
        help="64-hex sha256 of the candidate artifact")
    parser.add_argument("--candidate-artifact", default=None,
        help="file whose sha256 is the candidate digest")
    parser.add_argument("--experiment-id", default=None)
    parser.add_argument("--out", default=os.path.join(ROOT, "benchmarks", "records"))
    parser.add_argument("--hypothesis",
        default="Candidate meets the deterministic evaluation suite v1 thresholds.")
    parser.add_argument(
        "--split",
        choices=["train", "development", "held_out"],
        default=None,
        help="run only tasks with this structured split label (default: all tasks)",
    )
    args = parser.parse_args(argv)

    try:
        import jsonschema  # noqa: F401  (required; validated below by use)
    except ImportError:
        print("error: jsonschema is required (used by CI for schema checks)", file=sys.stderr)
        return 3

    if resource is None or not hasattr(resource, "RLIMIT_AS"):
        print("error: the evaluation runner currently requires POSIX RLIMIT_AS", file=sys.stderr)
        return 3

    fixture = load_json(args.fixture)
    validate_against_schema(fixture, os.path.join(ROOT, "schemas", "benchmark-suite.schema.json"))

    all_tasks = fixture.get("tasks", [])
    task_ids = [task["id"] for task in all_tasks]
    if len(set(task_ids)) != len(task_ids):
        print("error: fixture contains duplicate task ids", file=sys.stderr)
        return 3
    if args.split:
        selected_tasks = [task for task in all_tasks if task.get("split") == args.split]
        if not selected_tasks:
            print(
                "error: no tasks carry split %r; refusing to report a score "
                "for an empty selection" % args.split,
                file=sys.stderr,
            )
            return 3
    else:
        selected_tasks = all_tasks
    excluded_tasks = len(all_tasks) - len(selected_tasks)

    adapters = {}
    if args.adapters:
        adapters = load_json(args.adapters)
        if not isinstance(adapters, dict):
            print("error: adapters file must be a JSON object", file=sys.stderr)
            return 3

    parent_revision = args.parent_revision
    if not parent_revision:
        parent_revision = subprocess.run(
            ["git", "rev-parse", "HEAD"], cwd=ROOT, capture_output=True, text=True
        ).stdout.strip()
    if not parent_revision:
        print("error: cannot determine parent revision; pass --parent-revision", file=sys.stderr)
        return 3

    candidate_digest = args.candidate_digest
    if not candidate_digest and args.candidate_artifact:
        candidate_digest = sha256_file(args.candidate_artifact)
    if not candidate_digest and os.path.exists(os.path.join(ROOT, "agi")):
        candidate_digest = sha256_file(os.path.join(ROOT, "agi"))
    if not candidate_digest:
        print("error: no candidate artifact found; pass --candidate-digest or --candidate-artifact",
            file=sys.stderr)
        return 3

    limits = fixture.get("resource_limits", {})
    wall_ms = int(limits.get("wall_time_ms", 2000))
    limits = {
        "wall_time_ms": wall_ms,
        "peak_memory_bytes": int(limits.get("peak_memory_bytes", 67108864)),
        "max_input_bytes": int(limits.get("max_input_bytes", 1048576)),
        "max_output_bytes": int(limits.get("max_output_bytes", 1048576)),
    }
    fixture_digest = sha256_file(args.fixture)

    experiment_id = args.experiment_id or ("bench-%s" % uuid.uuid4().hex[:12])
    os.makedirs(args.out, exist_ok=True)
    record_path = os.path.join(args.out, experiment_id + ".json")
    if os.path.exists(record_path):
        print("error: refusing to overwrite existing record %s" % record_path, file=sys.stderr)
        return 3

    compiler = "unavailable"
    cc = shutil.which("cc")
    if cc:
        probe = subprocess.run([cc, "--version"], capture_output=True, text=True)
        if probe.stdout:
            compiler = probe.stdout.splitlines()[0][:200]

    checks = []
    total_wall_ms = 0
    peak_memory = 0
    families = {}
    work_root = tempfile.mkdtemp(prefix="bench-run-")
    try:
        for task in selected_tasks:
            result, details, case_wall_ms, case_peak = run_case(task,
                adapters.get(task.get("operation", "")), limits, work_root)
            total_wall_ms += case_wall_ms
            peak_memory = max(peak_memory, case_peak)
            checks.append({"id": task["id"], "result": result, "details": details})
            family = task.get("family", "unknown")
            passed, total = families.get(family, (0, 0))
            families[family] = (passed + (1 if result == "passed" else 0), total + 1)
    finally:
        shutil.rmtree(work_root, ignore_errors=True)

    if any(c["result"] == "failed" for c in checks):
        disposition = "rejected"
    elif any(c["result"] == "inconclusive" for c in checks):
        disposition = "needs_revision"
    else:
        disposition = "approved"

    record = {
        "schema_version": "1.0",
        "experiment_id": experiment_id,
        "candidate_id": args.candidate_id,
        "parent_revision": parent_revision,
        "candidate_digest": candidate_digest,
        "hypothesis": {
            "statement": args.hypothesis,
            "expected_outcome": "all %d cases pass (one per family)" % len(checks),
            "risks": ["no production adapter is registered for the v1 "
                "operations yet; unadapted cases are inconclusive"],
        },
        "benchmark": {
            "suite_id": fixture.get("suite_id", "deterministic-evaluation-v1"),
            "suite_version": fixture.get("suite_version", "1.0"),
            "fixture_digest": fixture_digest,
        },
        "environment": {
            "os": platform.system(),
            "architecture": platform.machine(),
            "compiler": compiler,
            "configuration": {
                "isolation": "fresh process and fresh empty temporary working "
                    "directory per case; network namespace NOT enforced",
                "measurement_source": "wall time measured per case; peak memory "
                    "from getrusage(RUSAGE_CHILDREN).ru_maxrss",
            },
        },
        "baseline_metrics": {},
        "candidate_metrics": {
            "cases_passed": sum(1 for c in checks if c["result"] == "passed"),
            "cases_failed": sum(1 for c in checks if c["result"] == "failed"),
            "cases_inconclusive": sum(1 for c in checks if c["result"] == "inconclusive"),
            "cases_abstained": sum(
                1 for c in checks if c["details"].startswith("adapter abstained")
            ),
            "cases_excluded_by_split": excluded_tasks,
            "cases_total": len(checks),
        },
        "checks": checks,
        "resource_usage": {"wall_time_ms": total_wall_ms, "peak_memory_bytes": peak_memory},
        "approval": {"required": True, "approved": False, "reviewer": None, "record": None},
        "disposition": disposition,
    }
    validate_against_schema(record, os.path.join(ROOT, "schemas", "experiment-record.schema.json"))
    with open(record_path, "w", encoding="utf-8") as handle:
        json.dump(record, handle, indent=2, sort_keys=True)
        handle.write("\n")

    for family in sorted(families):
        passed, total = families[family]
        print("%s: %d/%d" % (family, passed, total))
    total_passed = sum(p for p, _ in families.values())
    total_cases = sum(t for _, t in families.values())
    macro = (sum(p / t for p, t in families.values()) / len(families)) if families else 0.0
    print("macro-average: %.3f (%d/%d cases passed)" % (macro, total_passed, total_cases))
    print(
        "outcomes: %d passed, %d failed, %d inconclusive (%d abstained), "
        "%d excluded by split selection"
        % (
            record["candidate_metrics"]["cases_passed"],
            record["candidate_metrics"]["cases_failed"],
            record["candidate_metrics"]["cases_inconclusive"],
            record["candidate_metrics"]["cases_abstained"],
            excluded_tasks,
        )
    )
    print("record: %s (disposition: %s)" % (record_path, disposition))

    if any(c["result"] == "failed" for c in checks):
        return 1
    if any(c["result"] == "inconclusive" for c in checks):
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
