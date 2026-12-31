# RSI cycle CLI caller

`agi rsi cycle` runs exactly one bounded RSI closed-loop cycle
and exits: synthetic demo slot through OS-sandbox checks,
held-out scoring with counted abstention, promotion only on
evaluated pass, apply, regression probe, exact rollback on
regression. Status prints proposal, stage, kept/applied/
rolled-back and slot before/after.

Honest limits: scores are synthetic machinery checks; the slot
is in-memory and lost at exit; nothing is persisted; no shipped
source or binary is modified; candidate source is not built;
knowledge promotion is untouched and gated on the free-being
ruling. On platforms without the OS sandbox it reports
unavailable and runs nothing.
