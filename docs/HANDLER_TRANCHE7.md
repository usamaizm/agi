# Handler tranche 7 — supporting remaining (evolution/source)

Base main `b2fc198`, necessary program T6. Typed magic-checked local
`MSG_REQUEST` commands invoking real APIs; remote-origin, bad
magic/op, malformed/padded text, duplicate, non-finite/out-of-range
reject fail-closed with state untouched. `MSG_NOTIFY` report-sync
retained. Reply is return code + observable state; no reply
frame/correlation, descriptor/TX, or production caller yet.

- `counter_factual`: generate (duplicate antecedent rejects),
  mark-useful by index, query-best (abstains when none).
- `evolve`: evaluate benchmark fitness, select (deterministic sort),
  query-best. No next-generation, crossover, mutation, or
  self-evolution by message.
- `self_improvement_proposal`: add, begin, record-result
  (validated/rejected recorded exactly), query. No promotion
  request or approval by message — gated APIs stay explicit.
- `programming`: create, add-line, set/query variable, stop.
  No compile/run command: no compiler/interpreter exists and none
  is claimed.
- `macro`: define, expand (counted), undef, query.
- `test`: assert, query, run-all. Reported-only entries skip,
  never pass; function pointers never travel by message.

Remaining T6: operational contract completion
(`attention`/`clock`/`localization`/`messaging`/`vocabulary`) and
identity/time/space cluster (`ai`, `date`, `id`, `identification`,
`link`, `pipes`, `sense`, `spatial`); `ip`/`socket` stay
unavailable-interface until transport backend evidence.
