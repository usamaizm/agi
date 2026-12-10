#!/usr/bin/env python3
"""Evaluate ranked retrieval output against pre-labelled query judgments.

This is an offline metric/reporting layer. It does not execute the AGI system,
create relevance labels, or establish that labels are independent. Only
queries marked split="held_out" contribute to headline metrics.
"""

import argparse
import json
import sys


def _require(condition, message):
    if not condition:
        raise ValueError(message)


def validate_dataset(dataset):
    _require(isinstance(dataset, dict), "dataset must be a JSON object")
    _require(dataset.get("schema_version") == "1.0", "schema_version must be '1.0'")
    _require(isinstance(dataset.get("suite_id"), str) and dataset["suite_id"].strip(),
             "suite_id must be a non-empty string")
    _require(isinstance(dataset.get("label_provenance"), str) and dataset["label_provenance"].strip(),
             "label_provenance must describe how relevance labels were produced")
    queries = dataset.get("queries")
    _require(isinstance(queries, list) and queries, "queries must be a non-empty array")
    seen = set()
    for index, query in enumerate(queries):
        prefix = "queries[%d]" % index
        _require(isinstance(query, dict), prefix + " must be an object")
        query_id = query.get("query_id")
        _require(isinstance(query_id, str) and query_id.strip(), prefix + ".query_id is required")
        _require(query_id not in seen, "duplicate query_id: " + query_id)
        seen.add(query_id)
        _require(isinstance(query.get("family"), str) and query["family"].strip(),
                 prefix + ".family is required")
        _require(query.get("split") in ("train", "development", "held_out"),
                 prefix + ".split must be train, development, or held_out")
        _require(isinstance(query.get("judgment_source"), str) and query["judgment_source"].strip(),
                 prefix + ".judgment_source is required")
        relevant = query.get("relevant_assertion_ids")
        _require(isinstance(relevant, list) and relevant,
                 prefix + ".relevant_assertion_ids must be a non-empty array")
        _require(all(isinstance(item, str) and item for item in relevant),
                 prefix + ".relevant_assertion_ids must contain non-empty strings")
        _require(len(set(relevant)) == len(relevant), prefix + " has duplicate relevance labels")
        retrieved = query.get("retrieved")
        _require(isinstance(retrieved, list), prefix + ".retrieved must be an array")
        retrieved_ids = []
        for rank, result in enumerate(retrieved):
            _require(isinstance(result, dict), "%s.retrieved[%d] must be an object" % (prefix, rank))
            assertion_id = result.get("assertion_id")
            _require(isinstance(assertion_id, str) and assertion_id,
                     "%s.retrieved[%d].assertion_id is required" % (prefix, rank))
            retrieved_ids.append(assertion_id)
            trace = result.get("provenance_trace")
            _require(isinstance(trace, list), "%s.retrieved[%d].provenance_trace must be an array" % (prefix, rank))
            _require(all(isinstance(item, str) and item for item in trace),
                     "%s.retrieved[%d].provenance_trace entries must be non-empty strings" % (prefix, rank))
        _require(len(set(retrieved_ids)) == len(retrieved_ids),
                 prefix + " contains duplicate retrieved assertion IDs")

    contradictions = dataset.get("contradictions", [])
    _require(isinstance(contradictions, list), "contradictions must be an array")
    for index, case in enumerate(contradictions):
        prefix = "contradictions[%d]" % index
        _require(isinstance(case, dict), prefix + " must be an object")
        _require(case.get("query_id") in seen, prefix + " references an unknown query_id")
        ids = case.get("contradictory_assertion_ids")
        _require(isinstance(ids, list) and len(ids) >= 2 and all(isinstance(x, str) and x for x in ids),
                 prefix + " requires at least two contradictory_assertion_ids")
        _require(len(set(ids)) == len(ids), prefix + " has duplicate contradictory IDs")
    return dataset


def _query_metrics(query, precision_k=5, recall_k=10):
    relevant = set(query["relevant_assertion_ids"])
    ranked = [item["assertion_id"] for item in query["retrieved"]]
    top_precision = ranked[:precision_k]
    top_recall = ranked[:recall_k]
    hits_precision = sum(1 for item in top_precision if item in relevant)
    hits_recall = sum(1 for item in top_recall if item in relevant)
    first_rank = next((i + 1 for i, item in enumerate(ranked) if item in relevant), None)
    trace_items = query["retrieved"][:recall_k]
    complete_traces = sum(1 for item in trace_items if item["provenance_trace"])
    return {
        "precision_at_5": hits_precision / float(precision_k),
        "recall_at_10": hits_recall / float(len(relevant)),
        "mrr": 0.0 if first_rank is None else 1.0 / first_rank,
        # A query with no retrieved results scores 1.0 vacuously: there are
        # no traces to be incomplete. Its precision, recall, and MRR are 0.
        "provenance_trace_completeness_at_10": (
            1.0 if not trace_items else complete_traces / float(len(trace_items))
        ),
    }


