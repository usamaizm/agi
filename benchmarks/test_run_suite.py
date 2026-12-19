#!/usr/bin/env python3
"""Tests for benchmarks/run_suite.py (Lane C bench harness).

Run: python3 benchmarks/test_run_suite.py
Uses only the standard library plus jsonschema (already required by CI).
"""

import json
import os
import subprocess
import sys
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RUNNER = os.path.join(ROOT, "benchmarks", "run_suite.py")
FIXTURE = os.path.join(ROOT, "benchmarks", "fixtures", "v1.json")
LEARNING_FIXTURE = os.path.join(ROOT, "benchmarks", "fixtures", "learning-v1.json")
SUITE_SCHEMA = os.path.join(ROOT, "schemas", "benchmark-suite.schema.json")
RECORD_SCHEMA = os.path.join(ROOT, "schemas", "experiment-record.schema.json")
DIGEST = "a" * 64
REVISION = "abc1234"


def run_runner(extra_args, out_dir, fixture=FIXTURE):
    cmd = [
        sys.executable, RUNNER,
        "--fixture", fixture,
        "--candidate-digest", DIGEST,
        "--parent-revision", REVISION,
        "--out", out_dir,
    ] + extra_args
    return subprocess.run(cmd, capture_output=True, text=True, timeout=120)


