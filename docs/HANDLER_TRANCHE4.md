# Handler tranche 4 — body/memory command handlers

Seven necessary body/memory modules now accept typed, magic-checked
`MSG_REQUEST` commands invoking their real APIs; `MSG_NOTIFY`
report/record paths are retained. Fail-closed (`-1`, state untouched)
on bad magic/op, malformed zero-padded text, non-finite/out-of-range
values, invalid indices, duplicate tags, or API rejection. Query ops
return `0` only when the answer exists (found / attempts recorded /
finite score); otherwise they abstain with `-1`. Replies ride `MSG_RESPONSE` `ProtoReplyMsg` frames echoing the
request correlation id (see PROTOCOLS.md §5); no production caller
sends these commands yet.

- `semantic_memory`: add-relation (canonical PROPOSED-only write),
  find-concept.
- `consolidation`: event count, time-gated run.
- `recall`: log outcome, accuracy query (abstains before attempts).
- `history`: record, search-match, significance query.
- `notes`: add, tag latest (duplicate rejected), latest query.
- `brain`: activate region, connect regions (negative/self indices
  and bad strength rejected — validation `brain_connect` lacks),
  active-region query.
- `vitals`: report measurements, health-score query (unavailable
  until reported), error/recovery counts.

Test: `tests/test_body_memory_handlers.c`.
