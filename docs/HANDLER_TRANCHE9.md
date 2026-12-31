# Handler tranche 9 — identity/time/space commands

Typed, magic-checked `MSG_REQUEST` commands for `identity`,
`time`, `ai`, `date`, `id`, `identification`, `link`, `pipes`,
`sense`, and `spatial` (there is no `space` module; `spatial`
is the space module). Each command invokes the module's real
API; `MSG_NOTIFY` report-sync is retained everywhere it
existed. Remote-origin messages, bad magic/op, malformed or
non-zero-padded fields, and non-finite/out-of-range values
reject with `-1` and state untouched. Unused fields must be
zero. Reply is the return code plus observable module state;
there is no reply frame or correlation yet, and no production
caller sends these commands yet.

| Module | Commands |
|---|---|
| identity | reflect, add-entry (duplicate/full rejects; awareness untouched), query-entry |
| time | set-speed, tick, query-speed (exact) |
| ai | remember, recall (abstains when unknown), add-concept, use-concept (existing only) |
| date | refresh, validate-date (never normalized), query-leap-year |
| id | issue (exhaustion rejects, never wraps), peek, set-prefix; no reset by message |
| identification | create (recorded unverified), query-name, query-verified; no verify by message — identity is not trust |
| link | alloc/insert-after/insert-before/remove/query-count on a module-owned 16-node pool; mutating ops reject when recorded totals disagree with the pool |
| pipes | connect, disconnect, send (verbatim, undelivered bytes reject), query-pending; no receive-discard by message |
| sense | update (finite), query-value (exact) |
| spatial | log-landmark, query-nearest (abstains when none), decay-run; coordinates bounded to ±10000 and `max_dist` to 20000 so distance math cannot overflow (the notify path is bounded the same way) |

Nothing trains, self-improves, verifies an identification,
resets the id space, or discards pipe bytes by message.
