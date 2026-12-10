# Held-out ranked retrieval evaluation

**Status:** Metric/reporting implementation in draft PR; no production retrieval adapter or independently judged corpus is included.

## Purpose

`benchmarks/ranking_eval.py` scores ranked assertion IDs against supplied relevance judgments. Only records with `split: "held_out"` contribute to headline metrics; training and development records are counted as excluded. This keeps the scoring layer usable while production adapters and a separately reviewed corpus are developed.

## Input contract

The input is a JSON object with:

- `schema_version`: `"1.0"`
- `suite_id`: stable suite identifier
- `label_provenance`: description of how labels were created
- `queries`: unique query records with `query_id`, `family`, `split`, `judgment_source`, non-empty `relevant_assertion_ids`, and ordered `retrieved` results
- Each retrieved result has an `assertion_id` and a `provenance_trace` array
- Optional `contradictions` records identify a query and the conflicting assertion IDs expected to remain visible. The evaluator derives surfaced IDs directly from the candidate's ordered `retrieved` list.

Duplicate query IDs, duplicate relevance labels, duplicate retrieved IDs, missing judgment provenance, and malformed traces are rejected. A suite with no held-out queries is rejected rather than assigned a zero score.

## Metrics

- **Precision@5:** relevant results in the first five ranks divided by five.
- **Recall@10:** relevant results in the first ten ranks divided by the number of judged-relevant assertion IDs.
- **MRR:** reciprocal rank of the first relevant result (zero if none is retrieved).
- **Provenance trace completeness@10:** fraction of the first ten returned results with a non-empty provenance trace. A query with no retrieved results scores 1.0 (vacuously — there are no traces to be incomplete); its precision, recall, and MRR are all 0.
- **Contradiction coverage@10:** average fraction of expected conflicting assertion IDs surfaced in the first ten ranks; also reports the fraction of conflict cases where every expected conflicting ID is surfaced in the first ten ranks. Conflicting evidence below rank 10 does not count as visible. Contradiction cases attached to non-held-out queries are excluded from the case count and reported as `excluded_contradiction_case_count`.

Reports include per-query, per-family, macro-family, and micro-query values. Contradiction metrics are null when the held-out set has no contradiction cases.

## Run

```sh
python3 benchmarks/ranking_eval.py path/to/ranked-results.json --out report.json
python3 benchmarks/test_ranking_eval.py
```

The report is written once with exclusive-create semantics; choose a new output path for each run.

## Limitations and acceptance requirements

This tool does not run the AGI system, produce relevance labels, or verify that labels are independent. The included unit-test data is synthetic and is not benchmark evidence. A real evaluation requires a versioned corpus with independently adjudicated relevance labels, query-family coverage, held-out/unfamiliar tasks, reproducible candidate and fixture digests, and preserved failed/inconclusive records. It measures ranked retrieval behavior only; it does not establish reasoning, learning, transfer, or general intelligence.
