# Cognition focus workspace

`cognition_focus.c/.h` is a capacity-limited focus of attention
(capacity 4, after Cowan/Oberauer; see `COGNITION_UPGRADE.md` §2.2).

Candidates bid with bounded activation, novelty, relevance, and
urgency. Selection adds a contrast term (bid minus candidate mean,
Itti–Koch style), subtracts a decaying inhibition-of-return penalty
for recently evicted items, breaks ties deterministically by name,
and admits at most four items at or above the caller's threshold.
Eligible overflow is counted, not silently dropped. If nothing
clears the threshold the workspace abstains with an empty focus.

Production caller: `cognition_update_working_memory()` builds bids
from concepts above the previous 0.4 activation floor and admits
only focused concepts as working-memory chunks — attention now
gates a memory write instead of merely bumping activation.
`cognition_focus_count()` / `cognition_focus_name()` expose the
current focus read-only.

Honest limits: relevance/urgency are caller-asserted (currently
fixed mid/low values in the cognition caller, not goal-derived);
state is runtime-only and not persisted; the workspace is
infrastructure beside cognition, not a registered module, and no
claim of general attention or consciousness is made.
