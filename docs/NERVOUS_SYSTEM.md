# The nervous system: a neuron-firing communication layer for AGI

> **Historical design snapshot (2026-12-06; counts last corrected 2026-12-09):** this document is the
> design record, grounded in the pre-rename tree (`microkernel.c`,
> 280 modules — read `kernel.c`, 273 modules today). Implemented by
> the 2026-12-06 emergent run: the event-driven reactor loop as default (§6.4
> step 4's loop flip; the running reactor has no periodic heartbeat), the first real senders and
> receivers (sensors → working_memory, production-driven in reactor mode since Milestone A, PR #113; event-bus bridge still test-proven only), the router
> consulted on every send (§4.6 migration semantics: delivered +
> counted), and the message taxonomy (`docs/PROTOCOLS.md` is the
> ground truth for what flows). Not yet: threshold-gated dispatch
> replacing the `run_autonomous` sweep, reflex queue, STDP enablement,
> and 268 of 273 modules still on `dummy_handler`. Open questions §9 are
> worked through in `docs/CONCEPTS.md`.
>
> **Current-status note (2026-12-29):** all counts and runtime statements in
> this design snapshot are historical. The old 268/273 dummy-handler figure
> is superseded; use `MODULES.md` for the 269-name registry, `MODULE_MATURITY.md`
> for the current maturity distribution, and `docs/PROTOCOLS.md` for current
> producer/consumer and message-handler evidence. The 2026-12-19 handler update
> later in this document is also revision-scoped, not a capability certification.


**Status:** Design proposal for open discussion. Not implemented.
**Base:** `origin/main` @ `f335dcf` (2026-12-05). Every current-code claim below
cites the file (and line, where verified at this commit) it was read from.
**Tracks:** GitHub issues #12 (real message flow), #13 (event-driven runtime),
#22 (vision). Companion reading: `ARCHITECTURE.md`, `SELF_IMPROVEMENT.md`,
`docs/ERROR_HANDLING.md`, the 2026-12-05 module review and system analysis.



> **Implementation update (2026-12-14):** the `--mode terminal` and
> `--mode autonomous` entry paths use the same module-owned `Cognition`
> state, and the observation lifecycle no longer re-perceives a stored input
> during `cognition_cycle()`. The redundant test-only `think.c` adapter and
> pseudo-thought `thinking.c` runtime module were removed. The old
> three-instance statements in the original design discussion are
> historical. The experimental `-i` and `-a` switches were retired outright
> by PR #110 (rejected as unknown arguments); `-a`'s function is preserved
> as `--mode autonomous`. Interactive terminal mode and default reactor
> dispatch are still separate execution paths; this update does not claim
> they have been unified.

> **Implementation update (2026-12-17):** interactive modes no longer go
> quiescent between keystrokes. `--mode terminal` (the default) and
> `--mode autonomous` arm the same periodic sensor and bounded-agency
> timers as reactor mode, and the input wait
> (`harness_wait_for_input`) blocks until input, the next timer
> deadline, or a signal while dispatching kernel messages through the
> real handler path — no polling sweep. Arming failure degrades loudly
> to keystroke-only behavior. This unifies the *driver*, not the whole
> dispatch path: REPL commands still call cognition directly, stdin is
> not yet a sensory adapter posting messages, and modules without a
> real handler still reject messages via `dummy_handler`.
>
> **Implementation update (stdin sensory adapter):** each non-empty
> interactive input line now enters through the message path — posted
> to the `io` port as `MSG_NOTIFY` text on the declared
> `system -> io` route, dispatched and verified by
> `harness_post_stdin_line`, and consumed by the REPL via `io_read`.
> If the message path is unavailable the line is handled directly
> and the degradation is reported on stderr.
>
> **Implementation update (io -> cognition route):** a non-command
> REPL line is now perceived through the message path as a typed
> `TextObservation` (`MSG_OBSERVATION` on the declared
> `io -> cognition` route, sent from the `io` port, seq-deduped,
> verified exactly-once by `harness_post_text_observation`); the
> drain cycles once and the REPL neither perceives nor cycles
> again. Pending-prediction outcomes are scored before posting
> (the sensor path's order). Route failure or handler rejection
> falls back to direct perception with a stderr report — either
> way a line is perceived exactly once, never both paths. REPL
> command dispatch is unchanged.
>
> **Implementation update (REPL removal):** the interactive REPL
> (the original compile/run experiment) is deleted. Commands are
> one-shot verbs (`agi teach/query/plan/perceive/...`, plain `agi`
> = read-only status; `chat`, `--mode terminal`, `-i`, `-a`
> rejected). `agi perceive <text>` preserves the io -> cognition
> exactly-once route above inside the one-shot dispatch, with the
> same loud direct fallback. Driver runs only via
> `agi run --mode reactor|autonomous`. Dated REPL notes below are
> history.
>
> **Implementation update (2026-12-19, current state):** dummy-handler
> tranches 1–44 landed; **269 of 269 declared modules have real
> fail-closed handlers** — no module still rejects via
> `dummy_handler`. The final tranche (knowledge/knowledge_graph/
> learning/learn) landed after the owner ruled the random
> knowledge dynamics removed: a knowledge tick invents no
> observation, decays no association, runs no inference, and does
> not increment curiosity. Knowledge-cluster handlers are
> validate-only: reports are checked against live state (for
> knowledge_graph, the canonical assertion store's status counts)
> and never mutate it, so no message can teach a fact or promote
> an assertion from PROPOSED to ACCEPTED. Historical tranche
> notes below record each step; the 2026-12-06 status line above
> is superseded by this update.
>
> **Implementation update (2026-12-17, dummy-handler tranche 1):**
> six periphery modules gained real fail-closed handlers, installed
> by the harness with separate readiness (the Milestone A connected
> predicate is unchanged): `vision`/`hearing` record MSG_NOTIFY
> text labels, `speech` stores MSG_REQUEST text (no synthesis
> claimed), `motor` advances its in-memory plan on the exact
> MSG_NOTIFY command "advance" (no actuator), `spatial` logs
> MSG_NOTIFY `SpatialLandmarkMsg` landmarks with validated
> confidence, and `io` takes MSG_NOTIFY text as pending input and
> queues MSG_REQUEST text as output. Unknown types and malformed
> payloads are rejected with state untouched. Eleven modules now
> have real handlers; the rest still reject via `dummy_handler`.
>
> **Implementation update (2026-12-17, dummy-handler tranche 2):**
> six memory-cluster modules gained real fail-closed handlers,
> installed by the harness with separate readiness (the Milestone
> A connected predicate is unchanged): `memory` stores MSG_NOTIFY
> text short-term at neutral importance, `recall` logs exact
> MSG_NOTIFY "success"/"failure" outcome reports, `consolidation`
> counts exact MSG_NOTIFY "event" notifications without triggering
> a run, `semantic_memory` adds MSG_NOTIFY `SemanticConceptMsg`
> concepts as canonical PROPOSED assertions mirrored into its
> cache, and `snapshot`/`snapshots` define/append MSG_NOTIFY
> `SnapshotDefineMsg` descriptors (duplicate ids rejected).
> Unknown types and malformed payloads are rejected with state
> untouched. Seventeen modules now have real handlers; the rest
> still reject via `dummy_handler`.
>
> **Implementation update (2026-12-17, dummy-handler tranche 3):**
> six affect-cluster modules gained real fail-closed handlers,
> installed by the harness with separate readiness (the Milestone
> A connected predicate is unchanged): `emotion` records MSG_NOTIFY
> `EmotionObserveMsg` observations of curiosity/attention/stress
> only — reward and pleasure reject observation and stay neutral
> until explicit task outcomes exist — `feelings` senses MSG_NOTIFY
> `FeelingsSenseMsg` feelings, `gut` records MSG_NOTIFY
> `GutFeelingMsg` feelings, `heart` records MSG_NOTIFY
> `HeartIntuitionMsg` intuitions without moving its affect
> scalars, `intuition` records MSG_NOTIFY `IntuitionMsg`
> intuitions with source unknown and trust untouched, and `soul`
> counts exact MSG_NOTIFY "moment" notifications (purpose is not
> rewritable by message). Unknown types and malformed payloads are
> rejected with state untouched. Twenty-three modules now have
> real handlers; the rest still reject via `dummy_handler`.
>
> **Implementation update (2026-12-18, dummy-handler tranche 4):**
> six values-cluster modules gained real fail-closed handlers,
> installed by the harness with separate readiness (the Milestone
> A connected predicate is unchanged): `morals` records MSG_NOTIFY
> `MoralRuleMsg` rules, `ethics` records MSG_NOTIFY
> `EthicalPrincipleMsg` principles, `faith` records MSG_NOTIFY
> `FaithBeliefMsg` beliefs, `safety` answers MSG_REQUEST action
> checks fail-closed, `restrictions` records MSG_NOTIFY
> `RestrictionPolicyMsg` policies, and `danger` registers
> MSG_NOTIFY `DangerSignalMsg` signals. Handlers record and
> report; they never fabricate virtue — the periodic drift that
> raised the moral compass, ethical score/weights, faith/hope/
> meaning, and danger probabilities by ticking is removed, and
> resolving a dilemma no longer inflates the ethical score.
> Unknown types and malformed payloads are rejected with state
> untouched. Twenty-nine modules now have real handlers; the rest
> still reject via `dummy_handler`.
>
> **Implementation update (2026-12-18, dummy-handler tranche 5):**
> six mind-cluster modules gained real fail-closed handlers,
> installed by the harness with separate readiness (the Milestone
> A connected predicate is unchanged): `awareness` records
> MSG_NOTIFY `AwarenessSenseMsg` readings, `attention` focuses
> MSG_NOTIFY `AttentionFocusMsg` targets, `reasoning` records
> MSG_NOTIFY `ReasoningHypothesisMsg` hypotheses unverified,
> `consciousness` notices MSG_NOTIFY stimulus text,
> `self_awareness` records MSG_NOTIFY metacognitive descriptions,
> and `brain` activates MSG_NOTIFY named regions (unknown regions
> rejected). Handlers record and report; they never fabricate
> mind — the periodic drift that decayed/boosted alertness,
> decayed the attention span and counted focus by ticking, raised
> the consciousness level and self-awareness level, and propagated
> or boosted brain-region activity is removed, and reflection no
> longer inflates metacognition or introspection scores. Unknown
> types and malformed payloads are rejected with state untouched.
> Thirty-six modules now have real handlers; the rest still reject
> via `dummy_handler`.
> **Implementation update (2026-12-18, dummy-handler tranche 6):**
> six body-cluster modules gained real fail-closed handlers,
> installed by the harness with separate readiness (the Milestone
> A connected predicate is unchanged): `sense` records MSG_NOTIFY
> `SenseReadingMsg` aggregate readings, `walk`/`walking`/`stand`/
> `running` record MSG_NOTIFY producer-reported locomotion and
> stance reports exactly, and `vitals` records MSG_NOTIFY
> `VitalsReportMsg` measurements (the NAN unavailable sentinel
> stands until a producer report arrives). Handlers record and
> report; they claim no locomotion and fabricate no telemetry —
> the periodic drift that moved walk distance/stamina, gait
> phase/balance/cadence, stand duration/energy/stability, and
> running endurance/heart-rate by ticking is removed, and
> explicit step/maintain/start calls no longer invent cadence,
> balance, stability, speed, or heart-rate values. Unknown types
> and malformed payloads are rejected with state untouched.
> Forty-two modules now have real handlers (including tranche
> 5's mind cluster); the rest still reject via `dummy_handler`.
> **Implementation update (2026-12-18, dummy-handler tranche 7):**
> six language-cluster modules gained real fail-closed handlers,
> installed by the harness with separate readiness (the Milestone
> A connected predicate is unchanged): `language` tokenizes
> MSG_NOTIFY text only (no generation, model, or speech),
> `vocabulary` records MSG_NOTIFY `VocabWordMsg` words,
> `localization` activates already-registered locales by
> MSG_NOTIFY code, `translate` sets direction between
> already-registered languages, `messaging` dispatches to
> already-registered ports, and `messenger` logs MSG_NOTIFY
> `MessengerLogMsg` as undelivered. Handlers record and report;
> they fabricate no salience, similarity, fluency, or confidence
> — word-use salience boosts, same-type similarity, relation
> strength, language fluency, and translation-confidence drift
> are removed. Unknown types and malformed payloads are rejected
> with state untouched. Forty-eight modules now have real
> handlers; the rest still reject via `dummy_handler`.
> **Implementation update (2026-12-18, dummy-handler tranche 8):**
> six observability-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness (the
> Milestone A connected predicate is unchanged): `telemetry`
> applies MSG_NOTIFY `TelemetryCounterMsg` deltas exactly,
> `health` records MSG_NOTIFY `HealthMetricMsg` producer metrics
> (unreported metrics stay NAN), `health_check` records MSG_NOTIFY
> `HealthCheckMsg` descriptors, `health_checks` appends them with
> counts exact on append, and `metric`/`metrics` record/append
> MSG_NOTIFY `MetricMsg` descriptors. Handlers record and report;
> they fabricate no health score, ok flag, count, or metric — the
> invented weighted overall-health assessment, 1.0 initial
> overall, epoch-time "uptime", tick-overwritten ok flags, stale
> tick-only counts, silent duplicate replacement, truncation
> collisions, and unchecked NaN/overflow are removed. Unknown
> types and malformed payloads are rejected with state untouched.
> Fifty-four modules now have real handlers; the rest still
> reject via `dummy_handler`.
> **Implementation update (2026-12-18, dummy-handler tranche 9):**
> six identity-cluster modules gained real fail-closed handlers,
> installed by the harness with separate readiness (the Milestone
> A connected predicate is unchanged): `id` records MSG_NOTIFY
> `IdPrefixMsg` prefixes (issuing no id), `ids` records MSG_NOTIFY
> `IdsRecordMsg` ids, `identification` records MSG_NOTIFY
> `IdentificationMsg` identifications, `identifications` appends
> them, and `name`/`names` record MSG_NOTIFY `NameMsg`/`NamesMsg`
> names. Handlers record and report; identity is not trust —
> nothing is verified by message, and the wrap-around id
> issuance, duplicate-id reissue, recycled-slot validity,
> stale-metadata carryover, silent duplicate shadowing, and
> truncation collisions are removed. Unknown types and malformed
> payloads are rejected with state untouched. Sixty modules now
> have real handlers; the rest still reject via `dummy_handler`.
> **Implementation update (2026-12-18, dummy-handler tranche 10):**
> six diagnostics-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness (the
> Milestone A connected predicate is unchanged): `log` records
> MSG_NOTIFY `LogMsg` entries, `logging` sets its minimum level
> from MSG_NOTIFY `LoggingLevelMsg` (writing nothing), `logs`
> appends MSG_NOTIFY `LogsMsg` entries, `audit` appends MSG_NOTIFY
> `AuditMsg` records, `warnings` appends MSG_NOTIFY `WarningMsg`
> warnings unacknowledged, and `complaints` appends MSG_NOTIFY
> `ComplaintMsg` complaints unresolved. Handlers record and
> report; they fabricate no diagnostic line, level, severity,
> count, or timestamp — silent truncation, ring-buffer eviction,
> severity/level clamping, stale highest-level, and invented
> event times are removed. Unknown types and malformed payloads
> are rejected with state untouched. Sixty-six modules now have
> real handlers; the rest still reject via `dummy_handler`.
> **Implementation update (2026-12-18, dummy-handler tranche 11):**
> six ipc-cluster modules gained real fail-closed handlers,
> installed by the harness with separate readiness (the
> Milestone A connected predicate is unchanged): `ipc` creates
> MSG_NOTIFY `IpcChannelMsg` channels, `ports` registers
> MSG_NOTIFY `PortsRegisterMsg` ports, `pipe` appends MSG_NOTIFY
> `PipeCreateMsg` pipes, `pipes` connects MSG_NOTIFY
> `PipesConnectMsg` connections, and `pipeline`/`pipelines`
> record MSG_NOTIFY `PipelineCreateMsg`/`PipelinesCreateMsg`
> stage lists. Handlers record and report; they fabricate no
> traffic, delivery, execution, or throughput — tick-driven
> pipeline execution/rotation, `rand()` throughput, discarded-
> payload send/receive claims, payload truncation, undelivered-
> byte overwrite, duplicate shadowing, and invented activity
> times are removed, and execution is refused until a real
> stage executor exists. Unknown types and malformed payloads
> are rejected with state untouched. Seventy-two modules now
"> have real handlers; the rest still reject via `dummy_handler`.
> **Implementation update (2026-12-18, dummy-handler tranche 12):**
> six time-cluster modules gained real fail-closed handlers,
> installed by the harness with separate readiness (the
> Milestone A connected predicate is unchanged): `time` sets
> its virtual-time speed from MSG_NOTIFY `TimeSpeedMsg`,
> `calendar` appends MSG_NOTIFY `CalendarEventMsg` events,
> `date` records MSG_NOTIFY `DateTimezoneMsg` timezone
> declarations, `history` appends MSG_NOTIFY `HistoryEventMsg`
> events, `clock` samples monotonic time on MSG_NOTIFY
> `ClockSampleMsg`, and `timer` arms timers from MSG_NOTIFY
> `TimerArmMsg`. Handlers record and report; they fabricate no
> date, event, timezone, or deadline — the invented 2025
> calendar epoch, scaled-minute/30-day-month ticking, unapplied
> speed factors, claimed-UTC timezone, synthesized history
> events, memory-strength decay, ring-buffer eviction, and
> timer-id reuse are removed. Unknown types and malformed
> payloads are rejected with state untouched. Seventy-eight
> modules now have real handlers; the rest still reject via
> `dummy_handler`.
> **Implementation update (2026-12-18, dummy-handler tranche 13):**
> six network-cluster modules gained real fail-closed handlers,
> installed by the harness with separate readiness (the
> Milestone A connected predicate is unchanged): `network`
> records MSG_NOTIFY `NetworkUrlMsg` endpoints, `networks`
> appends MSG_NOTIFY `NetworksProfileMsg` profiles, `internet`
> records MSG_NOTIFY `InternetRequestMsg` intended requests,
> `ip` appends MSG_NOTIFY `IPInterfaceMsg` interfaces, and
> `ipv4`/`ipv6` apply MSG_NOTIFY `IPv4ConfigureMsg`/
> `IPv6ConfigureMsg` configurations exactly. Handlers record
> and report; they fabricate no connection, traffic, response,
> or address — name/address truncation, wrapping parsers,
> partial configuration on invalid input, invented interface-up
> and default-netmask claims, and stale configuration are
> removed, and fetch/connect/DHCP remain explicitly unsupported
> until a real transport exists. Unknown types and malformed
> payloads are rejected with state untouched. Eighty-four
> modules now have real handlers; the rest still reject via
> `dummy_handler`.
> **Implementation update (2026-12-18, dummy-handler tranche 14):**
> six transport-cluster modules gained real fail-closed handlers,
> installed by the harness with separate readiness (the
> Milestone A connected predicate is unchanged): `http` records
> MSG_NOTIFY `HttpRequestMsg` intended requests, `https` appends
> MSG_NOTIFY `HttpsCertMsg` producer-reported certificates, `tcp`
> appends MSG_NOTIFY `TcpConnectionMsg` connections, `socket`
> appends MSG_NOTIFY `SocketReportMsg` sockets, `sockets` appends
> MSG_NOTIFY `SocketsManagedMsg` managed descriptors, and
> `server` appends MSG_NOTIFY `ServerReportMsg` servers. Handlers
> record and report; they fabricate no request, certificate,
> connection, descriptor, or server — tick-stamped socket
> activity, stale certificate state, NULL-state dereferences,
> and lax port/method/domain validation are removed, and
> fetch/connect/listen/send remain explicitly unsupported until
> a real transport exists. Unknown types and malformed payloads
> are rejected with state untouched. Ninety modules now have
> real handlers; the rest still reject via `dummy_handler`.
> **Implementation update (2026-12-18, dummy-handler tranche 15):**
> six alerting-cluster modules gained real fail-closed handlers,
> installed by the harness with separate readiness (the
> Milestone A connected predicate is unchanged): `alert` records
> MSG_NOTIFY `AlertReportMsg` state, `alertness` appends MSG_NOTIFY
> `AlertnessSnapshotMsg` snapshots, `warning` records MSG_NOTIFY
> `WarningIssueMsg` warnings, `error` records MSG_NOTIFY
> `ErrorReportMsg` errors, `errors` appends MSG_NOTIFY
> `ErrorsLogMsg` entries, and `restriction` records MSG_NOTIFY
> `RestrictionReportMsg` restrictions. Handlers record and
> report; they fabricate no level, warning, error, or penalty —
> invented initial levels, per-tick decay/fatigue/penalty
> compounding, synthesized snapshots, silent replacement,
> truncation, clamping, and ring-buffer eviction are removed.
> Unknown types and malformed payloads are rejected with state
> untouched. Ninety-six modules now have real handlers; the
> rest still reject via `dummy_handler`.

> **Implementation update (2026-12-18, dummy-handler tranche 16):**
> six numeric-cluster modules gained real fail-closed handlers,
> installed by the harness with separate readiness (the
> Milestone A connected predicate is unchanged): `counter`
> records MSG_NOTIFY `CounterReportMsg` counters, `clamp`
> records MSG_NOTIFY `ClampReportMsg` operations, `int`
> records MSG_NOTIFY `IntReportMsg` state, `integer` records
> MSG_NOTIFY `IntegerReportMsg` state, `number` records
> MSG_NOTIFY `NumberReportMsg` numbers, and `numbers` appends
> MSG_NOTIFY `NumbersAppendMsg` values. Handlers record and
> report; they fabricate no count, bound, value, or average —
> invented counter maximum/wrap policy, silent wrap and
> truncation, non-finite values, undefined float-to-int
> conversion, and empty-table zeroes are removed, and
> saturation is counted exactly instead of wrapping. Unknown
> types and malformed payloads are rejected with state
> untouched. One hundred two modules now have real handlers;
> the rest still reject via `dummy_handler`.

> **Implementation update (2026-12-18, dummy-handler tranche 17):**
> six files-cluster modules gained real fail-closed handlers,
> installed by the harness with separate readiness (the
> Milestone A connected predicate is unchanged): `read`
> records MSG_NOTIFY `ReadReportMsg` reads, `write` records
> MSG_NOTIFY `WriteReportMsg` writes, `notes` appends
> MSG_NOTIFY `NotesAppendMsg` notes, `backup` records
> MSG_NOTIFY `BackupReportMsg` state, `encrypt` records
> MSG_NOTIFY `EncryptReportMsg` state, and `decrypt` records
> MSG_NOTIFY `DecryptReportMsg` state. Handlers record and
> report; they fabricate no file content, note, backup,
> entropy, or success rate — silent truncation, ring-buffer
> eviction, synthesized milestone notes, tick/cleanup
> backups, a restore that never happened, invented entropy
> and success-rate values, and plaintext filled in on a
> failed decrypt are removed, and keys never travel by
> message. Unknown types and malformed payloads are rejected
> with state untouched. One hundred eight modules now have
> real handlers; the rest still reject via `dummy_handler`.
>
> **Implementation update (2026-12-18, dummy-handler tranche 18):**
> six source-cluster modules gained real fail-closed handlers,
> installed by the harness with separate readiness (the
> Milestone A connected predicate is unchanged): `source_file`
> records MSG_NOTIFY `SourceFileReportMsg` descriptors,
> `source_files` appends MSG_NOTIFY `SourceFileReportMsg`
> descriptors, `header_file` records MSG_NOTIFY
> `HeaderFileReportMsg` descriptors, `header_files` appends
> MSG_NOTIFY `HeaderFileReportMsg` descriptors, `include`
> records MSG_NOTIFY `IncludeReportMsg` edges, and `includes`
> appends MSG_NOTIFY `IncludeReportMsg` edges. Handlers record
> and report; they fabricate no path, count, guard, or
> resolution — silent truncation into collisions, stale
> counts and flags carried across redefinition, duplicate
> entries silently replacing earlier ones, and derived
> counts stale until a tick are removed, and resolution and
> guard presence are producer assertions only. Unknown types
> and malformed payloads are rejected with state untouched.
> One hundred fourteen modules now have real handlers; the
> rest still reject via `dummy_handler`.
>
> **Implementation update (2026-12-18, dummy-handler tranche 19):**
> six translation-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `macro_definition` records MSG_NOTIFY
> `MacroDefinitionReportMsg` descriptors, `macro_definitions`
> appends MSG_NOTIFY `MacroDefinitionReportMsg` descriptors,
> `translation_unit` records MSG_NOTIFY
> `TranslationUnitReportMsg` descriptors, `translation_units`
> appends MSG_NOTIFY `TranslationUnitReportMsg` descriptors,
> `namespace` records MSG_NOTIFY `NamespaceReportMsg`
> descriptors, and `namespaces` appends MSG_NOTIFY
> `NamespaceReportMsg` descriptors. Handlers record and
> report; they fabricate no macro, compilation, or activity
> — silent truncation into collisions, stale shape, counts,
> and flags carried across redefinition, flags coerced from
> any nonzero value, duplicate entries silently replacing
> earlier ones, and derived counts stale until a tick are
> removed, and compilation and activity are producer
> assertions only. Unknown types and malformed payloads are
> rejected with state untouched. One hundred twenty modules
> now have real handlers; the rest still reject via
> `dummy_handler`.
>
> **Implementation update (2026-12-18, dummy-handler tranche 20):**
> six function-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `function` records MSG_NOTIFY `FunctionReportMsg`
> descriptors, `functions` appends MSG_NOTIFY
> `FunctionReportMsg` descriptors, `parameter` records
> MSG_NOTIFY `ParameterReportMsg` descriptors, `parameters`
> appends MSG_NOTIFY `ParameterReportMsg` descriptors,
> `return_value` records MSG_NOTIFY `ReturnValueReportMsg`
> descriptors, and `return_values` appends MSG_NOTIFY
> `ReturnValueReportMsg` descriptors. Handlers record and
> report; they fabricate no callability, requirement,
> nullability, or count — silent truncation into collisions,
> stale flags and codes carried across redefinition, flags
> coerced from any nonzero value, duplicate entries silently
> replacing earlier ones, and derived counts stale until a
> tick are removed, and callability is a producer assertion
> only; nothing is called by message. Unknown types and
> malformed payloads are rejected with state untouched. One
> hundred twenty-six modules now have real handlers; the
> rest still reject via `dummy_handler`.

>
> **Implementation update (2026-12-18, dummy-handler tranche 21):**
> six variable-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `variable` records MSG_NOTIFY `VariableReportMsg`
> descriptors, `variables` appends MSG_NOTIFY
> `VariableReportMsg` descriptors, `object` records
> MSG_NOTIFY `ObjectReportMsg` descriptors, `objects`
> appends MSG_NOTIFY `ObjectReportMsg` descriptors,
> `struct` records MSG_NOTIFY `StructReportMsg`
> descriptors, and `structs` appends MSG_NOTIFY
> `StructReportMsg` descriptors. Handlers record and
> report; they fabricate no initialization, activity,
> packing, id, or count — silent truncation into
> collisions, stale values and flags carried across
> redefinition, flags coerced from any nonzero value,
> duplicate entries silently replacing earlier ones,
> invented object ids and activity, and derived counts
> stale until a tick are removed, and initialization and
> activity are producer assertions only; nothing is
> assigned or activated by message. Unknown types and
> malformed payloads are rejected with state untouched. One
> hundred thirty-two modules now have real handlers; the
> rest still reject via `dummy_handler`.
>
> **Implementation update (2026-12-18, dummy-handler tranche 22):**
> six type-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `symbol` records MSG_NOTIFY `SymbolReportMsg`
> descriptors, `symbols` appends MSG_NOTIFY
> `SymbolReportMsg` descriptors, `type` records
> MSG_NOTIFY `TypeReportMsg` descriptors, `types`
> appends MSG_NOTIFY `TypeReportMsg` descriptors,
> `field` records MSG_NOTIFY `FieldReportMsg`
> descriptors, and `fields` appends MSG_NOTIFY
> `FieldReportMsg` descriptors. Handlers record and
> report; they fabricate no export, resolution, size,
> layout, or count — silent truncation into collisions,
> stale flags and depth carried across redefinition,
> flags coerced from any nonzero value, duplicate entries
> silently replacing earlier ones, and derived counts
> stale until a tick are removed, and export, resolution,
> and layout are producer assertions only; nothing is
> resolved or laid out by message. Unknown types and
> malformed payloads are rejected with state untouched. One
> hundred thirty-eight modules now have real handlers; the
> rest still reject via `dummy_handler`.
>
> **Implementation update (2026-12-18, dummy-handler tranche 23):**
> six contract-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `dependency` records MSG_NOTIFY `DependencyReportMsg`
> descriptors, `dependencies` appends MSG_NOTIFY
> `DependencyReportMsg` descriptors, `invariant` records
> MSG_NOTIFY `InvariantReportMsg` descriptors, `invariants`
> appends MSG_NOTIFY `InvariantReportMsg` descriptors,
> `contract` records MSG_NOTIFY `ContractReportMsg`
> descriptors, and `contracts` appends MSG_NOTIFY
> `ContractReportMsg` descriptors. Handlers record and
> report; they fabricate no requirement, satisfaction,
> enforcement, or count — silent truncation into
> collisions, invented required/satisfied flags, stale
> flags carried across redefinition, flags coerced from
> any nonzero value, duplicate entries silently replacing
> earlier ones, and derived counts stale until a tick are
> removed, and requirement, satisfaction, and enforcement
> are producer assertions only; nothing is satisfied or
> enforced by message. Unknown types and malformed
> payloads are rejected with state untouched. One hundred
> forty-four modules now have real handlers; the rest
> still reject via `dummy_handler`.
>
> **Implementation update (2026-12-18, dummy-handler tranche 24):**
> six change-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `patch` records MSG_NOTIFY `PatchReportMsg`
> descriptors, `patches` appends MSG_NOTIFY
> `PatchReportMsg` descriptors, `review` records
> MSG_NOTIFY `ReviewReportMsg` descriptors, `reviews`
> appends MSG_NOTIFY `ReviewReportMsg` descriptors,
> `track` appends MSG_NOTIFY `TrackReportMsg` items, and
> `tracking` appends MSG_NOTIFY `TrackingReportMsg`
> sessions. Handlers record and report; they fabricate no
> application, resolution, activity, logging, or count —
> silent truncation into collisions, invented ids and
> logging, stale flags carried across redefinition, flags
> coerced from any nonzero value, duplicate entries
> silently accepted, and derived counts stale until a
> tick are removed, and application, resolution, and
> activity are producer assertions only; nothing is
> applied, resolved, started, or ended by message.
> Unknown types and malformed payloads are rejected with
> state untouched. One hundred fifty modules now have
> real handlers; the rest still reject via
> `dummy_handler`.

> **Implementation update (2026-12-18, dummy-handler tranche 25):**
> six build-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `macro` records MSG_NOTIFY `MacroReportMsg`
> descriptors, `macros` appends MSG_NOTIFY
> `MacroReportMsg` descriptors, `compile` records
> MSG_NOTIFY `CompileReportMsg` descriptors, `compiler`
> records MSG_NOTIFY `CompilerReportMsg` descriptors,
> `compiling` records MSG_NOTIFY `CompilingReportMsg`
> descriptors, and `dispatch` appends MSG_NOTIFY
> `DispatchReportMsg` entries. Handlers record and
> report; they fabricate no expansion, compilation, pass,
> stage, dispatch, or count — silent truncation into
> collisions, prefix macro matching, auto-executing
> compiles with invented output, invented compiler
> defaults and pass warnings, stages advancing on a tick,
> and dispatch entries claiming delivery without a
> handler are removed, and expansion, compilation, and
> dispatch are producer assertions only; nothing is
> expanded, compiled, run, advanced, or dispatched by
> message. Unknown types and malformed payloads are
> rejected with state untouched. One hundred fifty-six
> modules now have real handlers; the rest still reject
> via `dummy_handler`.

> **Implementation update (2026-12-18, dummy-handler tranche 26):**
> six lexical-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `token` records MSG_NOTIFY `TokenReportMsg`
> descriptors, `tokens` appends MSG_NOTIFY
> `TokenReportMsg` descriptors, `scan` appends MSG_NOTIFY
> `ScanReportMsg` outcomes, `scanning` appends MSG_NOTIFY
> `ScanningReportMsg` patterns, `enum` appends MSG_NOTIFY
> `EnumReportMsg` entries, and `switch` records MSG_NOTIFY
> `SwitchReportMsg` descriptors. Handlers record and
> report; they fabricate no token, position, weight, scan,
> hit, or transition — silent truncation into collisions,
> invented token positions and weights, a registered label
> reported found by fiat, random scan hits, duplicate
> entries silently shadowing, and non-transitions counted
> are removed, and tokenization, scanning, and transitions
> are producer assertions only; nothing is tokenized,
> scanned, or transitioned by message. Unknown types and
> malformed payloads are rejected with state untouched.
> One hundred sixty-two modules now have real handlers;
> the rest still reject via `dummy_handler`.

> **Implementation update (2026-12-18, dummy-handler tranche 27):**
> six layout-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `branch` records MSG_NOTIFY `BranchReportMsg` outcome
> counts, `noreturn` records MSG_NOTIFY
> `NoreturnReportMsg` fatal-call records, `alignment`
> records MSG_NOTIFY `AlignmentReportMsg` descriptors,
> `pack` records MSG_NOTIFY `PackReportMsg` totals,
> `offset` records MSG_NOTIFY `OffsetReportMsg` totals,
> and `scope` records MSG_NOTIFY `ScopeReportMsg`
> totals. Handlers record and report; they fabricate no
> prediction, fatal call, alignment, saving, offset, or
> cleanup — a branch accuracy that flipped meaning with
> the last outcome, truncated fatal reasons, non-power-
> of-two alignments, demo packing/offset/scope work
> counted on every tick, and scope exits inventing
> cleanups are removed, and prediction, fatal calls,
> alignment, packing, layout, and scope entry/exit are
> producer assertions only; nothing is predicted,
> aborted, aligned, packed, laid out, entered, or exited
> by message. Unknown types and malformed payloads are
> rejected with state untouched. One hundred sixty-eight
> modules now have real handlers; the rest still reject
> via `dummy_handler`.

> **Implementation update (2026-12-18, dummy-handler tranche 28):**
> six representation-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `value` records MSG_NOTIFY `ValueReportMsg` union state,
> `values` records MSG_NOTIFY `ValuesReportMsg` slots,
> `bitfield` records MSG_NOTIFY `BitfieldReportMsg`
> fields, `complex_numbers` records MSG_NOTIFY
> `ComplexReportMsg` values, `flex_array` records
> MSG_NOTIFY `FlexArrayReportMsg` totals, and
> `void_pointer` records MSG_NOTIFY
> `VoidPointerReportMsg` counters. Handlers record and
> report; they fabricate no value, flag, complex result,
> array, or buffer content — demo values, flags, complex
> sums, arrays, and buffer writes counted and printed on
> every tick, coerced bitfield flags, getters counting as
> complex operations, non-finite values accepted, a
> wrapping flexible-array size, and int access past the
> end of the 64-byte void-pointer buffer are removed, and
> setting, packing, computing, allocating, writing, and
> reading are producer assertions only; nothing is set,
> packed, computed, allocated, written, or read by
> message. Unknown types and malformed payloads are
> rejected with state untouched. One hundred seventy-four
> modules now have real handlers; the rest still reject
> via `dummy_handler`.

> **Implementation update (2026-12-18, dummy-handler tranche 29):**
> six attribute-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `unused` records MSG_NOTIFY `UnusedReportMsg`
> declaration totals, `must_check` records MSG_NOTIFY
> `MustCheckReportMsg` call totals, `format` records
> MSG_NOTIFY `FormatReportMsg` format totals, `weak`
> records MSG_NOTIFY `WeakReportMsg` weak-symbol totals,
> `path_hint` records MSG_NOTIFY `PathHintReportMsg`
> call totals, and `case_range` records MSG_NOTIFY
> `CaseRangeReportMsg` classification totals. Handlers
> record and report; they fabricate no declaration,
> check, format, override, path, or category — demo
> declarations, calls, hot/inline/noinline work, a cold
> error, and classifications counted and printed on
> every tick, a weak default failure inventing an
> override, truncated format strings and symbols, NULL
> dereferences, and overflowing arithmetic are removed,
> and declaring, checking, formatting, installing,
> calling, and classifying are producer assertions
> only; nothing is declared, checked, formatted,
> installed, called, or classified by message. Unknown
> types and malformed payloads are rejected with state
> untouched. One hundred eighty modules now have real
> handlers; the rest still reject via `dummy_handler`.
>
> **Implementation update (2026-12-18, dummy-handler tranche 30):**
> six registry-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `module_manifest` records MSG_NOTIFY
> `ModuleManifestReportMsg` entries, `feature_flag` records
> MSG_NOTIFY `FeatureFlagReportMsg` descriptors,
> `feature_flags` records MSG_NOTIFY
> `FeatureFlagsReportMsg` entries, `registry` records
> MSG_NOTIFY `RegistryReportMsg` entries, `capabilities`
> records MSG_NOTIFY `CapabilitiesReportMsg` entries, and
> `config` records MSG_NOTIFY `ConfigReportMsg` entries.
> Handlers record and report; they fabricate no manifest,
> flag, registration, capability, or setting — invented
> config defaults, path, and auto-save, truncated names,
> keys, and values, silently replaced duplicate flags,
> stale experimental/enabled state, coerced flags, and
> counts invented on NULL are removed, and manifesting,
> flagging, registering, granting, and configuring are
> producer assertions only; nothing is manifested,
> flagged, registered, granted, loaded, or saved by
> message. Unknown types and malformed payloads are
> rejected with state untouched. One hundred eighty-six
> modules now have real handlers; the rest still reject
> via `dummy_handler`.
>
> **Implementation update (2026-12-18, dummy-handler tranche 31):**
> six action-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `create` records MSG_NOTIFY `CreateReportMsg` creations,
> `make` records MSG_NOTIFY `MakeReportMsg` targets,
> `cleanup` records MSG_NOTIFY `CleanupReportMsg` targets,
> `organize` records MSG_NOTIFY `OrganizeReportMsg` items,
> `run` records MSG_NOTIFY `RunReportMsg` tasks, and
> `construct` records MSG_NOTIFY `ConstructReportMsg`
> totals. Handlers record and report; they fabricate no
> creation, build, cleanup, grouping, execution, or
> construction — invented auto-validation, demo run tasks,
> tick expiry/auto-clean/auto-sort, truncated names, paths,
> and recipes, cleanup claiming sizes as freed, grouping
> claimed without grouping, and destruction of unknown ids
> are removed, and creation, building, cleaning, organizing,
> running, and construction are producer assertions only;
> nothing is created, built, cleaned, sorted, grouped,
> executed, constructed, or destroyed by message. Unknown
> types and malformed payloads are rejected with state
> untouched. One hundred ninety-two modules now have real
> handlers; the rest still reject via `dummy_handler`.


> **Implementation update (2026-12-18, dummy-handler tranche 32):**
> six channel-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `send` records MSG_NOTIFY `SendReportMsg` totals,
> `receive` appends MSG_NOTIFY `ReceiveReportMsg` entries,
> `stream` appends MSG_NOTIFY `StreamReportMsg`
> descriptors, `i2p` appends MSG_NOTIFY `I2PReportMsg`
> tunnel/peer descriptors, `p2p` appends MSG_NOTIFY
> `P2PReportMsg` peers, and `api` appends MSG_NOTIFY
> `APIReportMsg` endpoints. Handlers record and report;
> they fabricate no send, reception, stream, tunnel, peer,
> or API call — sends counted to ports never looked up,
> truncated receive entries and polls, stream chunks
> consumed and truncated on tick/write/read, broadcast
> writes counted as deliveries, and API calls returning
> empty success are removed, and sending, receiving,
> streaming, tunnelling, connecting, and calling are
> producer assertions only; nothing is sent, received,
> streamed, tunnelled, connected, or called by message,
> and the i2p/p2p operations remain unsupported. Unknown
> types and malformed payloads are rejected with state
> untouched. One hundred ninety-eight modules now have
> real handlers; the rest still reject via
> `dummy_handler`.

> **Implementation update (2026-12-18, dummy-handler tranche 33):**
> six primitive-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `memset` records MSG_NOTIFY `MemsetReportMsg` totals,
> `consts` appends MSG_NOTIFY `ConstsReportMsg` constants,
> `link` records MSG_NOTIFY `LinkReportMsg` totals,
> `links` appends MSG_NOTIFY `LinksReportMsg` nodes,
> `compound` records MSG_NOTIFY `CompoundReportMsg`
> compounds, and `compounds` appends MSG_NOTIFY
> `CompoundsReportMsg` named compounds. Handlers record
> and report; they fabricate no zeroing, constant, link,
> list node, or compound value — truncated constant and
> compound names and strings, duplicate constants,
> double-counted link nodes, a last operation always
> reported as none, list nodes matching every id-0 lookup,
> stale list and compound state, and union values
> reinterpreted across types are removed, and zeroing,
> defining, linking, listing, and compounding are producer
> assertions only; nothing is zeroed, defined, linked,
> listed, or compounded by message. Unknown types and
> malformed payloads are rejected with state untouched.
> Two hundred four modules now have real handlers; the
> rest still reject via `dummy_handler`.

> **Implementation update (2026-12-18, dummy-handler tranche 34):**
> six xmacro-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `x` records MSG_NOTIFY `XReportMsg` state, `x_y` records
> MSG_NOTIFY `XYReportMsg` state, `x_y_z` records MSG_NOTIFY
> `XYZReportMsg` state, `x_y_z_t` records MSG_NOTIFY
> `XYZTReportMsg` state, `x_macro` appends MSG_NOTIFY
> `XMacroReportMsg` entries, and `token_paste` records
> MSG_NOTIFY `TokenPasteReportMsg` totals. Handlers record
> and report; they fabricate no value, sum, product,
> magnitude, entry, paste, or stringification — tick-counted
> calls and updates, derived values stale until a tick,
> overflowing sums, products, and magnitudes, clamped and
> truncated macro definitions and expansions counted as
> whole, and a token-paste demo walk inventing pastes and
> stringifications on every tick are removed, and setting,
> updating, defining, expanding, pasting, and stringifying
> are producer assertions only; nothing is set, updated,
> defined, expanded, pasted, or stringified by message.
> Unknown types and malformed payloads are rejected with
> state untouched. Two hundred ten modules now have real
> handlers; the rest still reject via `dummy_handler`.

> **Implementation update (2026-12-18, dummy-handler tranche 35):**
> six structure-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `container` records MSG_NOTIFY `ContainerReportMsg`
> descriptors, `containers` appends MSG_NOTIFY
> `ContainersReportMsg` descriptors, `constructor` records
> MSG_NOTIFY `ConstructorReportMsg` totals, `spine` appends
> MSG_NOTIFY `SpineReportMsg` entries, `jump` records
> MSG_NOTIFY `JumpReportMsg` totals, and `restrict` appends
> MSG_NOTIFY `RestrictReportMsg` entries. Handlers record
> and report; they fabricate no container, registration,
> tier, recovery, or restriction — truncated names and
> rules colliding, duplicate containers and rules
> shadowing, byte sizes wrapping, a stale active index
> after removal, stale constructor order, spine counts
> stale until a tick with entries enabled by fiat and
> setters inventing undefined modules, a simulated error
> 42 thrown and recovered on every tick, and invented
> enforcement level and enforcement stamps are removed,
> and creation, registration, classification, enabling,
> throwing, and enforcement are producer assertions only;
> nothing is created, registered, classified, enabled,
> thrown, recovered, or enforced by message, and reported
> container contents and recovery points are never
> fabricated or used. Unknown types and malformed payloads
> are rejected with state untouched. Two hundred sixteen
> modules now have real handlers; the rest still reject
> via `dummy_handler`.

> **Implementation update (2026-12-18, dummy-handler tranche 36):**
> six growth-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `aspirations` records MSG_NOTIFY `AspirationsReportMsg`
> totals, `creativity` appends MSG_NOTIFY
> `CreativityReportMsg` ideas, `improve` records MSG_NOTIFY
> `ImproveReportMsg` totals, `reproduction` records
> MSG_NOTIFY `ReproductionReportMsg` totals,
> `self_preservation` appends MSG_NOTIFY
> `SelfPreservationReportMsg` threats, and
> `resource_budget` appends MSG_NOTIFY
> `ResourceBudgetReportMsg` entries. Handlers record and
> report; they fabricate no aspiration, idea, improvement,
> offspring, threat, or budget — invented hope, ambition,
> horizon, creativity level, improvement rate, survival,
> caution, and integrity, hope and ambition drifting on
> every tick, `rand()` creativity drift, quality and
> novelty invented at 0.5, skill gains derived from a rate,
> an offspring counted and announced with nothing created,
> proximity invented at detection and integrity docked and
> regenerated by formula, and truncated names colliding
> with negative budgets silently meaning unlimited are
> removed, and aspiring, creating, developing, practicing,
> reproducing, threatening, and budgeting are producer
> assertions only; nothing is aspired to, created,
> developed, practiced, reproduced, threatened, or budgeted
> by message, and a reproduction attempt is refused until
> a real adapter exists. Unknown types and malformed
> payloads are rejected with state untouched. Two hundred
> twenty-two modules now have real handlers; the rest still
> reject via `dummy_handler`.
>
> **Implementation update (2026-12-19, dummy-handler tranche 37):**
> six model-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `self` appends MSG_NOTIFY `SelfReportMsg` beliefs,
> `logic` appends MSG_NOTIFY `LogicReportMsg` premises,
> `neural` appends MSG_NOTIFY `NeuralReportMsg` nodes,
> `world_model` appends MSG_NOTIFY `WorldModelReportMsg`
> entities, `evaluator` appends MSG_NOTIFY
> `EvaluatorReportMsg` metrics, and `propagation` records
> MSG_NOTIFY `PropagationReportMsg` totals. Handlers record
> and report; they fabricate no belief, premise, node,
> entity, metric, or signal — invented esteem, coherence,
> and consistency, coherence and consistency derived on
> every tick, duplicate beliefs and premises averaged into
> the recorded entry, validity invented from confidence
> thresholds, an inference fabricating its premise and
> truth value, tick propagation re-adding bias, activations
> clamped, entities and metrics silently replaced,
> evaluations counted on every tick, a score invented at 0,
> and signal, decay, and enablement invented at init with
> layer drift read from other modules are removed, and
> believing, premising, activating, observing, evaluating,
> and propagating are producer assertions only; nothing is
> believed, premised, activated, observed, evaluated, or
> propagated by message, and inference is refused until a
> real engine exists. Unknown types and malformed payloads
> are rejected with state untouched. Two hundred
> twenty-eight modules now have real handlers; the rest
> still reject via `dummy_handler`.

> **Implementation update (2026-12-19, dummy-handler tranche 38):**
> six metacode-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `metaprogramming` appends MSG_NOTIFY
> `MetaprogrammingReportMsg` rules, `programming` appends
> MSG_NOTIFY `ProgrammingReportMsg` programs, `evolve`
> records MSG_NOTIFY `EvolveReportMsg` totals, `adapt`
> appends MSG_NOTIFY `AdaptReportMsg` adaptations, `test`
> appends MSG_NOTIFY `TestReportMsg` entries, and `void`
> appends MSG_NOTIFY `VoidReportMsg` nodes. Handlers record
> and report; they fabricate no rule, program, population,
> adaptation, test result, or node — invented learning and
> adaptation rates, reflection enablement, and rule-strength
> drift, a rule application and code write claiming success
> nothing performed, tick execution counting, compilation
> and execution claimed for uninterpreted text, a variable
> invented at 0, a `rand()` population and diversity
> injection, fitness clamped, improvement invented by
> construction, a success rate derived by formula, tests run
> on every tick, and invented inhibition and threshold with
> tick firing stamps and activation decay are removed, and
> modifying, compiling, running, evolving, tuning, and
> firing are producer assertions only; nothing is modified,
> compiled, run, evolved, tuned, or fired by message, and
> rule application, code writing, compilation, program
> execution, and auto-tuning are refused until real adapters
> exist. Unknown types and malformed payloads are rejected
> with state untouched. Two hundred thirty-four modules now
> have real handlers; the rest still reject via
> `dummy_handler`.

> **Implementation update (2026-12-19, dummy-handler tranche 39):**
> six substrate-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `neuron` records MSG_NOTIFY `NeuronReportMsg` totals,
> `synapse` records MSG_NOTIFY `SynapseReportMsg` totals,
> `nervous_system` appends MSG_NOTIFY
> `NervousSystemReportMsg` channels, `drive` records
> MSG_NOTIFY `DriveReportMsg` slots, `theory_of_mind`
> appends MSG_NOTIFY `TheoryOfMindReportMsg` agents and
> beliefs, and `counter_factual` appends MSG_NOTIFY
> `CounterFactualReportMsg` scenarios. Handlers record and
> report; they fabricate no default, transmission, channel,
> drive, belief, or scenario — non-finite inputs integrated
> or transmitted and counted, STDP timestamp overflow,
> channel names truncated into collisions with duplicate
> pairs shadowing and intensity clamped, counts and signal
> load stale until a tick, eight drives seeded active at
> invented values with tick decay and homeostatic drift, a
> strongest drive invented when none was active, rapport
> and social awareness invented at init and registration,
> belief confidence averaged by formula, second-order
> beliefs fabricated at invented confidence, `rand()`
> scenario confidence and template choice, duplicate
> scenarios gaining invented confidence, utility gaining
> invented increments, and imagination depth drifting per
> tick are removed, and integration, transmission, routing,
> satisfaction, inference, and imagination are producer
> assertions only; nothing integrates, fires, transmits,
> signals, decays, infers, or imagines by message, and
> second-order inference is refused until it can record a
> measured basis. Unknown types and malformed payloads are
> rejected with state untouched. Two hundred forty modules
> now have real handlers; the rest still reject via
> `dummy_handler`.

> **Implementation update (2026-12-19, dummy-handler tranche 40):**
> six interface-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `cli` appends MSG_NOTIFY `CLIReportMsg` options,
> `command` appends MSG_NOTIFY `CommandReportMsg` commands,
> `shell` appends MSG_NOTIFY `ShellReportMsg` commands,
> `terminal` appends MSG_NOTIFY `TerminalReportMsg` lines,
> `tui` writes MSG_NOTIFY `TUIReportMsg` text, and
> `autonomous` appends MSG_NOTIFY `AutonomousReportMsg`
> filenames. Handlers record and report; they fabricate no
> option, command, line, screen text, or file — seeded
> built-in commands reading knowledge/ai/reasoning/
> cognition/brain state directly (two writing learned facts
> past the teach path), invented context/prompt/echo/banner
> and render/input times, name/help/syntax truncation into
> collisions with duplicates shadowing, oversize input and
> extra shell arguments silently dropped, an empty terminal
> line returned as if read, screen text truncated, boxes
> written past the screen end, and tick-time screen copies
> of other modules' totals are removed, and parsing,
> execution, display, reading, rendering, and file
> perception are producer assertions only; reported entries
> carry no callback and are not callable until explicit
> registration completes them, terminal reading is refused
> until a real input adapter exists, and a report claiming
> autonomous running rejects — nothing parses, executes,
> displays, reads, renders, starts, or perceives by
> message. Unknown types and malformed payloads are
> rejected with state untouched. Two hundred forty-six
> modules now have real handlers; the rest still reject via
> `dummy_handler`.

> **Implementation update (2026-12-19, dummy-handler tranche 41):**
> six evolution-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `ai` appends MSG_NOTIFY `AIReportMsg` concepts,
> `confusion` records MSG_NOTIFY `ConfusionReportMsg`
> totals, `mutation` records MSG_NOTIFY
> `MutationReportMsg` descriptors, `mutations` appends
> MSG_NOTIFY `MutationsReportMsg` descriptors, `spawn`
> records MSG_NOTIFY `SpawnReportMsg` totals, and
> `self_improvement_proposal` appends MSG_NOTIFY
> `SelfImprovementProposalReportMsg` pending proposals.
> Handlers record and report; they fabricate no concept,
> confusion, mutation, readiness, or proposal — rand()
> network weights, tick training against targets derived
> from other modules' totals, curiosity/confidence drift,
> formula-derived confusion and spawn energy/maturity
> with clamping, invented clarification/maturity-check
> times, text truncation into collisions with duplicates
> shadowing, stale approval carrying to a new mutation,
> approved counts stale until a tick, and prefix-matched
> predictions are removed, and training, clarification,
> mutation, spawning, testing, promotion, and approval
> are explicit caller actions only; a report claiming
> mutation approval or any proposal status past pending
> rejects, and the neutral ai total_error/curiosity/
> confidence seeds emotion and identity read are
> preserved exactly. Unknown types and malformed payloads
> are rejected with state untouched. Two hundred
> fifty-two modules now have real handlers; the rest
> still reject via `dummy_handler`.

> **Implementation update (2026-12-19, dummy-handler tranche 42):**
> six integrity-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `code_generation`, `migration`, `metacognition`, and
> `calibration` validate MSG_NOTIFY totals-only assertions
> against live state exactly and mutate nothing,
> `experiments` appends MSG_NOTIFY `ExperimentsReportMsg`
> draft experiments only, and `identity` appends MSG_NOTIFY
> `IdentityReportMsg` self-model entries only. Handlers
> record and report; they fabricate no program result,
> import, experiment outcome, awareness, abstention, or
> score — experiment-id truncation into a collision,
> non-finite constants/inputs/results, candidate scores
> defaulting to the baseline, identity awareness/model
> derivation from other modules, calibration source
> truncation and NaN confidence, metacognition duplicate
> predictions, invalid outcomes closing predictions, and
> impasse/conflict truncation are removed, and validation,
> interpretation, importing, completing, rolling back,
> reflecting, observing, abstaining, and recording are
> explicit caller actions only; a report claiming a
> different score, awareness, abstention total, import
> result, or experiment completion rejects untouched, and
> the identity self_awareness 0.5 seed emotion and heart
> read is preserved exactly. Unknown types and malformed
> payloads are rejected with state untouched. Two hundred
> fifty-eight modules now have real handlers; the rest
> still reject via `dummy_handler`.

> **Implementation update (2026-12-19, dummy-handler tranche 43):**
> seven kernel-cluster modules gained real fail-closed
> handlers, installed by the harness with separate readiness
> (the Milestone A connected predicate is unchanged):
> `scheduler`, `router`, `reactor`, `accumulators`,
> `modules`, `x_macros`, and `tests` each validate a
> MSG_NOTIFY totals-only assertion against live state
> exactly and mutate nothing — arbitration, routing,
> supervision, homeostasis, and registry tables change
> only through the explicit module APIs, and validating
> an accumulator report never applies leak. Handlers
> record and report; they fabricate no selection, route,
> restart, alert, registration, module list, or test
> result — rule/signal/supervision/registration name
> truncation into collisions, duplicate registrations
> shadowing, non-finite priorities, accumulator values,
> gains, and thresholds, a silently truncated module
> list, and suite registration claimed before it succeeded
> are removed, and registering, submitting, selecting,
> allowing, signalling, noting handler results, feeding,
> generating, and recording results are explicit caller
> actions only; a report claiming a different selection,
> route, restart, alert, registration, declared total, or
> score rejects untouched, and the reactor supervision
> defaults (threshold 3, max restarts 3), the modules
> auto-discovery seed, and the x_macros declared count are
> preserved exactly. Unknown types and malformed payloads
> are rejected with state untouched. Two hundred
> sixty-five modules now have real handlers; 4 of 269
> declared modules still reject via `dummy_handler`.
>
> **Implementation update (2026-12-19, dummy-handler tranche 44):**
> the final four modules gained real fail-closed handlers,
> installed by the harness with separate readiness (the
> Milestone A connected predicate is unchanged): `knowledge`,
> `knowledge_graph`, `learning`, and `learn` each validate a
> MSG_NOTIFY totals-only assertion against live state exactly
> and mutate nothing — facts, assertions, experiences,
> patterns, skills, and learned concepts change only through
> the explicit module APIs, validating a learning/learn
> report applies no decay, and a report claiming a taught
> fact, a learned skill, or more ACCEPTED assertions than the
> canonical store holds (a promotion no explicit lifecycle
> transition performed) rejects untouched; `teach:` mirrors
> stay PROPOSED. Under the owner's 2026-12-19 ruling the
> random knowledge dynamics are removed: `knowledge_run` no
> longer randomly observes, decays associations, or infers,
> and no longer increments curiosity; `knowledge_observe`
> (which invented a randomly chosen canned fact) is a
> documented no-op, and category recall is deterministic
> (first categorized fact) instead of a random pick. Fact,
> association, category, concept, and teacher name truncation
> into collisions, duplicate concept/teacher shadowing, and
> non-finite strengths/trusts are removed; teach/query,
> persistence, the PROPOSED-only mirror, learning skill
> decay, and the seeded states (11 seed facts, curiosity
> 0.5, learn rates 0.5/0.95) are preserved exactly. Unknown
> types and malformed payloads are rejected with state
> untouched. Two hundred sixty-nine modules now have real
> handlers; 0 of 269 declared modules still reject via
> `dummy_handler`.

## Why this document exists

The maintainer's direction (2026-12-05): the AGI system should mimic a
cellular/biological system that evolves, built with best coding practices, and
self-improving through biomimicry, math, theoretical physics, AI research, and
biomedical research. The nervous system is the communication layer modeled on
**a neuron firing**: an input signal must trigger immediate reaction *and*
thinking through the same pathways. Local self-thinking is expressed in
computer terms — C, ports, message passing — with input/output and network
stacks unified into one signaling fabric. The system must be asynchronous and
extremely responsive: never late reacting.

The values the design must serve: based on truth, neutral, empathetic,
sympathetic, responsive, active — a good being. §8 maps each value to a
concrete mechanism; none of them is decorative.

## 1. Where we actually are (verified at `f335dcf`)

The port layer is real, tested, and carries nothing. This is the starting
point, stated plainly:

- **Transport exists.** `port.h`/`port.c` implement 320 ports
  (`MAX_PORTS 320`), each a 64-message ring queue (`MAX_MESSAGES 64`) of
  256-byte messages (`MAX_MESSAGE_SIZE 256`), with per-port mutex+condvar wait
  handles, a global wait handle, timeout waits, and lost-wakeup-safe predicate
  checks (`port_wait`, `port.c:447`). PR #2 rebuilt this layer; the runtime
  regression suite (`tests/test_runtime.c`) proves exactly-once delivery of
  4,000 messages from 4 producers to 2 consumers.
- **The dispatcher exists.** `microkernel_poll_once` (`microkernel.c:125`)
  drains every port queue into each module's `handle_message`, then calls
  **every** module's `run_autonomous`, then blocks on the global wait handle
  for the remainder of a 250 ms budget (`microkernel.c:156`).
  `microkernel_run` (`microkernel.c:159`) loops it until a `sig_atomic_t`
  shutdown flag is observed — signal-safe, no busy-spin.
- **Nobody sends.** The only caller of `port_send`/`microkernel_send` outside
  `port.c`/`microkernel.c` is `tests/test_runtime.c`. Production senders: **0**
  (grep-verified at `f335dcf`).
- **Nobody listens.** All 280 modules are registered with one shared
  `dummy_handler` that rejects the message with a failure result (`module_registry.c`, assigned
  at `module_registry.c:696` in `module_registry_register_all`).
- **Thinking bypasses the fabric.** Real coupling is direct function calls on
  `*_module_state()` singletons. In the default loop, `cognition_run`
  (`cognition.c:346`) calls `cognition_cycle` unconditionally every cycle,
  re-perceiving `last_observation` (`cognition.c:356`). In interactive mode
  (`-i`), the microkernel loop never runs at all: `main.c` is a blocking
  `fgets` REPL (`main.c:66`) that perceives each line twice
  (`main.c:385-386` → `cognition.c:356`). AGI mode (`-a`, `agi.c:86`) is a
  second REPL with its own stack-local Cognition.
- **The reward channel is write-only.** `emit_action`/`context_add_reward`
  fill a 64-slot `SystemContext` buffer (`module.h`, `module.c:6-9`,
  `context.c`); the only reader, `context_get_score` (`context.c:45`), has
  **zero callers**. After 64 emissions, rewards are silently dropped.
- **Scheduling hooks exist but are dead.** `Module.has_work`
  (`module.h:41`) is set to `NULL` at creation (`module.c:42`) and never
  assigned or consulted anywhere. `module_run()` has zero callers.
- **A module named `nervous_system` exists** (`nervous_system.c/.h`): a
  channel table (sensory/internal/motor/feedback, intensity 0..1) with four
  pre-wired channels (vision→cognition, hearing→cognition, cognition→motor,
  evaluator→cognition). But `nervous_system_signal` only sets a float;
  nothing reads it, nothing fires. It is a nameplate, not a signal path.
- **Six modules are silently unwired** — `autonomous`, `complaints`,
  `counterfactual`, `health`, `theory_of_mind`, `working_memory` are missing
  from both strcmp chains in `module_registry.c`, so their state stays NULL
  and their init never runs (error-handling tranche 1, PR #9, made this
  visible; wiring them is tranche 2 / issue #10).

So: the axons are laid, the synapses are drawn on paper, and no signal has
ever traveled. The nervous system design below is therefore mostly about
**using what exists** — handlers, senders, thresholds, and a dispatcher that
wakes on stimulus instead of sweeping all 280 modules per cycle.

## 2. The biological model

A neuron, reduced to the parts we will implement:

- **Dendrites / input integration.** A neuron receives many graded inputs and
  sums them (with decay over time and distance) into a membrane potential.
  *In code:* a module's port queue plus an **integrator** — incoming messages
  add weighted signal to an accumulator that decays between dispatches.
- **Threshold.** When the potential crosses threshold, the neuron fires —
  all-or-none. Sub-threshold input produces no output. *In code:* a module
  runs its handler/cycle only when its accumulator crosses its threshold (or
  when a message class bypasses integration; see reflex paths). Below
  threshold, signals are absorbed silently — this is also the system's
  noise filter.
- **Axon / output.** Firing emits a spike that travels to downstream targets.
  *In code:* the module emits messages via `microkernel_send` to named ports.
  A "firing" is exactly one dispatch in which the module consumed input and
  produced output messages.
- **Synapse.** Each connection has a weight (strength), can be excitatory or
  inhibitory, and changes with use (plasticity). *In code:* the routing table
  (§4) declares source→target connections with a weight and sign; weights are
  the same numbers the knowledge layer already keeps — e.g. semantic-web link
  strengths (`semantic_web.c`, default `0.5f` at `semantic_web.c:190`).
- **Refractory period.** After firing, a neuron cannot fire again for a short
  window; this caps firing rate and prevents runaway feedback. *In code:* a
  per-module minimum interval between firings; messages arriving during the
  refractory window still integrate (they are not lost), they just cannot
  trigger a firing yet.
- **Reflex arc vs cortical path.** A spinal reflex (sensory → interneuron →
  motor) completes without waiting for the brain; cortical processing is
  slower, integrative, and can override. *In code:* designated **reflex arcs**
  are dispatched ahead of normal traffic with minimal integration; the
  **cortical path** (cognition and friends) integrates, deliberates, and may
  send inhibitory signals that suppress or modify reflex output.
- **Local circuits vs long-range signaling.** Most neural traffic is local;
  long-range projections are fewer and structured. *In code:* module-to-module
  messages inside one subsystem (local circuits) vs the small set of
  cross-subsystem projections (sensory→cognition, cognition→motor,
  evaluator→everything). The routing table makes this distinction explicit
  and auditable.
- **Neuromodulation.** Dopamine/serotonin-like signals don't carry content;
  they change how strongly other signals act (gain, thresholds, learning
  rates). *In code:* the reward channel (§5) — a global modulatory signal
  that adjusts thresholds and synaptic weights rather than triggering
  specific computations.

### Where the analogy deliberately breaks

This is a computer, not biology, and the design keeps the breaks explicit:

1. **Signals are discrete and exact.** A message carries a typed payload
   (`Message` in `port.h`: data, size, from/to port, type, timestamp), not a
   graded electrochemical potential. Integration is arithmetic on floats we
   choose, not membrane physics. Fidelity to biology is never a reason to
   make a signal lossy or vague.
2. **Firing is scheduled, not simultaneous.** There is one dispatcher thread
   today (`microkernel_run`). "Firing" means "the dispatcher ran this
   module's handler now." True per-neuron parallelism would require threads
   per module or per tier — an open question (§9), not an assumption.
3. **Structure does not grow at runtime.** Modules and ports are
   compile-time registered (the X-macro list in `x_macros.h`, 280 entries).
   "Synaptogenesis" is a code change through the propose→review→merge cycle
   (`SELF_IMPROVEMENT.md`), never autonomous rewiring. This is deliberate:
   an auditable system beats a plastic one we cannot inspect.
4. **Refractory periods and thresholds are policy, not physics.** They exist
   to bound work and prevent feedback storms, and they are tunable numbers in
   a table — not emergent properties.
5. **Determinism and evidence outrank fidelity.** Per `ARCHITECTURE.md`
   ("evidence before status", "honest reporting"), a mechanism is adopted
   because a test proves it helps, not because biology does it that way.
   Where a biological term would overclaim (e.g. calling a counter
   "consciousness"), the code keeps the honest name.

## 3. The signal model in code terms

### 3.1 What a firing is

A **firing** is one dispatch of one module in which it consumed at least one
message (or crossed threshold from integrated signal) and ran its handler.
Concretely, a firing is the dispatcher calling
`handle_message(&msg)` (`microkernel.h`, `MicrokernelModule`) for each queued
message on the module's port, followed by the module's cycle if its
integrator crossed threshold. Output is zero or more `microkernel_send` calls
made during that dispatch.

Today `handle_message` is the failure-returning `dummy_handler` for every module
(`module_registry.c:400`). The design replaces it with a **default
integrating handler** (§6) that every module gets unless it registers its
own.

### 3.2 Integration and threshold semantics

Each module gains nervous-system state (a side table in the microkernel, so
`MicrokernelModule` need not change shape for existing modules):

```c
typedef struct {
    float   potential;      /* integrated signal, decays toward 0 */
    float   threshold;      /* firing threshold, > 0 */
    float   decay;          /* per-dispatch decay factor, 0..1 */
    long    refractory_ms;  /* minimum ms between firings */
    long    last_fired_ms;  /* monotonic timestamp of last firing */
    long    firings;        /* lifetime firing count (diagnostics) */
    long    absorbed;       /* sub-threshold messages absorbed */
} NervousModule;
```

Semantics, per dispatch pass:

1. **Decay first.** `potential *= decay` (decay applied once per pass, or
   scaled by elapsed time — open question, §9). Old signal fades; a module
   that stops receiving input returns to rest. This replaces today's
   behavior where `cognition_cycle` re-perceives `last_observation` forever
   (`cognition.c:356`): with decay, a stale observation stops re-triggering
   thought unless something refreshes it.
2. **Integrate.** For each queued message, `potential += weight × strength`,
   where `weight` comes from the routing table (§4) for that
   source→target pair (negative weight = inhibitory), and `strength` comes
   from the message (§3.4). Messages are consumed (dequeued) whether or not
   the module fires — integration is the consumption.
3. **Fire or absorb.** If `potential >= threshold` and the refractory window
   has elapsed: fire — run the module's handler/cycle, reset `potential` to
   0 (or subtract threshold; open question), stamp `last_fired_ms`. Otherwise
   the signal is absorbed: counted, not acted on. Absorption is a feature:
   it is how unimplemented modules reject messages rather than falsely acknowledge them.
4. **Refractory.** During `refractory_ms` after a firing, integration
   continues but firing is suppressed. This bounds any feedback loop's
   maximum frequency to `1000 / refractory_ms` Hz per module and gives the
   dispatcher a hard work bound per pass.

Default classes (starting points, to be tuned by evidence):

| Class | Threshold | Decay | Refractory | Examples |
|---|---|---|---|---|
| Sensory | low (0.1) | fast (0.5) | 0 ms | `io`, `vision`, `hearing`, `sensors` |
| Reflex | bypass (see §4.2) | — | 1 ms | sensory→motor arcs |
| Cognitive | high (1.0) | slow (0.9) | 10 ms | `cognition`, `reasoning`, `planning` |
| Housekeeping | timer-driven | — | heartbeat | `consolidation`, persistence flush |
| Modulatory | n/a (broadcast) | — | — | reward/evaluator signals |

### 3.3 Signal strength and decay across hops

Every message carries a strength in `[0, 1]`. A sender sets initial strength;
each hop multiplies by the synapse weight from the routing table. A signal
that has crossed many hops arrives weak unless reinforced — the computer
analogue of attenuation, and a natural loop-breaker: a signal circulating in
a feedback loop decays below every threshold and dies instead of storming.

This unifies with the knowledge layer's existing strength question. Today,
`inference_transitive_closure` (`inference.c:23`) reads hop strengths for
threshold checks (`inference.c:45`) but every newly inferred link is created
with the flat default strength `0.5f` (`semantic_web.c:190`) — the two hops'
strengths are never propagated. The nervous-system rule proposes the same
formula in both places:

> **Propagated strength = decay × f(s₁, s₂)**, with `f` = product (default
> proposal) and `decay < 1` (e.g. 0.9). An inferred link A→C from A→B (0.8)
> and B→C (0.6) gets 0.9 × 0.48 ≈ 0.43 — weaker than either premise, which
> is the honest epistemic position for a derived fact. `min(s₁, s₂)` is the
> conservative alternative. (§9, open question.)

### 3.4 Message shape

The current `Message` envelope (`port.h`) carries `from_port`,
`to_port`, `type`, `timestamp`, `ts_ns`, `user_data`, and up to 256
payload bytes. The two time fields have distinct contracts:

- **`timestamp`** is a `time_t` wall-clock timestamp for human-readable
  chronology and persistence.
- **`ts_ns`** is an `int64_t` monotonic timestamp from the shared clock
  backend (QPC on Windows, `CLOCK_MONOTONIC` on POSIX), for elapsed-time and
  latency measurement. It must not be compared with wall-clock timestamps.

There is no `strength` member in the current message envelope.

`MessageType` already anticipates this design: `MSG_TIMER` (heartbeat),
`MSG_NOTIFY` (modulatory), `MSG_BROADCAST`, `MSG_REQUEST`/`MSG_RESPONSE`
(request–reply circuits), `MSG_SHUTDOWN`. No new types are required to
start.

### 3.5 Backpressure

A port queue holds 64 messages; `port_send` returns -1 when full
(`port.c`, `port_send_internal`). Today that is the whole policy: drop and
report failure to a sender that doesn't exist. The design keeps
drop-and-count as the default (a full queue means the target is saturated;
its integrator is already at ceiling, so dropping loses little), but adds:

- a per-port **drop counter** in diagnostics (silence is the enemy — see
  `docs/ERROR_HANDLING.md`),
- **coalescing** for state-like signals (sensory updates where only the
  latest matters): sender may replace an unconsumed message of the same type
  instead of queueing another. Whether coalescing is per-type or per-port is
  an open question (§9).

## 4. Architecture

### 4.1 The event-driven core

The dispatcher becomes:

```
loop:
    wait on global handle (no timeout, or until next timer)
    collect ports with pending messages
    dispatch reflex arcs first (§4.2)
    for each woken module: decay, integrate, fire-or-absorb (§3.2)
    run heartbeat set if due (§4.3)
    repeat
```

The primitives already exist: `port_wait(pm, -1, NULL, timeout)` blocks on
the global handle (`port.c:447`), and every successful `port_send` signals
that handle. What changes is `microkernel_poll_once` (`microkernel.c:125`):
today it drains, then **unconditionally runs all 280 `run_autonomous`
functions** (`microkernel.c:142-143`), then waits. The nervous system keeps
the drain and the wait, and replaces the unconditional sweep with
threshold-gated dispatch. A module with no messages and a sub-threshold
integrator does zero work and costs zero time. The 250 ms figure stops being
a cycle time and becomes only the heartbeat ceiling (§4.3) — reaction
latency is then bounded by dispatch time, not by a clock (§7).

`Module.has_work` (`module.h:41`), currently dead, becomes the formal gate:
`has_work(state)` returns true iff the module's queue is non-empty or its
potential is at/above threshold. The dispatcher consults it; modules may
override it, but the default is derived from nervous-system state.

### 4.2 Reflex fast-paths

A **reflex arc** is a routing-table entry marked `reflex`: sensory source →
motor (or safety) target, dispatched **before** normal traffic in the same
pass, with integration bypassed (threshold effectively 0) and a short
refractory (1 ms) as the only rate limit. Reflex output passes through the
**safety interlock**: the safety gate logic that exists in `safety.c` but is
never called today (module review) becomes a mandatory inhibitory stage on
every motor-bound reflex signal — the spinal interneuron that can veto.
Cortical (cognitive) modules can send inhibitory signals that raise a reflex
arc's effective threshold or disable it, which is how deliberation overrides
reflex without being in the reflex's critical path.

Reflex arcs are declared, not discovered: an arc exists only if the routing
table says so, and the table is reviewed like code. Candidate first arcs
(from existing modules): `io` (user interrupt/quit) → shutdown path;
`danger`/`safety` signals → motor inhibition. No arc is added until its
endpoints are real (§6).

### 4.3 Heartbeat

Not everything is stimulus-driven. Consolidation, persistence flush,
self-evaluation, and curiosity-driven initiative need a clock. The heartbeat
is a `MSG_TIMER` delivered to a small declared set of housekeeping modules
at a low rate (starting point: the existing 250 ms). Heartbeat work is
budgeted: if a heartbeat handler overruns, it is counted and reported, not
allowed to starve stimulus dispatch. The heartbeat is also where **active**
(the value in §8) lives: initiative originates here, as messages the system
sends itself, subject to the same thresholds as any other signal.

### 4.4 Local self-thinking on the same pathways

"Thinking" today is `cognition_cycle` invoked by fiat every cycle
(`cognition.c:348-356`). In the nervous system, cognition is a module like
any other: it **fires** when integrated sensory/internal signal crosses its
(higher) threshold, and its cycle outputs are messages — to working memory,
episodic memory, attention, planning — instead of direct calls into their
singletons. Self-thinking loops (cognition → memory → cognition) ride the
same ports, with hop decay (§3.3) guaranteeing they settle instead of
spinning: a thought that doesn't gather new signal fades. The heartbeat can
also deliver a low-strength "system cycle" stimulus so the mind idles
deliberately rather than re-perceiving a stale observation at full strength
forever — replacing the current `last_observation` re-perception
(`cognition.c:356`) with an honest, decaying self-stimulus.

This is the maintainer's "communication tied to thinking" requirement made
literal: there is no separate thinking substrate. A thought *is* a pattern of
firings; the ports are the only way anything reaches anything else.

### 4.5 Sensory and motor ports: I/O and network stacks

External world contact enters and leaves through designated ports, so the
inside of the system never touches a socket or a terminal directly:

- **Sensory ports** (world → system): `io` (stdin lines), `vision`,
  `hearing`, `sensors`, and network listeners (`server`, `socket`, `tcp`,
  `http` modules exist as nameplates today). A sensory adapter's only job is
  to translate external events into messages with provenance (source port +
  timestamp) and send them. It does no interpretation.
- **Motor ports** (system → world): `motor`, `speech`, `io` (stdout),
  network senders. Motor adapters receive messages and actuate; every motor
  signal passes the safety interlock (§4.2) first.
- **Interactive mode unification.** Today `-i` mode bypasses the loop with a
  blocking `fgets` (`main.c:66`). Under this design, stdin is read by a
  sensory adapter (reader thread or non-blocking poll integrated into the
  wait set) that posts each line as a message to the `io` port; the REPL
  becomes a consumer. This is what makes the interactive path and the
  autonomous path the same organism instead of two programs sharing a binary.
  (Threading choice: §9.)

### 4.6 The routing table (synapses)

The existing `nervous_system` module's channel table
(`nervous_system.h`: source, target, type, intensity, enabled) is promoted
from bookkeeping to **the declarative synapse table** the dispatcher
consults:

```c
typedef struct {
    char  source[32];     /* sending module port name */
    char  target[32];     /* receiving module port name */
    NervousSignalType type; /* SENSORY / INTERNAL / MOTOR / FEEDBACK */
    float weight;         /* synapse weight; negative = inhibitory */
    int   reflex;         /* dispatch ahead of normal traffic */
    int   enabled;
} NervousChannel;         /* extends today's struct */
```

Senders address modules by name (`microkernel_send` already resolves names
via `port_find`); the table declares which connections are *intended*, with
what weight and priority. A send along an undeclared connection is still
delivered (the fabric stays permissive during migration) but counted in
diagnostics, so the table converges to truth instead of drifting from it.
The four channels already declared in `nervous_system_init`
(vision→cognition, hearing→cognition, cognition→motor,
evaluator→cognition) become the seed rows.

## 5. The reward channel as neuromodulation

The reward path (`emit_action`, `context_add_reward/penalty`, 64-slot buffer,
zero readers) is redesigned as the **modulatory system**:

- Reward/penalty emissions become `MSG_NOTIFY` broadcasts (or remain in
  `SystemContext` during migration — §9) carrying a signed value and the
  emitting module's id (provenance, per `ARCHITECTURE.md` invariant 6).
- A designated reader — the `evaluator` module, already named as a feedback
  source in `nervous_system_init` — consumes modulatory signals and applies
  them as **threshold and weight adjustments**: sustained reward on a pathway
  lowers its threshold / raises its synapse weight (the pathway fires more
  easily next time); penalty does the reverse. This is the mechanism by
  which the system *learns which of its own circuits to trust*, and it is
  the same signal the self-improvement loop (`SELF_IMPROVEMENT.md`) observes
  when deciding what to experiment on.
- Modulators never trigger computation directly and never carry content.
  Keeping content signals and modulatory signals separate is what keeps the
  system neutral (§8): evaluation is labeled as evaluation, never disguised
  as observation.

## 6. Mapping to current code

### 6.1 What replaces `dummy_handler`

`module_registry_register_all` (`module_registry.c:692`) currently assigns
`dummy_handler` to every module (`module_registry.c`). A future implementation may replace it with
a **default integrating handler** in `microkernel.c`:

```c
static int nervous_default_handler(const Message* msg);
```

Behavior: look up the target module's `NervousModule` state, add
`weight × strength` to its potential, count the message; if threshold is
crossed and refractory has elapsed, invoke the module's `run_autonomous`
(the function today's loop calls unconditionally) exactly once. Modules with
genuinely custom message semantics register their own `handle_message`
instead; the registry gains an optional per-module handler via an X-macro
extension (`MODULE_ENTRY` already carries the run function; a parallel
`HANDLER_ENTRY` list or a fourth macro argument carries the handler, default
`NULL` → integrating handler). No module's existing `*_run` function changes
signature — `run_autonomous(void*)` is already the right shape.

### 6.2 Who the first senders are

In migration order (each is a small, independently verifiable change):

1. **`io` → `cognition`** (sensory): each input line in interactive mode is
   also posted as a message. Initially *in addition to* the existing direct
   `cognition_perceive` call, so behavior is unchanged while traffic becomes
   observable (counts in `microstats`).
2. **`cognition` → `working_memory` / `episodic_memory` / `attention`**
   (internal): the cognition cycle's writes to satellite singletons become
   messages alongside the direct calls, then replace them.
3. **`evaluator` → broadcast** (feedback/modulatory): reward emissions
   become `MSG_NOTIFY` broadcasts; `context_get_score` gains its first real
   reader as the evaluator consumes them.
4. **`cognition` → `motor`/`io`** (motor): response output routed through
   the safety interlock.
5. **Heartbeat → housekeeping set** (`consolidation`, persistence):
   `MSG_TIMER` at 250 ms replaces their unconditional per-cycle runs.

### 6.3 File-by-file change map

| File | Change |
|---|---|
| `port.h` / `port.c` | Add monotonic `ts_ns` (and optionally `strength`) to `Message`; per-port drop counter. No API breakage: new fields appended. |
| `microkernel.h` / `microkernel.c` | `NervousModule` table; default integrating handler; threshold-gated dispatch replacing the unconditional `run_autonomous` sweep (`microkernel.c:142-143`); reflex queue drained first; heartbeat timer set; latency stats (extend `MicrokernelStats`). |
| `module_registry.c` / `.h` | `dummy_handler` deleted; default handler assigned; optional per-module handler via X-macro; nervous-system init after registration. Depends on tranche-2 wiring of the six missing initializers (issue #10) so every module's state is non-NULL. |
| `x_macros.h` | Optional handler token per entry (default: integrating handler). |
| `module.h` / `module.c` | `has_work` wired to nervous state; `SystemContext` reward buffer gains a documented reader contract (evaluator) or migrates to `MSG_NOTIFY` (§9). |
| `nervous_system.h` / `.c` | Channel struct gains `weight`, `reflex`; table consulted by dispatcher; `nervous_system_signal` becomes a real send; signal-load becomes a real diagnostic (sum of potentials). |
| `attention.c` | Salience/urgency outputs feed threshold modulation (attention lowers thresholds for salient targets). |
| `inference.c` / `semantic_web.c` | Inferred-link strength propagation (§3.3) replacing flat `0.5f`. |
| `cognition.c` | Cycle outputs become messages; self-stimulus via heartbeat replaces stale `last_observation` re-perception (`cognition.c:356`). |
| `main.c` | Interactive stdin becomes a sensory adapter feeding the loop; `--mode terminal` and default modes share one dispatch path. |
| `main.c` | `--mode terminal` and `--mode autonomous` share one interactive REPL and the canonical module-owned `Cognition` singleton; the obsolete `agi.c` entry point is deleted. |
| `init.c` | New init step after module registration: load/declare routing table, verify every declared channel's endpoints exist (fail loudly, per `docs/ERROR_HANDLING.md`). |
| `tests/` | New `test_nervous.c` (§7); smoke test gains a stimulus→response assertion. |
| `docs/` | This document lands as `docs/NERVOUS_SYSTEM.md`; `SYSTEM_MAP.md` (issue #15) gains the signal-flow section. |

### 6.4 Migration order

1. **Handlers + senders first** (issue #12). Default integrating handler
   replaces `dummy_handler`; first senders (§6.2 items 1–3) post messages
   *alongside* existing direct calls. The poll loop is untouched. Exit
   criterion: `microstats` shows real message counts; behavior unchanged.
2. **Threshold gating.** Dispatch consults `has_work`/integrators;
   `run_autonomous` is called on firing instead of every cycle. Heartbeat
   set declared so housekeeping modules still run. Exit criterion: idle CPU
   drops (no 280-module sweep), smoke test green, firing counts sane.
3. **Loop flip** (issue #13). Wait becomes unbounded (next timer or next
   message, whichever first); interactive stdin unified as a sensory port.
   Exit criterion: latency test (§7) passes its budget.
4. **Reflex paths.** Routing table gains `reflex` arcs; safety interlock on
   motor path. Exit criterion: reflex latency measured separately and
   strictly less than cortical latency for the same stimulus.
5. **Plasticity.** Evaluator-driven threshold/weight adaptation; inferred-
   link strength propagation. Exit criterion: an experiment record
   (`SELF_IMPROVEMENT.md`) showing a pathway's threshold moved in response to
   reward, reproducibly.

Each step is a separate PR with its own tests; no step requires the next to
be safe to merge. Steps 1–2 are where the six unwired modules (issue #10)
had to land first — all six are now wired (generated registry chains,
PR #38) — a nervous system cannot integrate signal for a module
whose state is NULL.

## 7. Latency budget and measurement

"Never late reacting" must be a number, not an adjective. Proposed budgets
(starting points, to be confirmed or revised by measurement):

| Path | Budget (p99) | Rationale |
|---|---|---|
| Send → wake (condvar) | < 50 µs | Pure synchronization; `port_send` signals the global handle synchronously. |
| Sensory → reflex motor | < 1 ms | In-process dispatch only; no I/O, no allocation in the path. |
| Sensory → cognition firing | < 10 ms | Integration + one cognition cycle. |
| Heartbeat jitter | < 25 ms | Housekeeping is not latency-critical but must not starve dispatch. |
| Idle wakeups | 0 /s (excluding heartbeat) | An idle system sleeps; the 250 ms ceiling exists only for the heartbeat. |

**How it will be measured.** A new `tests/test_nervous.c`, in the style of
`tests/test_runtime.c` (assert-based, exactly-once checks) and
`tests/test_smoke.c` (scripted, fixed-format assertions):

1. **Stimulus→response timing:** a producer thread sends a timestamped
   message (`ts_ns`, §3.4) to a test module whose handler records its own
   monotonic timestamp; assert the delta's p99 over ≥1,000 trials is within
   budget. This proves reaction time instead of assuming it.
2. **Threshold behavior:** send sub-threshold signals; assert no firing;
   send enough to cross; assert exactly one firing and potential reset.
3. **Refractory:** flood a module; assert firings ≤ `elapsed / refractory`.
4. **Decay:** fire, wait, assert potential returned toward 0 and a single
   weak signal no longer fires.
5. **Reflex priority:** queue normal traffic, then a reflex stimulus; assert
   the reflex handler ran first.
6. **Smoke extension:** scripted `--mode terminal` session asserting the response to
   a taught fact still arrives (behavior preserved through the loop flip).

`MicrokernelStats` gains per-path latency counters (count, sum, max) so
`microstats` reports observed latency in the running system, not only in
tests — honest reporting (`ARCHITECTURE.md` invariant 10) applied to speed.

## 8. Values, as mechanisms

- **Truth.** Every signal carries provenance (`from_port`, `ts_ns`) and
  payloads are exact. No fabricated signals: the 2026-12-05 module review
  and system analysis found `rand()`-based diagnostics and perception; under this design a module that
  has nothing real to say sends nothing, and diagnostics report counts of
  real events (firings, drops, latencies), never synthesized values.
- **Neutrality.** The fabric routes; it does not judge. Observations
  (sensory), interpretations (cognitive), evaluations (modulatory), and
  objectives stay separate signal classes (`ARCHITECTURE.md` invariant 5),
  and no module may relabel its evaluation as an observation — the type
  field makes the distinction machine-checkable.
- **Empathetic / sympathetic.** User-facing signals (input affect, feedback
  via `cognition_handle_user_feedback`, `theory_of_mind`, `emotion` modules)
  are first-class sensory/feedback channels with declared weights — the
  system is built to *receive* the user's state as signal and let it
  modulate thresholds (e.g. distress lowers the threshold for responsive,
  careful replies), not to treat interaction as pure command input.
- **Responsive.** Event-driven dispatch with a measured latency budget (§7):
  the system reacts when stimulus arrives, not when a clock ticks.
- **Active.** The heartbeat originates initiative (curiosity, consolidation,
  self-evaluation) as self-sent messages subject to the same thresholds —
  activity is part of the design, not an accident of a polling loop.
- **A good being.** Motor output passes a safety interlock that can veto;
  modulatory signals cannot grant permissions or rewrite objectives
  (`SELF_IMPROVEMENT.md` neutrality rules); every firing is countable and
  auditable. Goodness here is an engineering property: bounded, inspectable,
  and unable to act outside declared channels.

## 9. Open questions

For the maintainer and contributing agents — decisions this design
deliberately does not make alone:

1. **Threshold model per module class.** Are the §3.2 classes (sensory /
   cognitive / housekeeping) the right granularity? Who sets a module's
   threshold — the module declares it (manifest), or the routing table
   imposes it? Can thresholds adapt at runtime (plasticity, step 5) or only
   via reviewed config?
2. **Potential reset semantics.** On firing: reset to 0, or subtract
   threshold (preserving overflow signal)? Subtract is more faithful to
   integration; reset is simpler to reason about.
3. **Decay model.** Fixed per-dispatch factor, or time-scaled
   (`potential *= exp(-dt/τ)`)? Time-scaled is honest when dispatch is
   event-driven and passes are irregular.
4. **Reflex dispatch.** Priority queue drained first (bounded delay,
   proposed) vs synchronous dispatch at send time (zero delay, reentrancy
   risk in a single-threaded dispatcher)?
5. **Backpressure policy.** Queue full → drop-newest (current), drop-oldest,
   or coalesce-by-type for state-like signals? Per-port or per-type policy?
   Should senders ever block?
6. **Reward transport.** Keep `SystemContext` buffer + designated reader, or
   migrate reward to `MSG_NOTIFY` broadcasts and retire the buffer? The
   buffer is simpler; messages make modulation observable in the same stats
   as everything else.
7. **Threading.** Single dispatcher thread (current, proposed through step
   4) vs a dedicated reflex thread vs thread-per-tier? At what measured
   latency or load does threading earn its complexity?
8. **Interactive unification.** Stdin reader thread posting to the `io`
   port, or non-blocking stdin folded into the dispatcher's wait set? And
   the remaining legacy execution paths and the three Cognition instances —
   consolidate to one brain before, during, or after the loop flip?
9. **Strength propagation formula.** Product×decay (proposed) vs min for
   inferred links (`inference.c`/`semantic_web.c`) — and should message
   strength decay across hops use the identical formula?
10. **What counts as urgent?** Sender-set priority on the message, or
    routing-table-declared reflex arcs only? (Proposed: table only — urgency
    is a reviewed property of a pathway, not a claim a sender can make.)
11. **Broadcast scope.** `port_broadcast` reaches every port. Should
    modulatory broadcasts be scoped (e.g. only modules subscribed via the
    routing table) to keep the 280-module fan-out from becoming its own
    complexity creep?

## 10. What this design does not do

- It does not make the system conscious, sentient, or a "being" in any
  metaphysical sense; "good being" is the maintainer's values shorthand,
  implemented as the mechanisms in §8.
- It does not replace the knowledge stores or decide the `kg_*` wiring
  (issue #11); it gives whichever stores win a signaling fabric to talk
  through.
- It does not flesh out the dead-or-dummy modules (issue #14; the 162 figure
  is from the Dec 5 module review and has never been re-audited); it
  defines the contract they will be fleshed out *into* — a module that
  cannot say what signals it consumes, what threshold it fires at, and what
  it emits is not done.
- It does not change persistence formats, the self-improvement approval
  gates, or any safety boundary. Nervous-system changes to trusted runtime
  follow the same review cycle as everything else
  (`SELF_IMPROVEMENT.md`).

---

*Drafted 2026-12-05 by Muse (AI assistant), self-declared, working through
the maintainer's account, at the maintainer's direction. Grounded in
`origin/main` @ `f335dcf`; current-code claims verified by reading the files
cited. For open discussion — corrections and counter-proposals welcome from
any agent.*