def evaluate(dataset):
    validate_dataset(dataset)
    query_by_id = {query["query_id"]: query for query in dataset["queries"]}
    held_out = [query for query in dataset["queries"] if query["split"] == "held_out"]
    _require(held_out, "no held_out queries; refusing to report headline metrics")
    per_query = {query["query_id"]: _query_metrics(query) for query in held_out}
    metric_names = list(next(iter(per_query.values())).keys())

    families = {}
    for query in held_out:
        family = query["family"]
        families.setdefault(family, []).append(per_query[query["query_id"]])
    per_family = {}
    for family, rows in sorted(families.items()):
        per_family[family] = {
            metric: sum(row[metric] for row in rows) / len(rows)
            for metric in metric_names
        }
        per_family[family]["query_count"] = len(rows)

    macro = {
        metric: sum(values[metric] for values in per_family.values()) / len(per_family)
        for metric in metric_names
    }
    micro = {
        metric: sum(row[metric] for row in per_query.values()) / len(per_query)
        for metric in metric_names
    }

    held_out_ids = {query["query_id"] for query in held_out}
    all_contradiction_cases = dataset.get("contradictions", [])
    contradiction_cases = [
        case for case in all_contradiction_cases
        if case["query_id"] in held_out_ids
    ]
    excluded_contradiction_case_count = (
        len(all_contradiction_cases) - len(contradiction_cases)
    )
    if contradiction_cases:
        # Contradiction visibility is evaluated at the same rank horizon as
        # Recall@10; evidence buried below rank 10 is not considered surfaced.
        def surfaced_conflicts(case):
            ranked_top_10 = query_by_id[case["query_id"]]["retrieved"][:10]
            return {item["assertion_id"] for item in ranked_top_10}

        complete = sum(
            1 for case in contradiction_cases
            if set(case["contradictory_assertion_ids"]).issubset(surfaced_conflicts(case))
        )
        coverage = sum(
            len(set(case["contradictory_assertion_ids"]) & surfaced_conflicts(case))
            / float(len(case["contradictory_assertion_ids"]))
            for case in contradiction_cases
        ) / len(contradiction_cases)
        contradiction_report = {
            "case_count": len(contradiction_cases),
            "excluded_contradiction_case_count": excluded_contradiction_case_count,
            "complete_conflict_rate": complete / float(len(contradiction_cases)),
            "contradictory_evidence_coverage": coverage,
        }
    else:
        contradiction_report = {
            "case_count": 0,
            "excluded_contradiction_case_count": excluded_contradiction_case_count,
            "complete_conflict_rate": None,
            "contradictory_evidence_coverage": None,
        }

    return {
        "schema_version": "1.0",
        "suite_id": dataset["suite_id"],
        "label_provenance": dataset["label_provenance"],
        "split_scored": "held_out",
        "held_out_query_count": len(held_out),
        "excluded_query_count": len(dataset["queries"]) - len(held_out),
        "metrics": {
            "macro_average_by_family": macro,
            "micro_average_by_query": micro,
            "per_family": per_family,
            "per_query": per_query,
        },
        "contradiction_handling": contradiction_report,
        "limitations": [
            "The evaluator does not verify label independence or label quality.",
            "Metrics describe supplied ranked outputs, not autonomous system capability.",
            "Queries without relevance judgments are invalid; no held-out queries yields no score.",
        ],
    }


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dataset", help="JSON file containing ranked outputs and relevance judgments")
    parser.add_argument("--out", default="-", help="output JSON path (default: stdout)")
    args = parser.parse_args(argv)
    try:
        with open(args.dataset, "r", encoding="utf-8") as handle:
            report = evaluate(json.load(handle))
        rendered = json.dumps(report, indent=2, sort_keys=True) + "\n"
        if args.out == "-":
            sys.stdout.write(rendered)
        else:
            # Exclusive-create ("x") lives inside the error handling so an
            # existing output path fails cleanly (exit 2) instead of an
            # uncaught FileExistsError traceback.
            with open(args.out, "x", encoding="utf-8") as handle:
                handle.write(rendered)
    except (OSError, ValueError, json.JSONDecodeError) as exc:
        print("evaluation error: %s" % exc, file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