class TestRunSuite(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.out = os.path.join(self.tmp.name, "records")

    def tearDown(self):
        self.tmp.cleanup()

    def load_record(self, experiment_id):
        path = os.path.join(self.out, experiment_id + ".json")
        with open(path, "r", encoding="utf-8") as handle:
            return json.load(handle)

    def test_no_adapters_all_inconclusive(self):
        proc = run_runner(["--experiment-id", "test-no-adapters"], self.out)
        self.assertEqual(proc.returncode, 2, proc.stdout + proc.stderr)
        self.assertIn("0/5 cases passed", proc.stdout)
        record = self.load_record("test-no-adapters")
        import jsonschema

        with open(RECORD_SCHEMA, encoding="utf-8") as handle:
            schema = json.load(handle)
        jsonschema.validate(record, schema)  # must conform to the record schema
        self.assertEqual(len(record["checks"]), 5)
        self.assertTrue(all(c["result"] == "inconclusive" for c in record["checks"]))
        self.assertEqual(record["disposition"], "needs_revision")
        self.assertFalse(record["approval"]["approved"])
        self.assertTrue(record["approval"]["required"])

    def test_stub_adapter_passes_one_case(self):
        adapter = os.path.join(self.tmp.name, "stub_adapter.py")
        with open(adapter, "w", encoding="utf-8") as handle:
            handle.write(
                "import json, sys\n"
                "case = json.load(sys.stdin)\n"
                "print(json.dumps(case['expected']))\n"
            )
        adapters_file = os.path.join(self.tmp.name, "adapters.json")
        with open(adapters_file, "w", encoding="utf-8") as handle:
            json.dump({"knowledge.retrieve": [sys.executable, adapter]}, handle)
        proc = run_runner(
            ["--experiment-id", "test-stub", "--adapters", adapters_file], self.out
        )
        self.assertEqual(proc.returncode, 2, proc.stdout + proc.stderr)
        record = self.load_record("test-stub")
        results = {c["id"]: c["result"] for c in record["checks"]}
        self.assertEqual(results["RET-001"], "passed")
        self.assertEqual(results["CON-001"], "inconclusive")
        self.assertEqual(record["candidate_metrics"]["cases_passed"], 1)

    def test_wrong_adapter_output_fails(self):
        adapter = os.path.join(self.tmp.name, "bad_adapter.py")
        with open(adapter, "w", encoding="utf-8") as handle:
            handle.write(
                "import json, sys\n"
                "case = json.load(sys.stdin)\n"
                "out = dict(case['expected']); out['value'] = -1\n"
                "print(json.dumps(out))\n"
            )
        adapters_file = os.path.join(self.tmp.name, "adapters.json")
        with open(adapters_file, "w", encoding="utf-8") as handle:
            json.dump({"knowledge.retrieve": [sys.executable, adapter]}, handle)
        proc = run_runner(
            ["--experiment-id", "test-bad", "--adapters", adapters_file], self.out
        )
        self.assertEqual(proc.returncode, 1, proc.stdout + proc.stderr)
        record = self.load_record("test-bad")
        results = {c["id"]: c["result"] for c in record["checks"]}
        self.assertEqual(results["RET-001"], "failed")
        self.assertEqual(record["disposition"], "rejected")

    def test_refuses_to_overwrite_record(self):
        first = run_runner(["--experiment-id", "test-once"], self.out)
        self.assertEqual(first.returncode, 2, first.stdout + first.stderr)
        second = run_runner(["--experiment-id", "test-once"], self.out)
        self.assertEqual(second.returncode, 3)
        self.assertIn("refusing to overwrite", second.stderr)


    def test_output_limit_is_enforced(self):
        adapter = os.path.join(self.tmp.name, "large_output.py")
        with open(adapter, "w", encoding="utf-8") as handle:
            handle.write("print('x' * (2 * 1024 * 1024))\\n")
        adapters_file = os.path.join(self.tmp.name, "adapters.json")
        with open(adapters_file, "w", encoding="utf-8") as handle:
            json.dump({"knowledge.retrieve": [sys.executable, adapter]}, handle)
        proc = run_runner(
            ["--experiment-id", "test-output-limit", "--adapters", adapters_file],
            self.out,
        )
        self.assertEqual(proc.returncode, 1, proc.stdout + proc.stderr)
        record = self.load_record("test-output-limit")
        results = {c["id"]: c["result"] for c in record["checks"]}
        self.assertEqual(results["RET-001"], "failed")

    def test_memory_limit_is_enforced(self):
        adapter = os.path.join(self.tmp.name, "large_memory.py")
        with open(adapter, "w", encoding="utf-8") as handle:
            handle.write("payload = bytearray(128 * 1024 * 1024)\\n")
            handle.write("print('{}')\\n")
        adapters_file = os.path.join(self.tmp.name, "adapters.json")
        with open(adapters_file, "w", encoding="utf-8") as handle:
            json.dump({"knowledge.retrieve": [sys.executable, adapter]}, handle)
        proc = run_runner(
            ["--experiment-id", "test-memory-limit", "--adapters", adapters_file],
            self.out,
        )
        self.assertEqual(proc.returncode, 1, proc.stdout + proc.stderr)
        record = self.load_record("test-memory-limit")
        results = {c["id"]: c["result"] for c in record["checks"]}
        self.assertEqual(results["RET-001"], "failed")

    # Milestone D, D0: the learning suite (v1.1).
    def test_learning_suite_validates(self):
        import jsonschema

        with open(LEARNING_FIXTURE, encoding="utf-8") as handle:
            suite = json.load(handle)
        with open(SUITE_SCHEMA, encoding="utf-8") as handle:
            schema = json.load(handle)
        jsonschema.validate(suite, schema)
        self.assertEqual(suite["suite_version"], "1.1.0")
        self.assertEqual(suite["status"], "specification_only")
        # Five families, twelve cases, one per family per split.
        families = {}
        for task in suite["tasks"]:
            families.setdefault(task["family"], []).append(task["id"])
        self.assertEqual(len(suite["tasks"]), 12)
        self.assertEqual(
            sorted(families),
            [
                "learning_forgetting",
                "learning_poisoning",
                "learning_prediction",
                "learning_recall",
                "learning_skill",
            ],
        )
        self.assertEqual(len(families["learning_prediction"]), 4)
        self.assertEqual(len(families["learning_recall"]), 2)
        self.assertEqual(len(families["learning_skill"]), 2)
        self.assertEqual(len(families["learning_forgetting"]), 2)
        self.assertEqual(len(families["learning_poisoning"]), 2)
        splits = {}
        for task in suite["tasks"]:
            splits.setdefault(task["split"], []).append(task["id"])
        self.assertEqual(len(splits["train"]), 6)
        self.assertEqual(len(splits["held_out"]), 6)

    def test_abstaining_adapter_is_inconclusive_not_pass_or_fail(self):
        adapter = os.path.join(self.tmp.name, "abstain_adapter.py")
        with open(adapter, "w", encoding="utf-8") as handle:
            handle.write(
                "import json\n"
                "print(json.dumps({'status': 'abstained',"
                " 'reason': 'insufficient evidence'}))\n"
            )
        adapters_file = os.path.join(self.tmp.name, "adapters.json")
        with open(adapters_file, "w", encoding="utf-8") as handle:
            json.dump({"knowledge.retrieve": [sys.executable, adapter]}, handle)
        proc = run_runner(
            ["--experiment-id", "test-abstain", "--adapters", adapters_file], self.out
        )
        self.assertEqual(proc.returncode, 2, proc.stdout + proc.stderr)
        record = self.load_record("test-abstain")
        results = {c["id"]: c for c in record["checks"]}
        self.assertEqual(results["RET-001"]["result"], "inconclusive")
        self.assertIn("adapter abstained", results["RET-001"]["details"])
        metrics = record["candidate_metrics"]
        self.assertEqual(metrics["cases_passed"], 0)
        self.assertEqual(metrics["cases_failed"], 0)
        self.assertEqual(metrics["cases_abstained"], 1)
        self.assertEqual(metrics["cases_inconclusive"], 5)
        self.assertEqual(record["disposition"], "needs_revision")

    def test_split_selection_runs_only_labelled_tasks(self):
        proc = run_runner(
            ["--experiment-id", "test-held-out", "--split", "held_out"],
            self.out,
            fixture=LEARNING_FIXTURE,
        )
        self.assertEqual(proc.returncode, 2, proc.stdout + proc.stderr)
        self.assertIn("0/6 cases passed", proc.stdout)
        record = self.load_record("test-held-out")
        self.assertEqual(
            sorted(c["id"] for c in record["checks"]),
            ["FRG-002", "LRN-003", "LRN-004", "PSN-002", "RCL-002", "SKL-002"],
        )
        self.assertEqual(record["candidate_metrics"]["cases_excluded_by_split"], 6)
        self.assertEqual(record["candidate_metrics"]["cases_total"], 6)

    def test_split_selection_with_no_labelled_tasks_refuses(self):
        # v1 tasks carry no split label; unlabelled is never held out.
        proc = run_runner(
            ["--experiment-id", "test-empty-split", "--split", "held_out"], self.out
        )
        self.assertEqual(proc.returncode, 3, proc.stdout + proc.stderr)
        self.assertIn("refusing to report a score", proc.stderr)
        self.assertFalse(
            os.path.exists(os.path.join(self.out, "test-empty-split.json"))
        )

    def test_duplicate_task_ids_refuse(self):
        with open(FIXTURE, encoding="utf-8") as handle:
            suite = json.load(handle)
        suite["tasks"].append(dict(suite["tasks"][0]))
        dup_fixture = os.path.join(self.tmp.name, "dup.json")
        with open(dup_fixture, "w", encoding="utf-8") as handle:
            json.dump(suite, handle)
        proc = run_runner(
            ["--experiment-id", "test-dup"], self.out, fixture=dup_fixture
        )
        self.assertEqual(proc.returncode, 3, proc.stdout + proc.stderr)
        self.assertIn("duplicate task ids", proc.stderr)

    def test_learning_no_adapters_all_inconclusive(self):
        # No adapter is registered for the learning operations yet (D0
        # deviation 11): a bare run reports all twelve cases
        # inconclusive, exactly like the v1.0 suite. Adapters are a
        # D3/D5 item; registering the C test binaries would be wrong
        # because they do not speak the adapter protocol.
        proc = run_runner(
            ["--experiment-id", "test-learning-no-adapters"],
            self.out,
            fixture=LEARNING_FIXTURE,
        )
        self.assertEqual(proc.returncode, 2, proc.stdout + proc.stderr)
        self.assertIn("0/12 cases passed", proc.stdout)
        record = self.load_record("test-learning-no-adapters")
        import jsonschema

        with open(RECORD_SCHEMA, encoding="utf-8") as handle:
            schema = json.load(handle)
        jsonschema.validate(record, schema)
        self.assertEqual(len(record["checks"]), 12)
        self.assertTrue(all(c["result"] == "inconclusive" for c in record["checks"]))
        self.assertEqual(record["disposition"], "needs_revision")
        self.assertEqual(record["benchmark"]["suite_id"], "agi.learning.deterministic")
        self.assertEqual(record["benchmark"]["suite_version"], "1.1.0")


if __name__ == "__main__":
    unittest.main(verbosity=2)
