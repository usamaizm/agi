# Handler tranche 8 — attention/clock/localization/messaging/vocabulary commands

These five modules previously accepted only `MSG_NOTIFY`
report-sync. They now also accept typed, magic-checked
`MSG_REQUEST` commands invoking their real APIs. `MSG_NOTIFY`
behavior is retained unchanged.

| Module | Commands | Fail-closed notes |
|---|---|---|
| `attention` | shift, top-down, bottom-up, degrade, select-next | Shift/top-down require a tracked target; values finite 0..1; select-next abstains when nothing is tracked |
| `clock` | sample, query-monotonic, query-elapsed | Query-monotonic abstains on the wall-clock fallback; elapsed requires initialization. Direct-call API remains the time source |
| `localization` | set-locale, load-strings, add-string, query-string, query-active | Locale must already be registered; query-string requires actual presence, not the API key-fallback |
| `messaging` | dispatch, broadcast, query-registered | Destination must already be registered; broadcast abstains on an empty table; registration never happens by message |
| `vocabulary` | define, example, use, relate, query, query-definition | Words must already be recorded; duplicates/self-relations rejected; no salience or similarity strength invented |

Common contract: remote-origin messages, bad magic/op, wrong
size, malformed or nonzero-padded text fields, and
non-finite/out-of-range values reject with `-1` and state
untouched. Reply is return code plus observable state only;
there is no reply frame or correlation yet, and no production
caller sends these commands yet.

Verified by `tests/test_attention_language_handlers.c`.
