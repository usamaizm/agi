# Handler deepening tranche 1 — kernel command handlers

Per the handler audit, router/scheduler/reactor/modules/x_macros/
tests/accumulators were validate-only: their handlers only checked a
report against current state. Each now also accepts a typed,
magic-checked `MSG_REQUEST` command payload invoking the real API:

- router: allow rule, add signal, run (select+consume one)
- scheduler: register capability, submit work, next (select), cancel
- reactor: note handler result, set failure threshold
- modules: register, unregister
- x_macros: generate the declared-module list (silently; printing
  stays in `x_macros_run`)
- tests: register capability, record result
- accumulators: create, add

Fail-closed: wrong magic/op, unterminated strings, non-finite
numbers, or API rejection return -1 with state untouched by the
command path. The `MSG_NOTIFY` report-sync payload is retained as a
consistency check. Replies are observable state (handler return
code only; no reply frame/correlation yet — that is tranche 4).
