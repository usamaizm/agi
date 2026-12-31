# Resource governor and checked allocation

Two registered modules give the system real, fail-closed
resource budgets instead of unbounded consumption:

- `resource_governor` — global ceilings, per-module quotas,
  pressure, and admission.
- `checked_allocation` — budgeted, owner-accounted allocation
  that charges the governor.

## Layering (no duplication)

- `resource_budget` (existing) owns per-module tick / message /
  mutation quotas for one cycle. The governor embeds it and
  delegates quota storage and consumption to it.
- `checked_alloc.h` (existing) is the header-only reporting
  wrapper layer (`xmalloc` / `xcalloc` / `xrealloc` report
  `AGI_ERR_NOMEM`, never abort). `checked_allocation` sits
  above it and adds limits and accounting a wrapper cannot.

## resource_governor

Dimensions: tick, message, mutation (per cycle, reset by
`resource_governor_run()`), and byte (live charge, released
explicitly). Each dimension has a global ceiling; init
installs finite defaults (100k ticks, 100k messages, 10k
mutations, 64 MiB bytes) so a fresh governor is bounded, not
open. A ceiling of 0 denies that dimension.

`resource_governor_consume()` must fit **both** the module's
quota and the global ceiling, or nothing is consumed and the
denial is counted. A module with no quota set is denied — no
quota means no admission, never unlimited. Quota and ceiling
are prechecked before either is spent, so a denial on one
side never spends the other.

Pressure is the worst dimension's use in per mille of its
ceiling: normal (<700), warn (>=700), critical (>=900),
exhausted (>=1000; a zero ceiling counts as exhausted).
`resource_governor_admit()` admits every priority at
normal/warn, high-and-above at critical, and nothing at
exhausted. Invalid state or priority denies.

Commands arrive as local `MSG_REQUEST`
`ResourceGovernorCommandMsg` (magic-checked, exact size,
remote origin rejected, unused fields must be zero): set
ceiling, set module quota, consume, charge/release bytes,
reset cycle, admit query.

## checked_allocation

Allocations carry an owner name (1–31 chars, up to 64 owners)
and are accounted per owner and in total: live, peak, total,
failures, invalid frees. Limits: a per-allocation maximum
(default 16 MiB) and a live-byte ceiling (default 64 MiB).
Zero-byte requests, over-limit requests, `count * size`
overflow, and a full owner table all refuse with `NULL` and
the failure counted; no accounting is spent on a refusal.

When a governor is attached (the module singleton attaches to
the `resource_governor` singleton at init), every allocation
also charges the governor's byte ceiling before allocating
and releases it on free; realloc charges only the growth
delta, before reallocating, and any failure leaves the
original block and its accounting untouched.

Pointers must be released with `checked_allocation_free()` on
the same state. A foreign-state or header-corrupted pointer
rejects, counts as an invalid free, and frees nothing.
Cleanup or re-init with live allocations leaves the state
intact: leaks stay visible in the accounting instead of being
forgotten. Allocation itself is never done by message — a
pointer cannot cross a port — so the command handler only
configures limits and resets settled counters.

## Honest limits

- Budgets govern only callers that route through these APIs;
  existing direct `malloc` call sites are not retroactively
  governed. Adoption is incremental.
- Accounting is in-process and single-threaded by the same
  convention as the rest of the kernel; no lock is taken.
- Defaults are starting ceilings, not measured hardware
  limits. Nothing here measures energy, watts, or wall time.
- No persistence: ceilings, quotas, and counters reset with
  the process.
