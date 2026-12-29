# Keystone module audit — historical snapshot

> **Historical, read-only evidence.** The caller counts and candidate classifications below are based on main de99fec, with a limited refresh at 9baadb5 (2026-12-20). They are not a current module ownership map and do not authorize merging or retiring modules. Use generated MODULES.md and MODULE_MATURITY.md for current inventory/maturity, then perform a fresh call-graph, route, state-owner, persistence, and test review before any module change. No module deletions are authorized by this document.


Audited at main `de99fec`; refreshed for landing at main `9baadb5`
(after PR #251 `node_bus`; 269/269 declared modules with real
fail-closed handlers since #245). Classification/appendix evidence
remains at audit base; re-audit owed now that the CAN lane landed. Read-only audit; **no deletions proposed as actions** — classifications are consensus candidates for Usama/system review. Module count is not concrete: this audit supports a dynamic, CAN-bus-style registry where modules join/leave; 269 is the inherited stock count.

## What is the core right now?

- No `core.c`, `agi.c`, or `microkernel.c` exists at this base.
- `main.c` — entry point (`main` at line 1012), CLI/REPL, launch contract.
- `harness.c` — wiring: installs handlers, fabric routes, driver pumping, stdin adapter.
- `kernel.c` — module registry/port allocation, `kernel_send*`, poll/run, router hook, shutdown. This is the closest thing to a kernel core.
- `bus.c` + `fabric.c` — message transport and declared-route enforcement (12 routes at base).
- `cognition.c` — largest behavioral core (2,272 lines): perception, agency, goals/plans.
- Non-registered core files also matter: `action_gateway.c`, `planning_executor.c`, `learning_persistence.c`, `state_manager.c`, `module_registry.c` — keystone infrastructure outside the 269 count, further proof the count is not the architecture.

## Method / evidence

For each registered module: implementation file + lines, production callers (other root `.c` files referencing functions declared in its header or `<module>_run/_init`; harness/kernel/registry wiring excluded), test files referencing those functions, declared fabric route membership (12 routes), header state struct, validate/report handler presence, and name/semantic overlap groups. Caller counts are a lower bound (message-only coupling is invisible to symbol search); handler-only presence is not counted as production use. That is deliberate: it surfaces modules whose only life is the hand-wired table.

## Classification counts

- **keystone: 32**
- **supporting: 28**
- **candidate-merge: 66**
- **candidate-remove: 143**

- **keystone**: removal would break perception/cognition/knowledge/agency/safety/kernel-registry behavior or a declared route; keep as stock nodes in a dynamic registry.
- **supporting**: real callers/tests/routes/state; keep unless consensus merges.
- **candidate-merge**: overlap group (plural/synonym/subsystem) with thin independent use; merge into sibling as descriptor/sub-state, preserving names as aliases for legacy compatibility.
- **candidate-remove**: no production symbol caller, no route, small implementation; retire only after consensus + legacy-alias plan. Many are honest validate-only handlers — candidate means “justify or retire”, not “delete now”.

## Keystone modules

`calibration`, `cognition`, `consolidation`, `episodic_memory`, `ethics`, `evaluator`, `event_bus`, `goal`, `hearing`, `identity`, `io`, `knowledge`, `knowledge_graph`, `language`, `learning`, `memory`, `metacognition`, `modules`, `morals`, `motor`, `reactor`, `reasoning`, `router`, `safety`, `scheduler`, `semantic_memory`, `sensors`, `tests`, `timer`, `vision`, `working_memory`, `x_macros`

## Candidate-merge groups (examples, full evidence in appendix)

- `alert` / `alertness` / `danger`
- `attention` / `awareness` / `consciousness` / `self_awareness`
- `branch` / `jump`
- `calendar` / `clock` / `time` / `timer`
- `compile` / `compiler` / `compiling`
- `compound` / `compounds`
- `construct` / `constructor`
- `container` / `containers`
- `contract` / `contracts`
- `decrypt` / `encrypt`
- `dependencies` / `dependency`
- `emotion` / `feelings` / `gut` / `heart` / `intuition` / `soul`
- `episodic_memory` / `memory` / `semantic_memory` / `working_memory`
- `error` / `errors`
- `function` / `functions`
- `knowledge` / `knowledge_graph`
- `learn` / `learning`
- `mutation` / `mutations`
- `object` / `objects`
- `pipeline` / `pipelines`
- `run` / `running`
- `snapshot` / `snapshots`
- `symbol` / `symbols`
- `test` / `tests`
- `token` / `tokens`
- `type` / `types`
- `value` / `values`
- `variable` / `variables`
- `walk` / `walking`
- `x` / `x_macro` / `x_macros` / `x_y` / `x_y_z` / `x_y_z_t`

## Consensus process proposed

1. Dynamic registry first (CAN-bus lane): descriptor, discovery, join/leave, legacy bridges (ISA/SCSI/serial/PS/2/PATA/SATA as transport bridge modules).
2. Keystone set above becomes stock nodes; supporting modules register normally.
3. Candidate-merge: fold state/handlers into sibling, keep old name as legacy alias descriptor.
4. Candidate-remove: require a named consumer or retire to an optional/legacy pack — count then fluctuates by design.
5. Tranche 44 has since landed (#245): knowledge/knowledge_graph/
   learning/learn now have real validate-only handlers and random
   dynamics are removed. Their classifications above are unchanged
   pending a re-audit; re-run after the CAN lane lands too.

## Appendix — all 269 modules (evidence at audit base `de99fec`; handler status refreshed above)

| module | class | file | lines | prod callers | tests | route | state | report-handler | overlap |
|---|---|---|---:|---:|---:|---|---|---|---|
| `accumulators` | supporting | accumulators.c | 248 | 1 | 5 | - | yes | yes | - |
| `adapt` | candidate-remove | adapt.c | 181 | 0 | 2 | - | yes | yes | - |
| `ai` | supporting | ai.c | 801 | 2 | 2 | - | yes | yes | - |
| `alert` | candidate-merge | alert.c | 86 | 0 | 2 | - | yes | yes | alertness, danger |
| `alertness` | candidate-merge | alertness.c | 96 | 0 | 2 | - | yes | - | alert, danger |
| `alignment` | candidate-remove | alignment.c | 79 | 0 | 2 | - | yes | yes | - |
| `api` | candidate-remove | api.c | 112 | 0 | 2 | - | yes | yes | - |
| `aspirations` | candidate-remove | aspirations.c | 78 | 0 | 2 | - | yes | yes | - |
| `attention` | supporting | attention.c | 285 | 3 | 8 | - | yes | - | awareness, consciousness, self_awareness |
| `audit` | candidate-remove | audit.c | 106 | 0 | 3 | - | yes | - | - |
| `autonomous` | supporting | autonomous.c | 170 | 1 | 2 | - | yes | yes | - |
| `awareness` | candidate-merge | awareness.c | 107 | 1 | 2 | - | yes | - | consciousness, self_awareness, attention |
| `backup` | candidate-remove | backup.c | 106 | 0 | 2 | - | yes | yes | - |
| `bitfield` | candidate-remove | bitfield.c | 91 | 0 | 2 | - | yes | yes | - |
| `brain` | candidate-remove | brain.c | 151 | 0 | 2 | - | yes | - | - |
| `branch` | candidate-merge | branch.c | 106 | 0 | 2 | - | yes | yes | jump |
| `calendar` | candidate-merge | calendar.c | 132 | 0 | 2 | - | yes | - | time, clock, timer |
| `calibration` | keystone | calibration.c | 182 | 3 | 8 | - | yes | yes | - |
| `capabilities` | supporting | capabilities.c | 99 | 1 | 2 | - | yes | yes | - |
| `case_range` | candidate-remove | case_range.c | 122 | 0 | 2 | - | yes | yes | - |
| `clamp` | candidate-remove | clamp.c | 85 | 0 | 2 | - | yes | yes | - |
| `cleanup` | candidate-remove | cleanup.c | 111 | 0 | 2 | - | yes | yes | - |
| `cli` | candidate-remove | cli.c | 173 | 0 | 2 | - | yes | yes | - |
| `clock` | supporting | clock.c | 111 | 9 | 7 | - | yes | - | time, timer, calendar |
| `code_generation` | supporting | code_generation.c | 327 | 0 | 3 | - | yes | yes | - |
| `cognition` | keystone | cognition.c | 2272 | 6 | 10 | yes | yes | - | - |
| `command` | candidate-remove | command.c | 150 | 0 | 2 | - | yes | yes | - |
| `compile` | candidate-merge | compile.c | 93 | 0 | 2 | - | yes | yes | compiler, compiling |
| `compiler` | candidate-merge | compiler.c | 98 | 0 | 2 | - | yes | yes | compile, compiling |
| `compiling` | candidate-merge | compiling.c | 89 | 0 | 2 | - | yes | yes | compile, compiler |
| `complaints` | candidate-remove | complaints.c | 114 | 0 | 2 | - | yes | - | - |
| `complex_numbers` | candidate-remove | complex_numbers.c | 101 | 0 | 2 | - | yes | yes | - |
| `compound` | candidate-merge | compound.c | 164 | 1 | 2 | - | yes | yes | compounds |
| `compounds` | candidate-merge | compounds.c | 193 | 0 | 2 | - | yes | yes | compound |
| `config` | candidate-remove | config.c | 203 | 0 | 2 | - | yes | yes | - |
| `confusion` | candidate-remove | confusion.c | 90 | 0 | 2 | - | yes | yes | - |
| `consciousness` | candidate-merge | consciousness.c | 124 | 0 | 2 | - | yes | - | awareness, self_awareness, attention |
| `consolidation` | keystone | consolidation.c | 93 | 0 | 2 | - | yes | - | - |
| `construct` | candidate-merge | construct.c | 112 | 0 | 2 | - | yes | yes | constructor |
| `constructor` | candidate-merge | constructor.c | 82 | 0 | 2 | - | yes | yes | construct |
| `consts` | candidate-remove | consts.c | 146 | 0 | 2 | - | yes | yes | - |
| `container` | candidate-merge | container.c | 216 | 0 | 2 | - | yes | yes | containers |
| `containers` | candidate-merge | containers.c | 175 | 0 | 2 | - | yes | yes | container |
| `contract` | candidate-merge | contract.c | 103 | 0 | 2 | - | yes | yes | contracts |
| `contracts` | candidate-merge | contracts.c | 131 | 0 | 2 | - | yes | yes | contract |
| `counter` | candidate-remove | counter.c | 79 | 0 | 2 | - | yes | yes | - |
| `counter_factual` | supporting | counter_factual.c | 248 | 5 | 8 | - | yes | yes | - |
| `create` | candidate-merge | create.c | 121 | 0 | 2 | - | yes | yes | - |
| `creativity` | candidate-remove | creativity.c | 177 | 0 | 2 | - | yes | yes | - |
| `danger` | candidate-merge | danger.c | 105 | 0 | 2 | - | yes | - | alert, alertness |
| `date` | supporting | date.c | 191 | 1 | 2 | - | yes | - | - |
| `decrypt` | candidate-merge | decrypt.c | 117 | 0 | 2 | - | yes | yes | encrypt |
| `dependencies` | candidate-merge | dependencies.c | 131 | 0 | 2 | - | yes | yes | dependency |
| `dependency` | candidate-merge | dependency.c | 111 | 0 | 2 | - | yes | yes | dependencies |
| `dispatch` | candidate-remove | dispatch.c | 132 | 0 | 2 | - | yes | yes | - |
| `drive` | candidate-remove | drive.c | 162 | 0 | 3 | - | yes | yes | - |
| `emotion` | candidate-merge | emotion.c | 138 | 1 | 2 | - | yes | - | feelings, heart, gut, intuition, soul |
| `encrypt` | candidate-merge | encrypt.c | 96 | 0 | 2 | - | yes | yes | decrypt |
| `enum` | candidate-merge | enum.c | 115 | 0 | 2 | - | yes | yes | - |
| `episodic_memory` | keystone | episodic_memory.c | 205 | 5 | 9 | yes | yes | - | memory, semantic_memory, working_memory |
| `error` | candidate-merge | error.c | 108 | 0 | 2 | - | yes | yes | errors |
| `errors` | candidate-merge | errors.c | 115 | 0 | 2 | - | yes | - | error |
| `ethics` | keystone | ethics.c | 111 | 0 | 2 | - | yes | - | - |
| `evaluator` | keystone | evaluator.c | 135 | 0 | 2 | yes | yes | yes | - |
| `event_bus` | keystone | event_bus.c | 128 | 3 | 11 | yes | yes | - | - |
| `evolve` | supporting | evolve.c | 316 | 0 | 2 | - | yes | yes | - |
| `experiments` | candidate-remove | experiments.c | 199 | 0 | 3 | - | yes | yes | - |
| `faith` | candidate-remove | faith.c | 213 | 0 | 2 | - | yes | - | - |
| `feature_flag` | candidate-remove | feature_flag.c | 92 | 0 | 2 | - | yes | yes | - |
| `feature_flags` | candidate-remove | feature_flags.c | 110 | 0 | 2 | - | yes | yes | - |
| `feelings` | candidate-merge | feelings.c | 130 | 0 | 2 | - | yes | - | emotion, heart, gut, intuition, soul |
| `field` | candidate-remove | field.c | 101 | 0 | 2 | - | yes | yes | - |
| `fields` | candidate-remove | fields.c | 123 | 0 | 2 | - | yes | yes | - |
| `flex_array` | candidate-remove | flex_array.c | 92 | 0 | 2 | - | yes | yes | - |
| `format` | candidate-remove | format.c | 109 | 0 | 2 | - | yes | yes | - |
| `function` | candidate-merge | function.c | 108 | 0 | 2 | - | yes | yes | functions |
| `functions` | candidate-merge | functions.c | 130 | 0 | 2 | - | yes | yes | function |
| `goal` | keystone | goal.c | 210 | 1 | 3 | - | yes | - | - |
| `gut` | candidate-merge | gut.c | 107 | 0 | 2 | - | yes | - | emotion, feelings, heart, intuition, soul |
| `header_file` | candidate-remove | header_file.c | 94 | 0 | 2 | - | yes | yes | - |
| `header_files` | candidate-remove | header_files.c | 114 | 0 | 2 | - | yes | yes | - |
| `health` | candidate-remove | health.c | 122 | 0 | 2 | - | yes | - | - |
| `health_check` | candidate-remove | health_check.c | 90 | 0 | 2 | - | yes | - | - |
| `health_checks` | candidate-remove | health_checks.c | 130 | 0 | 2 | - | yes | - | - |
| `hearing` | keystone | hearing.c | 75 | 0 | 3 | yes | yes | - | - |
| `heart` | candidate-merge | heart.c | 142 | 0 | 2 | - | yes | - | emotion, feelings, gut, intuition, soul |
| `history` | candidate-remove | history.c | 141 | 0 | 2 | - | yes | - | - |
| `http` | candidate-remove | http.c | 86 | 0 | 3 | - | yes | - | - |
| `https` | candidate-remove | https.c | 112 | 0 | 3 | - | yes | - | - |
| `i2p` | candidate-remove | i2p.c | 112 | 0 | 3 | - | yes | yes | - |
| `id` | supporting | id.c | 92 | 1 | 2 | - | yes | - | - |
| `identification` | supporting | identification.c | 109 | 1 | 2 | - | yes | - | - |
| `identifications` | candidate-remove | identifications.c | 143 | 0 | 2 | - | yes | - | - |
| `identity` | keystone | identity.c | 120 | 2 | 2 | - | yes | yes | - |
| `ids` | candidate-remove | ids.c | 108 | 0 | 2 | - | yes | - | - |
| `improve` | candidate-remove | improve.c | 77 | 0 | 2 | - | yes | yes | - |
| `include` | candidate-remove | include.c | 93 | 0 | 2 | - | yes | yes | - |
| `includes` | candidate-remove | includes.c | 108 | 0 | 2 | - | yes | yes | - |
| `int` | candidate-remove | int.c | 129 | 0 | 2 | - | yes | yes | - |
| `integer` | candidate-remove | integer.c | 151 | 0 | 3 | - | yes | yes | - |
| `internet` | candidate-remove | internet.c | 87 | 0 | 3 | - | yes | - | - |
| `intuition` | candidate-merge | intuition.c | 106 | 0 | 2 | - | yes | - | emotion, feelings, heart, gut, soul |
| `invariant` | candidate-remove | invariant.c | 96 | 0 | 2 | - | yes | yes | - |
| `invariants` | candidate-remove | invariants.c | 120 | 0 | 2 | - | yes | yes | - |
| `io` | keystone | io.c | 104 | 2 | 5 | yes | yes | - | - |
| `ip` | supporting | ip.c | 152 | 2 | 2 | - | yes | - | - |
| `ipc` | candidate-remove | ipc.c | 180 | 0 | 3 | - | yes | - | - |
| `ipv4` | candidate-remove | ipv4.c | 133 | 0 | 3 | - | yes | - | - |
| `ipv6` | candidate-remove | ipv6.c | 169 | 0 | 3 | - | yes | - | - |
| `jump` | candidate-merge | jump.c | 82 | 0 | 2 | - | yes | yes | branch |
| `knowledge` | keystone | knowledge.c | 659 | 6 | 4 | - | yes | - | knowledge_graph |
| `knowledge_graph` | keystone | knowledge_graph.c | 1099 | 1 | 2 | - | yes | - | knowledge |
| `language` | keystone | language.c | 303 | 3 | 5 | - | yes | - | - |
| `learn` | candidate-merge | learn.c | 91 | 0 | 0 | - | yes | - | learning |
| `learning` | keystone | learning.c | 516 | 4 | 10 | - | yes | - | learn |
| `link` | supporting | link.c | 112 | 1 | 2 | - | yes | yes | - |
| `links` | candidate-remove | links.c | 170 | 0 | 2 | - | yes | yes | - |
| `localization` | supporting | localization.c | 517 | 0 | 2 | - | yes | - | - |
| `log` | candidate-remove | log.c | 118 | 0 | 3 | - | yes | - | - |
| `logging` | candidate-remove | logging.c | 100 | 0 | 3 | - | yes | - | - |
| `logic` | candidate-remove | logic.c | 187 | 0 | 2 | - | yes | yes | - |
| `logs` | candidate-remove | logs.c | 120 | 0 | 3 | - | yes | - | - |
| `macro` | supporting | macro.c | 118 | 1 | 2 | - | yes | yes | - |
| `macro_definition` | candidate-remove | macro_definition.c | 106 | 0 | 2 | - | yes | yes | - |
| `macro_definitions` | candidate-remove | macro_definitions.c | 117 | 0 | 2 | - | yes | yes | - |
| `macros` | candidate-remove | macros.c | 148 | 0 | 2 | - | yes | yes | - |
| `make` | candidate-remove | make.c | 119 | 0 | 3 | - | yes | yes | - |
| `memory` | keystone | memory.c | 448 | 3 | 12 | - | yes | - | semantic_memory, episodic_memory, working_memory |
| `memset` | candidate-remove | memset.c | 73 | 0 | 2 | - | yes | yes | - |
| `messaging` | candidate-remove | messaging.c | 106 | 0 | 2 | - | yes | - | - |
| `messenger` | candidate-remove | messenger.c | 125 | 0 | 2 | - | yes | - | - |
| `metacognition` | keystone | metacognition.c | 204 | 2 | 7 | - | yes | yes | - |
| `metaprogramming` | candidate-remove | metaprogramming.c | 232 | 0 | 1 | - | yes | yes | - |
| `metric` | candidate-remove | metric.c | 85 | 0 | 2 | - | yes | - | - |
| `metrics` | candidate-remove | metrics.c | 107 | 0 | 3 | - | yes | - | - |
| `migration` | supporting | migration.c | 447 | 2 | 3 | - | yes | yes | - |
| `module_manifest` | candidate-remove | module_manifest.c | 124 | 0 | 3 | - | yes | yes | - |
| `modules` | keystone | modules.c | 235 | 0 | 2 | - | yes | yes | - |
| `morals` | keystone | morals.c | 90 | 0 | 2 | - | yes | - | - |
| `motor` | keystone | motor.c | 92 | 0 | 3 | yes | yes | - | - |
| `must_check` | candidate-remove | must_check.c | 82 | 0 | 2 | - | yes | yes | - |
| `mutation` | candidate-merge | mutation.c | 153 | 0 | 2 | - | yes | yes | mutations |
| `mutations` | candidate-merge | mutations.c | 205 | 0 | 2 | - | yes | yes | mutation |
| `name` | candidate-remove | name.c | 99 | 0 | 2 | - | yes | - | - |
| `names` | candidate-remove | names.c | 127 | 0 | 2 | - | yes | - | - |
| `namespace` | candidate-remove | namespace.c | 92 | 0 | 2 | - | yes | yes | - |
| `namespaces` | candidate-remove | namespaces.c | 111 | 0 | 2 | - | yes | yes | - |
| `nervous_system` | candidate-remove | nervous_system.c | 178 | 0 | 2 | - | yes | yes | - |
| `network` | candidate-remove | network.c | 74 | 0 | 3 | - | yes | - | - |
| `networks` | candidate-remove | networks.c | 116 | 0 | 3 | - | yes | - | - |
| `neural` | candidate-remove | neural.c | 155 | 0 | 2 | - | yes | yes | - |
| `neuron` | candidate-remove | neuron.c | 117 | 0 | 3 | - | yes | yes | - |
| `noreturn` | candidate-remove | noreturn.c | 112 | 0 | 2 | - | yes | yes | - |
| `notes` | candidate-remove | notes.c | 119 | 0 | 2 | - | yes | - | - |
| `number` | candidate-remove | number.c | 115 | 0 | 2 | - | yes | yes | - |
| `numbers` | candidate-remove | numbers.c | 117 | 0 | 2 | - | yes | - | - |
| `object` | candidate-merge | object.c | 101 | 0 | 2 | - | yes | yes | objects |
| `objects` | candidate-merge | objects.c | 135 | 0 | 2 | - | yes | yes | object |
| `offset` | candidate-remove | offset.c | 96 | 0 | 2 | - | yes | yes | - |
| `organize` | candidate-remove | organize.c | 147 | 0 | 2 | - | yes | yes | - |
| `p2p` | candidate-remove | p2p.c | 94 | 0 | 3 | - | yes | yes | - |
| `pack` | candidate-remove | pack.c | 81 | 0 | 2 | - | yes | yes | - |
| `parameter` | candidate-remove | parameter.c | 97 | 0 | 2 | - | yes | yes | - |
| `parameters` | candidate-remove | parameters.c | 112 | 0 | 2 | - | yes | yes | - |
| `patch` | candidate-remove | patch.c | 118 | 0 | 2 | - | yes | yes | - |
| `patches` | candidate-remove | patches.c | 129 | 0 | 2 | - | yes | yes | - |
| `path_hint` | candidate-remove | path_hint.c | 78 | 0 | 2 | - | yes | yes | - |
| `pipe` | candidate-remove | pipe.c | 107 | 0 | 1 | - | yes | - | - |
| `pipeline` | candidate-merge | pipeline.c | 98 | 0 | 2 | - | yes | - | pipelines |
| `pipelines` | candidate-merge | pipelines.c | 138 | 0 | 2 | - | yes | - | pipeline |
| `pipes` | supporting | pipes.c | 148 | 1 | 2 | - | yes | - | - |
| `ports` | candidate-remove | ports.c | 177 | 0 | 3 | - | yes | - | - |
| `programming` | supporting | programming.c | 259 | 0 | 2 | - | yes | yes | - |
| `propagation` | candidate-remove | propagation.c | 75 | 0 | 2 | - | yes | yes | - |
| `reactor` | keystone | reactor.c | 208 | 2 | 6 | - | yes | yes | - |
| `read` | candidate-remove | read.c | 151 | 0 | 3 | - | yes | yes | - |
| `reasoning` | keystone | reasoning.c | 626 | 1 | 6 | - | yes | - | - |
| `recall` | candidate-remove | recall.c | 79 | 0 | 2 | - | yes | - | - |
| `receive` | candidate-remove | receive.c | 162 | 0 | 2 | - | yes | yes | - |
| `registry` | supporting | registry.c | 131 | 1 | 2 | - | yes | yes | - |
| `reproduction` | candidate-remove | reproduction.c | 75 | 0 | 2 | - | yes | yes | - |
| `resource_budget` | candidate-remove | resource_budget.c | 174 | 0 | 2 | - | yes | yes | - |
| `restrict` | candidate-remove | restrict.c | 158 | 0 | 2 | - | yes | yes | - |
| `restriction` | candidate-remove | restriction.c | 112 | 0 | 2 | - | yes | yes | - |
| `restrictions` | candidate-remove | restrictions.c | 120 | 0 | 2 | - | yes | - | - |
| `return_value` | candidate-remove | return_value.c | 103 | 0 | 2 | - | yes | yes | - |
| `return_values` | candidate-remove | return_values.c | 117 | 0 | 2 | - | yes | yes | - |
| `review` | candidate-remove | review.c | 101 | 0 | 2 | - | yes | yes | - |
| `reviews` | candidate-remove | reviews.c | 126 | 0 | 2 | - | yes | yes | - |
| `router` | keystone | router.c | 183 | 1 | 6 | - | yes | yes | - |
| `run` | candidate-merge | run.c | 132 | 0 | 3 | - | yes | yes | running |
| `running` | candidate-merge | running.c | 88 | 0 | 2 | - | yes | yes | run |
| `safety` | keystone | safety.c | 132 | 1 | 3 | - | yes | - | - |
| `scan` | candidate-remove | scan.c | 130 | 0 | 2 | - | yes | yes | - |
| `scanning` | candidate-remove | scanning.c | 123 | 0 | 2 | - | yes | yes | - |
| `scheduler` | keystone | scheduler.c | 217 | 0 | 3 | - | yes | yes | - |
| `scope` | candidate-remove | scope.c | 82 | 0 | 2 | - | yes | yes | - |
| `self` | candidate-remove | self.c | 163 | 0 | 2 | - | yes | yes | - |
| `self_awareness` | candidate-merge | self_awareness.c | 95 | 0 | 2 | - | yes | - | awareness, consciousness, attention |
| `self_improvement_proposal` | supporting | self_improvement.c | 255 | 0 | 3 | - | - | yes | - |
| `self_preservation` | candidate-remove | self_preservation.c | 213 | 0 | 2 | - | yes | yes | - |
| `semantic_memory` | keystone | semantic_memory.c | 230 | 0 | 3 | - | yes | - | memory, episodic_memory, working_memory |
| `send` | candidate-remove | send.c | 76 | 0 | 2 | - | yes | yes | - |
| `sense` | supporting | sense.c | 56 | 1 | 2 | - | yes | - | - |
| `sensors` | keystone | sensors.c | 345 | 0 | 4 | yes | yes | - | - |
| `server` | candidate-remove | server.c | 115 | 0 | 3 | - | yes | yes | - |
| `shell` | candidate-remove | shell.c | 166 | 0 | 2 | - | yes | yes | - |
| `snapshot` | candidate-merge | snapshot.c | 83 | 0 | 3 | - | yes | - | snapshots |
| `snapshots` | candidate-merge | snapshots.c | 92 | 0 | 2 | - | yes | - | snapshot |
| `socket` | supporting | socket.c | 130 | 1 | 3 | - | yes | yes | - |
| `sockets` | candidate-remove | sockets.c | 91 | 0 | 2 | - | yes | - | - |
| `soul` | candidate-merge | soul.c | 66 | 0 | 2 | - | yes | - | emotion, feelings, heart, gut, intuition |
| `source_file` | candidate-remove | source_file.c | 97 | 0 | 2 | - | yes | yes | - |
| `source_files` | candidate-remove | source_files.c | 109 | 0 | 2 | - | yes | yes | - |
| `spatial` | supporting | spatial.c | 97 | 1 | 2 | - | yes | - | - |
| `spawn` | candidate-remove | spawn.c | 101 | 0 | 2 | - | yes | yes | - |
| `speech` | supporting | speech.c | 62 | 1 | 6 | - | yes | - | - |
| `spine` | candidate-remove | spine.c | 203 | 0 | 2 | - | yes | yes | - |
| `stand` | candidate-merge | stand.c | 76 | 0 | 2 | - | yes | yes | - |
| `stream` | candidate-remove | stream.c | 231 | 0 | 2 | - | yes | yes | - |
| `struct` | candidate-remove | struct.c | 94 | 0 | 2 | - | yes | yes | - |
| `structs` | candidate-remove | structs.c | 127 | 0 | 2 | - | yes | yes | - |
| `switch` | candidate-remove | switch.c | 143 | 0 | 2 | - | yes | yes | - |
| `symbol` | candidate-merge | symbol.c | 107 | 0 | 2 | - | yes | yes | symbols |
| `symbols` | candidate-merge | symbols.c | 130 | 0 | 2 | - | yes | yes | symbol |
| `synapse` | candidate-remove | synapse.c | 118 | 0 | 3 | - | yes | yes | - |
| `tcp` | candidate-remove | tcp.c | 152 | 0 | 3 | - | yes | - | - |
| `telemetry` | candidate-remove | telemetry.c | 101 | 0 | 3 | - | yes | - | - |
| `terminal` | candidate-remove | terminal.c | 143 | 0 | 2 | - | yes | yes | - |
| `test` | supporting | test.c | 196 | 3 | 4 | - | yes | yes | tests |
| `tests` | keystone | tests.c | 182 | 1 | 2 | - | yes | yes | test |
| `theory_of_mind` | supporting | theory_of_mind.c | 270 | 1 | 2 | - | yes | yes | - |
| `time` | candidate-merge | time_module.c | 81 | 0 | 2 | - | yes | - | clock, timer, calendar |
| `timer` | keystone | timer.c | 185 | 1 | 5 | yes | yes | - | time, clock, calendar |
| `token` | candidate-merge | token.c | 103 | 0 | 2 | - | yes | yes | tokens |
| `token_paste` | candidate-remove | token_paste.c | 93 | 0 | 2 | - | yes | yes | - |
| `tokens` | candidate-merge | tokens.c | 128 | 0 | 2 | - | yes | yes | token |
| `track` | candidate-remove | track.c | 134 | 0 | 2 | - | yes | yes | - |
| `tracking` | candidate-remove | tracking.c | 175 | 0 | 2 | - | yes | yes | - |
| `translate` | candidate-remove | translate.c | 240 | 0 | 2 | - | yes | - | - |
| `translation_unit` | candidate-remove | translation_unit.c | 100 | 0 | 2 | - | yes | yes | - |
| `translation_units` | candidate-remove | translation_units.c | 119 | 0 | 2 | - | yes | yes | - |
| `tui` | candidate-remove | tui.c | 144 | 0 | 2 | - | yes | yes | - |
| `type` | candidate-merge | type.c | 102 | 0 | 2 | - | yes | yes | types |
| `types` | candidate-merge | types.c | 112 | 0 | 2 | - | yes | yes | type |
| `unused` | candidate-remove | unused.c | 90 | 0 | 2 | - | yes | yes | - |
| `value` | candidate-merge | value.c | 100 | 0 | 2 | - | yes | yes | values |
| `values` | candidate-merge | values.c | 71 | 0 | 3 | - | yes | yes | value |
| `variable` | candidate-merge | variable.c | 103 | 0 | 2 | - | yes | yes | variables |
| `variables` | candidate-merge | variables.c | 132 | 0 | 2 | - | yes | yes | variable |
| `vision` | keystone | vision.c | 77 | 0 | 3 | yes | yes | - | - |
| `vitals` | candidate-remove | vitals.c | 92 | 0 | 3 | - | yes | yes | - |
| `vocabulary` | supporting | vocabulary.c | 295 | 0 | 2 | - | yes | - | - |
| `void` | candidate-remove | void.c | 168 | 0 | 2 | - | yes | yes | - |
| `void_pointer` | candidate-remove | void_pointer.c | 92 | 0 | 2 | - | yes | yes | - |
| `walk` | candidate-merge | walk.c | 83 | 0 | 2 | - | yes | yes | walking |
| `walking` | candidate-merge | walking.c | 77 | 0 | 2 | - | yes | yes | walk |
| `warning` | candidate-remove | warning.c | 115 | 0 | 2 | - | yes | - | - |
| `warnings` | candidate-remove | warnings.c | 132 | 0 | 2 | - | yes | - | - |
| `weak` | candidate-remove | weak.c | 100 | 0 | 2 | - | yes | yes | - |
| `working_memory` | keystone | working_memory.c | 257 | 5 | 8 | yes | yes | - | memory, semantic_memory, episodic_memory |
| `world_model` | candidate-remove | world_model.c | 151 | 0 | 2 | - | yes | yes | - |
| `write` | candidate-remove | write.c | 153 | 0 | 6 | - | yes | yes | - |
| `x` | candidate-merge | x.c | 70 | 0 | 2 | - | yes | yes | x_y, x_y_z, x_y_z_t, x_macro, x_macros |
| `x_macro` | candidate-merge | x_macro.c | 138 | 0 | 2 | - | yes | yes | x, x_y, x_y_z, x_y_z_t, x_macros |
| `x_macros` | keystone | x_macros.c | 79 | 0 | 2 | - | yes | yes | x, x_y, x_y_z, x_y_z_t, x_macro |
| `x_y` | candidate-merge | x_y.c | 77 | 0 | 2 | - | yes | yes | x, x_y_z, x_y_z_t, x_macro, x_macros |
| `x_y_z` | candidate-merge | x_y_z.c | 81 | 0 | 2 | - | yes | yes | x, x_y, x_y_z_t, x_macro, x_macros |
| `x_y_z_t` | candidate-merge | x_y_z_t.c | 75 | 0 | 2 | - | yes | yes | x, x_y, x_y_z, x_macro, x_macros |
