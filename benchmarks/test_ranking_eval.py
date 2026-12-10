#!/usr/bin/env python3
"""Unit tests for held-out ranked-retrieval evaluation metrics."""

import contextlib
import io
import json
import os
import tempfile
import unittest

from ranking_eval import evaluate, main, validate_dataset


def fixture():
    return {
        "schema_version": "1.0",
        "suite_id": "synthetic-ranking-v1",
        "label_provenance": "Synthetic labels for evaluator unit tests only; not independent judgments.",
        "queries": [
            {
                "query_id": "train-1", "family": "facts", "split": "train",
                "judgment_source": "synthetic-test",
                "relevant_assertion_ids": ["a", "b"],
                "retrieved": [{"assertion_id": "a", "provenance_trace": ["src:a"]}],
            },
            {
                "query_id": "held-1", "family": "facts", "split": "held_out",
                "judgment_source": "synthetic-test",
                "relevant_assertion_ids": ["a", "b"],
                "retrieved": [
                    {"assertion_id": "x", "provenance_trace": ["src:x"]},
                    {"assertion_id": "a", "provenance_trace": ["src:a", "rule:1"]},
                    {"assertion_id": "y", "provenance_trace": []},
                ],
            },
            {
                "query_id": "held-2", "family": "causal", "split": "held_out",
                "judgment_source": "synthetic-test",
                "relevant_assertion_ids": ["c"],
                "retrieved": [
                    {"assertion_id": "c", "provenance_trace": ["src:c"]},
                ],
            },
            {
                "query_id": "held-3", "family": "facts", "split": "held_out",
                "judgment_source": "synthetic-test",
                "relevant_assertion_ids": ["a", "b"],
                "retrieved": [
                    {"assertion_id": "a", "provenance_trace": ["src:a"]},
                    {"assertion_id": "b", "provenance_trace": ["src:b"]},
                ],
            },
        ],
        "contradictions": [
            {
                "query_id": "held-1",
                "contradictory_assertion_ids": ["a", "b"],
            }
        ],
    }


