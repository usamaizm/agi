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
RECORD_SCHEMA = os.path.join(ROOT, "schemas", "experiment-record.schema.json")
DIGEST = "a" * 64
REVISION = "abc1234"


def run_runner(extra_args, out_dir):
    cmd = [
        sys.executable, RUNNER,
        "--fixture", FIXTURE,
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


if __name__ == "__main__":
    unittest.main(verbosity=2)
