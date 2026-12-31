# Handler tranche 6 — supporting-module commands

Necessary Tier 2 supporting completion (T6 agency/interface cluster):
`capabilities`, `registry`, `theory_of_mind`, `world_model`, `error`,
and `errors` now accept typed magic-checked local `MSG_REQUEST`
commands invoking their real APIs, beside retained `MSG_NOTIFY`
report-sync.

- capabilities: register / set-enabled / query (present and enabled)
- registry: register / set-enabled / query (present and enabled)
- theory_of_mind: register agent / add belief / add goal / query belief;
  no second-order inference is fabricated
- world_model: observe entity / add relation / query entity;
  confidences finite 0..1, duplicates reject
- error: set / clear / query the single current-error slot
- errors: log / clear / query the bounded history log

`error` and `errors` keep distinct contracts; neither aliases the
other. Remote-origin, bad magic/op, malformed or padded text, and
invalid values reject fail-closed with state untouched.

Limits: reply is return code plus observable state; no reply
frame/correlation or production caller yet. Remaining T6 supporting
modules and descriptor/TX/caller completion stay queued.