class TestRankingEval(unittest.TestCase):
    def test_scores_only_held_out_and_reports_macro_and_micro(self):
        report = evaluate(fixture())
        self.assertEqual(report["held_out_query_count"], 3)
        self.assertEqual(report["excluded_query_count"], 1)
        self.assertAlmostEqual(report["metrics"]["per_query"]["held-1"]["precision_at_5"], 0.2)
        self.assertAlmostEqual(report["metrics"]["per_query"]["held-1"]["recall_at_10"], 0.5)
        self.assertAlmostEqual(report["metrics"]["per_query"]["held-1"]["mrr"], 0.5)
        self.assertAlmostEqual(
            report["metrics"]["per_query"]["held-1"]["provenance_trace_completeness_at_10"],
            2.0 / 3.0,
        )
        # facts family mean P@5 is (0.2 + 0.4) / 2 = 0.3; causal is 0.2, so
        # macro is 0.25 while micro is (0.2 + 0.2 + 0.4) / 3 = 0.8 / 3.
        self.assertAlmostEqual(report["metrics"]["macro_average_by_family"]["precision_at_5"], 0.25)
        self.assertAlmostEqual(report["metrics"]["micro_average_by_query"]["precision_at_5"], 0.8 / 3.0)

    def test_macro_and_micro_averages_differ_with_multiple_queries_per_family(self):
        # With one query per family macro and micro are trivially equal; the
        # fixture now has two facts queries, so the family weighting matters.
        report = evaluate(fixture())
        macro = report["metrics"]["macro_average_by_family"]["precision_at_5"]
        micro = report["metrics"]["micro_average_by_query"]["precision_at_5"]
        self.assertNotAlmostEqual(macro, micro)
        self.assertAlmostEqual(macro, 0.25)
        self.assertAlmostEqual(micro, 0.8 / 3.0)

    def test_contradiction_metrics_detect_partial_surfacing(self):
        report = evaluate(fixture())
        self.assertEqual(report["contradiction_handling"]["case_count"], 1)
        self.assertEqual(report["contradiction_handling"]["complete_conflict_rate"], 0.0)
        self.assertEqual(report["contradiction_handling"]["contradictory_evidence_coverage"], 0.5)

    def test_contradiction_beyond_rank_ten_does_not_count_as_visible(self):
        data = fixture()
        query = data["queries"][1]
        # Fill ranks 4-10, then put the second conflicting assertion at rank 11.
        for index in range(7):
            query["retrieved"].append({
                "assertion_id": "filler-%d" % index,
                "provenance_trace": ["source:filler-%d" % index],
            })
        query["retrieved"].append({
            "assertion_id": "b",
            "provenance_trace": ["source:b"],
        })
        report = evaluate(data)
        self.assertEqual(report["contradiction_handling"]["case_count"], 1)
        self.assertEqual(report["contradiction_handling"]["complete_conflict_rate"], 0.0)
        self.assertEqual(report["contradiction_handling"]["contradictory_evidence_coverage"], 0.5)

    def test_no_held_out_queries_is_not_a_zero_score(self):
        data = fixture()
        for query in data["queries"]:
            query["split"] = "train"
        with self.assertRaisesRegex(ValueError, "no held_out"):
            evaluate(data)

    def test_duplicate_ranked_result_is_rejected(self):
        data = fixture()
        data["queries"][1]["retrieved"].append(
            {"assertion_id": "a", "provenance_trace": ["duplicate"]}
        )
        with self.assertRaisesRegex(ValueError, "duplicate retrieved"):
            validate_dataset(data)

    def test_duplicate_query_id_is_rejected(self):
        data = fixture()
        data["queries"][2]["query_id"] = "held-1"
        with self.assertRaisesRegex(ValueError, "duplicate query_id"):
            validate_dataset(data)

    def test_empty_retrieved_scores_zero_except_vacuous_trace_completeness(self):
        data = fixture()
        data["queries"].append({
            "query_id": "held-empty", "family": "facts", "split": "held_out",
            "judgment_source": "synthetic-test",
            "relevant_assertion_ids": ["z"],
            "retrieved": [],
        })
        report = evaluate(data)
        metrics = report["metrics"]["per_query"]["held-empty"]
        self.assertAlmostEqual(metrics["precision_at_5"], 0.0)
        self.assertAlmostEqual(metrics["recall_at_10"], 0.0)
        self.assertAlmostEqual(metrics["mrr"], 0.0)
        # Vacuous convention: no retrieved results means no incomplete traces.
        self.assertAlmostEqual(metrics["provenance_trace_completeness_at_10"], 1.0)

    def test_no_contradiction_cases_reports_null_metrics(self):
        data = fixture()
        data["contradictions"] = []
        report = evaluate(data)
        contradiction = report["contradiction_handling"]
        self.assertEqual(contradiction["case_count"], 0)
        self.assertEqual(contradiction["excluded_contradiction_case_count"], 0)
        self.assertIsNone(contradiction["complete_conflict_rate"])
        self.assertIsNone(contradiction["contradictory_evidence_coverage"])

    def test_contradiction_case_on_non_held_out_query_is_counted_as_excluded(self):
        data = fixture()
        data["contradictions"].append({
            "query_id": "train-1",
            "contradictory_assertion_ids": ["a", "b"],
        })
        report = evaluate(data)
        contradiction = report["contradiction_handling"]
        self.assertEqual(contradiction["case_count"], 1)
        self.assertEqual(contradiction["excluded_contradiction_case_count"], 1)
        self.assertEqual(contradiction["complete_conflict_rate"], 0.0)
        self.assertEqual(contradiction["contradictory_evidence_coverage"], 0.5)

    def test_duplicate_relevance_labels_are_rejected(self):
        data = fixture()
        data["queries"][1]["relevant_assertion_ids"] = ["a", "a"]
        with self.assertRaisesRegex(ValueError, "duplicate relevance labels"):
            validate_dataset(data)

    def test_existing_output_path_fails_cleanly_without_traceback(self):
        data = fixture()
        with tempfile.TemporaryDirectory() as tmp:
            dataset_path = os.path.join(tmp, "dataset.json")
            out_path = os.path.join(tmp, "report.json")
            with open(dataset_path, "w", encoding="utf-8") as handle:
                json.dump(data, handle)
            with open(out_path, "w", encoding="utf-8") as handle:
                handle.write("existing")
            stderr = io.StringIO()
            with contextlib.redirect_stderr(stderr):
                result = main([dataset_path, "--out", out_path])
            self.assertEqual(result, 2)
            self.assertIn("evaluation error", stderr.getvalue())
            self.assertNotIn("Traceback", stderr.getvalue())

    def test_output_path_writes_report(self):
        data = fixture()
        with tempfile.TemporaryDirectory() as tmp:
            dataset_path = os.path.join(tmp, "dataset.json")
            out_path = os.path.join(tmp, "report.json")
            with open(dataset_path, "w", encoding="utf-8") as handle:
                json.dump(data, handle)
            self.assertEqual(main([dataset_path, "--out", out_path]), 0)
            with open(out_path, "r", encoding="utf-8") as handle:
                report = json.load(handle)
            self.assertEqual(report["suite_id"], "synthetic-ranking-v1")
            self.assertEqual(report["held_out_query_count"], 3)

    def test_unjudged_or_missing_source_query_is_rejected(self):
        data = fixture()
        data["queries"][1]["relevant_assertion_ids"] = []
        with self.assertRaisesRegex(ValueError, "relevant_assertion_ids"):
            validate_dataset(data)


if __name__ == "__main__":
    unittest.main(verbosity=2)
