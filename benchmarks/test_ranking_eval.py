#!/usr/bin/env python3
"""Unit tests for held-out ranked-retrieval evaluation metrics."""

import unittest

from ranking_eval import evaluate, validate_dataset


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
        self.assertEqual(report["held_out_query_count"], 2)
        self.assertEqual(report["excluded_query_count"], 1)
        self.assertAlmostEqual(report["metrics"]["per_query"]["held-1"]["precision_at_5"], 0.2)
        self.assertAlmostEqual(report["metrics"]["per_query"]["held-1"]["recall_at_10"], 0.5)
        self.assertAlmostEqual(report["metrics"]["per_query"]["held-1"]["mrr"], 0.5)
        self.assertAlmostEqual(
            report["metrics"]["per_query"]["held-1"]["provenance_trace_completeness_at_10"],
            2.0 / 3.0,
        )
        self.assertAlmostEqual(report["metrics"]["macro_average_by_family"]["precision_at_5"], 0.2)
        self.assertAlmostEqual(report["metrics"]["micro_average_by_query"]["precision_at_5"], 0.2)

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

    def test_unjudged_or_missing_source_query_is_rejected(self):
        data = fixture()
        data["queries"][1]["relevant_assertion_ids"] = []
        with self.assertRaisesRegex(ValueError, "relevant_assertion_ids"):
            validate_dataset(data)


if __name__ == "__main__":
    unittest.main(verbosity=2)
