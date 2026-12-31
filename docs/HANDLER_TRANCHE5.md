# Handler deepening tranche 5 — agency/planning commands

Per handler-audit-1: necessary agency/planning/goal modules get real
typed `MSG_REQUEST` commands (magic-checked, remote-origin rejected,
fail-closed, state untouched on reject). `goal` already had a real
command handler; this tranche covers its neighbours:

- `planning` (previously no handler): create / next (offers step,
  issues token) / result (outstanding token required exactly) / cancel.
- `evaluator` (adopted, was report-only): set metric / score (counts
  once only when reportable).
- `autonomous`: add-file / stop only — nothing is started or read by
  message; explicit init/run remain the start path.
- `drive`: update an active slot, finite 0..1, urgency exact.
- `aspirations`: add records one aspiration; hope not raised by fiat.

`MSG_NOTIFY` report-sync retained where it existed. Replies ride
`MSG_RESPONSE` `ProtoReplyMsg` frames echoing the request correlation
id (see PROTOCOLS.md §5). No production caller sends these commands
yet.
