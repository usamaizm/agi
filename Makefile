CC ?= cc
# -Wshadow/-Wconversion/-Wformat=2 gated 2026-12-29 after the tree
# measured clean (334 warnings fixed across 22 files). Overriding
# CFLAGS (e.g. the sanitizer CI job) opts out of the extra checks.
CFLAGS ?= -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wformat=2 -Werror -O2
CPPFLAGS ?= -I.
LDLIBS ?= -lm -pthread

TARGET := agi
include build_support/sources.mk
SOURCES := $(AGI_SOURCES)
OBJECT_DIR := build/obj
OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(SOURCES))
DEPFILES := $(OBJECTS:.o=.d)
TEST_BINS := tests/test_runtime tests/test_kernel tests/test_memory tests/test_model_provider tests/test_ltm_truncated tests/test_resource tests/test_clock_timer tests/test_neuron_synapse tests/test_calibration tests/test_accumulators tests/test_codegen tests/test_reactor tests/test_router tests/test_metacognition tests/test_sensors tests/test_message_path tests/test_checked_alloc tests/test_secure_io tests/test_drive tests/test_scheduler tests/test_unavailable_integrations tests/test_truthful_diagnostics tests/test_diagnostics tests/test_research_modules tests/test_runtime_services tests/test_evidence_decision tests/test_resilience_primitives tests/test_final_foundations tests/test_action_gateway_denials tests/test_integer tests/test_episodic_recall tests/test_bus_fabric tests/test_attention tests/test_app_cli tests/test_reasoning tests/test_safety tests/test_state_manager tests/test_cognition_persistence tests/test_cognition_observation tests/test_harness tests/test_values tests/test_simulation_guards tests/test_interconnect tests/test_ucie_simulator tests/test_ucie_software_fabric tests/test_shared_memory tests/test_shared_memory_os tests/test_knowledge_assertions tests/test_knowledge_graph tests/test_knowledge_retrieval tests/test_reasoning_query tests/test_knowledge_persistence tests/test_semantic_web tests/test_inference tests/test_semantic_memory_cache tests/test_semantic_negation tests/test_learning_control tests/test_planning_lifecycle tests/test_planning_executor tests/test_plan_persistence tests/test_goal_lifecycle tests/test_goal_view tests/test_goal_record tests/test_learning_baseline tests/test_learning_loop tests/test_learning_store tests/test_migration tests/test_knowledge_merge tests/test_ethernet_udp tests/test_teach_query_e2e tests/test_recursive_self_improvement tests/test_learning_rollback tests/test_snapshot_digest tests/test_agency_gateway tests/test_experiments_rollback tests/test_auto_rollback tests/test_learning_consolidation tests/test_periphery_handlers tests/test_memory_handlers tests/test_affect_handlers tests/test_values_handlers tests/test_mind_handlers tests/test_body_handlers tests/test_language_handlers tests/test_observability_handlers tests/test_identity_handlers tests/test_diagnostics_handlers tests/test_ipc_handlers tests/test_time_handlers tests/test_network_handlers tests/test_transport_handlers tests/test_alerting_handlers tests/test_numeric_handlers tests/test_files_handlers tests/test_source_handlers tests/test_translation_handlers tests/test_function_handlers tests/test_variable_handlers tests/test_type_handlers tests/test_contract_handlers tests/test_change_handlers tests/test_build_handlers tests/test_lexical_handlers tests/test_layout_handlers tests/test_representation_handlers tests/test_attribute_handlers tests/test_registry_handlers tests/test_action_handlers tests/test_channel_handlers tests/test_primitive_handlers tests/test_xmacro_handlers tests/test_structure_handlers tests/test_growth_handlers tests/test_model_handlers tests/test_metacode_handlers tests/test_substrate_handlers tests/test_interface_handlers tests/test_evolution_handlers tests/test_integrity_handlers tests/test_kernel_handlers tests/test_knowledge_handlers tests/test_node_bus tests/test_platonic tests/test_rsi_loop tests/test_rsi_exec tests/test_rsi_selfmod tests/test_knowledge_base tests/test_module_alias tests/test_spatial_map tests/test_assembly tests/test_production_callers tests/test_os_sandbox tests/test_persistence_durability tests/test_dynload tests/test_memory_consolidation tests/test_safe_strcpy tests/test_strcpy_tranche2 tests/test_strcpy_tranche3 tests/test_strcpy_tranche10 tests/test_strcat_sprintf tests/test_device_embodiment tests/test_homeostasis_watchdog tests/test_environment_tool_use tests/test_resource_modules tests/test_active_learning tests/test_perception_fusion_action_selection tests/test_reactor_bus_dispatch tests/test_emergence_rsi tests/test_emergence_caller tests/test_emergence_population tests/test_rsi_closed_loop tests/test_rsi_cycle_cli tests/test_rsi_build tests/test_mind_command_handlers tests/test_causal_discovery tests/test_ttc tests/test_formal_invariants tests/test_continual_eval tests/test_population_archive tests/test_agent_card tests/test_latent_predictor tests/test_chain_search tests/test_spike_population tests/test_spec_check tests/test_substrate_callers tests/test_server_transport_callers tests/test_module_command tests/test_reply_correlation tests/test_body_memory_handlers tests/test_agency_handlers tests/test_supporting_handlers tests/test_supporting7_handlers tests/test_attention_language_handlers tests/test_identity_time_handlers tests/test_eval_corpus tests/test_eval_evolution tests/test_external_agent tests/test_cognition_focus tests/test_plan_tree tests/test_language_grounding tests/test_math_bedrock tests/test_symmetry_fractal tests/test_empathy_response tests/test_observability tests/test_parallel tests/test_collaboration tests/test_lane_ledger tests/test_desktop_adapter tests/test_eval_cases tests/test_eval_real_cases tests/test_eval_wire tests/test_eval_runner tests/test_eval_answer tests/test_hardware_target tests/test_emergence_probe tests/test_bench_harness tests/test_action_selection_gates tests/test_sensor_grounding tests/test_eval_planning_language_cases tests/test_homeostasis_watchdog_feeding tests/test_active_experiment tests/test_semantic_tx_conclusion tests/test_semantic_tx_observation tests/test_emergence_yield tests/test_device_backend_video tests/test_semantic_tx_recall
TEST_SMOKE_BIN := tests/test_smoke
COGNITION_GATEWAY_SOURCES := action_gateway.c permission_manager.c sandbox.c approval_manager.c circuit_breaker.c rate_limiter.c trace_context.c idempotency_store.c durable_journal.c
PERIPHERY_SOURCES := vision.c hearing.c speech.c motor.c spatial.c io.c device_probe.c device_backend_video.c embodiment_interface.c
PERIPHERY_HEADERS := vision.h hearing.h speech.h motor.h spatial.h io.h device_probe.h device_backend_video.h embodiment_interface.h
# Dummy-handler tranche 2 memory cluster. memory.c is already linked
# explicitly by every harness rule, so it is not repeated here.
# consolidation.c pulls knowledge/ai, which pull language and its
# semantic/model-provider dependencies; they ride along explicitly.
MEMORY_CLUSTER_SOURCES := recall.c consolidation.c semantic_memory.c snapshot.c snapshots.c knowledge.c ai.c language.c semantic.c semantics.c model_provider.c
MEMORY_CLUSTER_HEADERS := recall.h consolidation.h semantic_memory.h snapshot.h snapshots.h knowledge.h ai.h language.h semantic.h semantics.h model_provider.h
# Dummy-handler tranche 3 affect cluster. emotion/heart/soul pull
# identity, which pulls knowledge/ai (already carried by
# MEMORY_CLUSTER_SOURCES in every harness rule).
AFFECT_CLUSTER_SOURCES := emotion.c feelings.c gut.c heart.c intuition.c soul.c identity.c
AFFECT_CLUSTER_HEADERS := emotion.h feelings.h gut.h heart.h intuition.h soul.h identity.h
# Dummy-handler tranche 4 values cluster. safety.c needs cognition
# types only (already in every harness rule); faith.c needs
# agi_context from context.c (also already carried).
VALUES_CLUSTER_SOURCES := morals.c ethics.c faith.c safety.c restrictions.c danger.c
VALUES_CLUSTER_HEADERS := morals.h ethics.h faith.h safety.h restrictions.h danger.h
# Dummy-handler tranche 5 mind cluster. attention.c/reasoning.c are
# already linked explicitly by every harness rule, so they are not
# repeated here; brain.c needs ai/knowledge types (already carried
# by MEMORY_CLUSTER_SOURCES in every harness rule).
MIND_CLUSTER_SOURCES := awareness.c consciousness.c self_awareness.c brain.c
MIND_CLUSTER_HEADERS := awareness.h consciousness.h self_awareness.h brain.h
# Dummy-handler tranche 6 body cluster. sense.c is already linked
# explicitly by every harness rule, so it is not repeated here
# (memory-cluster precedent); sense.h rides in the headers list.
BODY_CLUSTER_SOURCES := walk.c walking.c stand.c running.c vitals.c
BODY_CLUSTER_HEADERS := sense.h walk.h walking.h stand.h running.h vitals.h
# Dummy-handler tranche 7 language cluster. language.c is already
# carried by MEMORY_CLUSTER_SOURCES in every harness rule, so it is
# not repeated here (memory-cluster precedent); language.h rides in
# the headers list.
LANGUAGE_CLUSTER_SOURCES := vocabulary.c localization.c translate.c messaging.c messenger.c
LANGUAGE_CLUSTER_HEADERS := language.h vocabulary.h localization.h translate.h messaging.h messenger.h
# Dummy-handler tranche 8 observability cluster. health.c no
# longer pulls context/time; no cluster source is carried by an
# earlier cluster variable.
OBSERVABILITY_CLUSTER_SOURCES := telemetry.c health.c health_check.c health_checks.c metric.c metrics.c
OBSERVABILITY_CLUSTER_HEADERS := telemetry.h health.h health_check.h health_checks.h metric.h metrics.h
# Dummy-handler tranche 9 identity cluster. identifications.c
# calls id_next, so id.c rides in the same variable; no cluster
# source is carried by an earlier cluster variable.
IDENTITY_CLUSTER_SOURCES := id.c ids.c identification.c identifications.c name.c names.c
IDENTITY_CLUSTER_HEADERS := id.h ids.h identification.h identifications.h name.h names.h
# Dummy-handler tranche 10 diagnostics cluster. logging.c is already
# carried explicitly by every harness rule, so it is not repeated
# here (body/language precedent); logging.h rides in the headers
# list. The diagnostics handler test links logging.c explicitly.
DIAGNOSTICS_CLUSTER_SOURCES := log.c logs.c audit.c warnings.c complaints.c
DIAGNOSTICS_CLUSTER_HEADERS := log.h logging.h logs.h audit.h warnings.h complaints.h
# Dummy-handler tranche 11 ipc cluster. No cluster source is
# carried by an earlier cluster variable; the new handler test
# links the cluster sources directly.
IPC_CLUSTER_SOURCES := ipc.c ports.c pipe.c pipes.c pipeline.c pipelines.c
IPC_CLUSTER_HEADERS := ipc.h ports.h pipe.h pipes.h pipeline.h pipelines.h
# Dummy-handler tranche 12 time cluster. clock.c and timer.c are
# already carried explicitly by every harness rule, so they are not
# repeated here (diagnostics/logging precedent); clock.h/timer.h
# ride in the headers list. The time handler test links clock.c
# and timer.c explicitly.
TIME_CLUSTER_SOURCES := time_module.c calendar.c date.c history.c
TIME_CLUSTER_HEADERS := time_module.h calendar.h date.h history.h clock.h timer.h
# Dummy-handler tranche 13 network cluster. internet.c includes
# http.h only (no http.c symbols); the new handler test links the
# cluster sources directly.
NETWORK_CLUSTER_SOURCES := network.c networks.c internet.c ip.c ipv4.c ipv6.c
NETWORK_CLUSTER_HEADERS := network.h networks.h internet.h ip.h ipv4.h ipv6.h http.h
# Dummy-handler tranche 14 transport cluster. http.h is already
# carried by NETWORK_CLUSTER_HEADERS; it rides here too so the
# transport handler test is self-contained.
TRANSPORT_CLUSTER_SOURCES := http.c https.c tcp.c socket.c sockets.c server.c
TRANSPORT_CLUSTER_HEADERS := http.h https.h tcp.h socket.h sockets.h server.h
# Dummy-handler tranche 15 alerting cluster.
ALERTING_CLUSTER_SOURCES := alert.c alertness.c warning.c error.c errors.c restriction.c
ALERTING_CLUSTER_HEADERS := alert.h alertness.h warning.h error.h errors.h restriction.h
NUMERIC_CLUSTER_SOURCES := counter.c clamp.c int.c integer.c number.c numbers.c
NUMERIC_CLUSTER_HEADERS := counter.h clamp.h int.h integer.h number.h numbers.h
# Dummy-handler tranche 17 files cluster.
FILES_CLUSTER_SOURCES := read.c write.c notes.c backup.c encrypt.c decrypt.c
FILES_CLUSTER_HEADERS := read.h write.h notes.h backup.h encrypt.h decrypt.h
# Dummy-handler tranche 18 source cluster.
SOURCE_CLUSTER_SOURCES := source_file.c source_files.c header_file.c header_files.c include.c includes.c
SOURCE_CLUSTER_HEADERS := source_file.h source_files.h header_file.h header_files.h include.h includes.h
TRANSLATION_CLUSTER_SOURCES := macro_definition.c macro_definitions.c translation_unit.c translation_units.c namespace.c namespaces.c
TRANSLATION_CLUSTER_HEADERS := macro_definition.h macro_definitions.h translation_unit.h translation_units.h namespace.h namespaces.h
# Dummy-handler tranche 20 function cluster.
FUNCTION_CLUSTER_SOURCES := function.c functions.c parameter.c parameters.c return_value.c return_values.c
FUNCTION_CLUSTER_HEADERS := function.h functions.h parameter.h parameters.h return_value.h return_values.h
VARIABLE_CLUSTER_SOURCES := variable.c variables.c object.c objects.c struct.c structs.c
VARIABLE_CLUSTER_HEADERS := variable.h variables.h object.h objects.h struct.h structs.h
# Dummy-handler tranche 22 type cluster.
TYPE_CLUSTER_SOURCES := symbol.c symbols.c type.c types.c field.c fields.c
TYPE_CLUSTER_HEADERS := symbol.h symbols.h type.h types.h field.h fields.h
CONTRACT_CLUSTER_SOURCES := dependency.c dependencies.c invariant.c invariants.c contract.c contracts.c
CONTRACT_CLUSTER_HEADERS := dependency.h dependencies.h invariant.h invariants.h contract.h contracts.h
# Dummy-handler tranche 24 change cluster.
CHANGE_CLUSTER_SOURCES := patch.c patches.c review.c reviews.c track.c tracking.c
CHANGE_CLUSTER_HEADERS := patch.h patches.h review.h reviews.h track.h tracking.h
BUILD_CLUSTER_SOURCES := macro.c macros.c compile.c compiler.c compiling.c dispatch.c
BUILD_CLUSTER_HEADERS := macro.h macros.h compile.h compiler.h compiling.h dispatch.h
# Dummy-handler tranche 26 lexical cluster.
LEXICAL_CLUSTER_SOURCES := token.c tokens.c scan.c scanning.c enum.c switch.c
LEXICAL_CLUSTER_HEADERS := token.h tokens.h scan.h scanning.h enum.h switch.h
# Dummy-handler tranche 27 layout cluster.
LAYOUT_CLUSTER_SOURCES := branch.c noreturn.c alignment.c pack.c offset.c scope.c
LAYOUT_CLUSTER_HEADERS := branch.h noreturn.h alignment.h pack.h offset.h scope.h
# Dummy-handler tranche 28 representation cluster.
REPRESENTATION_CLUSTER_SOURCES := value.c values.c bitfield.c complex_numbers.c flex_array.c void_pointer.c
REPRESENTATION_CLUSTER_HEADERS := value.h values.h bitfield.h complex_numbers.h flex_array.h void_pointer.h
# Dummy-handler tranche 29 attribute cluster.
ATTRIBUTE_CLUSTER_SOURCES := unused.c must_check.c format.c weak.c path_hint.c case_range.c
ATTRIBUTE_CLUSTER_HEADERS := unused.h must_check.h format.h weak.h path_hint.h case_range.h
# Dummy-handler tranche 30 registry cluster.
REGISTRY_CLUSTER_SOURCES := module_manifest.c feature_flag.c feature_flags.c registry.c capabilities.c config.c
REGISTRY_CLUSTER_HEADERS := module_manifest.h feature_flag.h feature_flags.h registry.h capabilities.h config.h
# Dummy-handler tranche 31 action cluster.
ACTION_CLUSTER_SOURCES := create.c make.c cleanup.c organize.c run.c construct.c
ACTION_CLUSTER_HEADERS := create.h make.h cleanup.h organize.h run.h construct.h
CHANNEL_CLUSTER_SOURCES := send.c receive.c stream.c i2p.c p2p.c api.c
CHANNEL_CLUSTER_HEADERS := send.h receive.h stream.h i2p.h p2p.h api.h
# Dummy-handler tranche 33 primitive cluster.
PRIMITIVE_CLUSTER_SOURCES := memset.c consts.c link.c links.c compound.c compounds.c
PRIMITIVE_CLUSTER_HEADERS := memset.h consts.h link.h links.h compound.h compounds.h
# Dummy-handler tranche 34 xmacro cluster.
XMACRO_CLUSTER_SOURCES := x.c x_y.c x_y_z.c x_y_z_t.c x_macro.c token_paste.c
XMACRO_CLUSTER_HEADERS := x.h x_y.h x_y_z.h x_y_z_t.h x_macro.h token_paste.h
# Dummy-handler tranche 35 structure cluster.
STRUCTURE_CLUSTER_SOURCES := container.c containers.c constructor.c spine.c jump.c restrict.c
STRUCTURE_CLUSTER_HEADERS := container.h containers.h constructor.h spine.h jump.h restrict.h
# Dummy-handler tranche 36 growth cluster.
GROWTH_CLUSTER_SOURCES := aspirations.c creativity.c improve.c reproduction.c self_preservation.c resource_budget.c resource_governor.c checked_allocation.c
GROWTH_CLUSTER_HEADERS := aspirations.h creativity.h improve.h reproduction.h self_preservation.h resource_budget.h resource_governor.h checked_allocation.h checked_alloc.h
# Dummy-handler tranche 37 model cluster.
MODEL_CLUSTER_SOURCES := self.c logic.c neural.c world_model.c evaluator.c propagation.c
MODEL_CLUSTER_HEADERS := self.h logic.h neural.h world_model.h evaluator.h propagation.h
# Dummy-handler tranche 38 metacode cluster.
METACODE_CLUSTER_SOURCES := metaprogramming.c programming.c evolve.c adapt.c test.c void.c
METACODE_CLUSTER_HEADERS := metaprogramming.h programming.h evolve.h adapt.h test.h void.h
# Dummy-handler tranche 39 substrate cluster. counter_factual.c is
# already linked explicitly by every harness rule, so it is not
# repeated here; the substrate handler test adds it explicitly.
SUBSTRATE_CLUSTER_SOURCES := neuron.c synapse.c nervous_system.c drive.c theory_of_mind.c homeostasis_regulation.c watchdog_monitor.c
SUBSTRATE_CLUSTER_HEADERS := neuron.h synapse.h nervous_system.h drive.h theory_of_mind.h counter_factual.h homeostasis_regulation.h watchdog_monitor.h
# Dummy-handler tranche 40 interface cluster.
INTERFACE_CLUSTER_SOURCES := cli.c command.c shell.c terminal.c tui.c autonomous.c
INTERFACE_CLUSTER_HEADERS := cli.h command.h shell.h terminal.h tui.h autonomous.h
# Dummy-handler tranche 41 evolution cluster. self_improvement.c
# implements self_improvement_proposal.h. ai.c is already linked
# by every harness rule via MEMORY_CLUSTER_SOURCES, so it is not
# repeated here; the evolution handler test adds it explicitly.
# Every other cluster source is self-contained after tick
# cross-reads were removed.
EVOLUTION_CLUSTER_SOURCES := confusion.c mutation.c mutations.c spawn.c self_improvement.c
EVOLUTION_CLUSTER_HEADERS := ai.h confusion.h mutation.h mutations.h spawn.h self_improvement_proposal.h
# Dummy-handler tranche 42 integrity cluster. identity.c is
# already linked by every harness rule via
# AFFECT_CLUSTER_SOURCES and metacognition.c/calibration.c
# explicitly, so they are not repeated here; the integrity
# handler test adds them explicitly. arch.c and
# learning_persistence.c (code_generation/experiments
# dependencies) are added to cumulative rules that lack
# them.
INTEGRITY_CLUSTER_SOURCES := code_generation.c migration.c experiments.c active_learning.c experiment_runner.c
INTEGRITY_CLUSTER_HEADERS := code_generation.h migration.h experiments.h identity.h metacognition.h calibration.h active_learning.h experiment_runner.h
# Dummy-handler tranche 43 kernel cluster. scheduler.c,
# reactor.c, router.c, and accumulators.c are already
# linked explicitly by every cumulative harness rule, so
# they are not repeated here; the kernel handler test
# adds them explicitly. modules.c needs only a weak
# module_registry_register_all fallback (in modules.c)
# when the full registry is not linked; tests.c needs
# cognitive_tests.c, whose dependencies every cumulative
# rule already carries.
KERNEL_CLUSTER_SOURCES := modules.c x_macros.c tests.c cognitive_tests.c
KERNEL_CLUSTER_HEADERS := scheduler.h router.h reactor.h accumulators.h modules.h x_macros_module.h tests.h cognitive_tests.h
# Dummy-handler tranche 44 knowledge cluster (the final
# dummy set). knowledge.c is already linked by every
# cumulative harness rule via MEMORY_CLUSTER_SOURCES and
# knowledge_graph.c/learning.c explicitly, so they are not
# repeated here; the knowledge handler test adds them
# explicitly. learn.c rides here. The knowledge_graph
# handler lives in the kg core (outside KG_CORE_ONLY), so
# core-only cumulative rules link it unchanged.
KNOWLEDGE_CLUSTER_SOURCES := learn.c
KNOWLEDGE_CLUSTER_HEADERS := knowledge.h knowledge_graph.h learning.h learn.h
ENVIRONMENT_CLUSTER_SOURCES := environment_interface.c tool_use.c
ENVIRONMENT_CLUSTER_HEADERS := environment_interface.h tool_use.h
COGNITION_GATEWAY_HEADERS := action_gateway.h permission_manager.h sandbox.h approval_manager.h circuit_breaker.h rate_limiter.h trace_context.h idempotency_store.h durable_journal.h

# Test binaries link the same objects as the agi binary instead of
# recompiling every source per test (6257 TU compiles for 481 unique
# files before this change). Each *_OBJECTS list mirrors its *_SOURCES
# list; test rules name objects as prerequisites and link $(filter %.o,$^).
# Adding a source to a test means adding its object the same way.
# knowledge_graph.c is the one TU whose code changes under
# -DKG_CORE_ONLY (the macro is referenced only by knowledge_graph.c/.h),
# so KG-core tests link a single variant object; every other TU in
# those tests compiles identically with or without the macro.
KG_CORE_OBJECT := build/obj-kgcore/knowledge_graph.o
ACTION_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(ACTION_CLUSTER_SOURCES))
AFFECT_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(AFFECT_CLUSTER_SOURCES))
ALERTING_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(ALERTING_CLUSTER_SOURCES))
ATTRIBUTE_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(ATTRIBUTE_CLUSTER_SOURCES))
BODY_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(BODY_CLUSTER_SOURCES))
BUILD_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(BUILD_CLUSTER_SOURCES))
CHANGE_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(CHANGE_CLUSTER_SOURCES))
CHANNEL_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(CHANNEL_CLUSTER_SOURCES))
COGNITION_GATEWAY_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(COGNITION_GATEWAY_SOURCES))
CONTRACT_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(CONTRACT_CLUSTER_SOURCES))
DIAGNOSTICS_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(DIAGNOSTICS_CLUSTER_SOURCES))
ENVIRONMENT_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(ENVIRONMENT_CLUSTER_SOURCES))
EVOLUTION_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(EVOLUTION_CLUSTER_SOURCES))
FILES_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(FILES_CLUSTER_SOURCES))
FUNCTION_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(FUNCTION_CLUSTER_SOURCES))
GROWTH_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(GROWTH_CLUSTER_SOURCES))
IDENTITY_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(IDENTITY_CLUSTER_SOURCES))
INTEGRITY_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(INTEGRITY_CLUSTER_SOURCES))
INTERFACE_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(INTERFACE_CLUSTER_SOURCES))
IPC_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(IPC_CLUSTER_SOURCES))
KERNEL_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(KERNEL_CLUSTER_SOURCES))
KNOWLEDGE_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(KNOWLEDGE_CLUSTER_SOURCES))
LANGUAGE_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(LANGUAGE_CLUSTER_SOURCES))
LAYOUT_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(LAYOUT_CLUSTER_SOURCES))
LEXICAL_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(LEXICAL_CLUSTER_SOURCES))
MEMORY_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(MEMORY_CLUSTER_SOURCES))
METACODE_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(METACODE_CLUSTER_SOURCES))
MIND_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(MIND_CLUSTER_SOURCES))
MODEL_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(MODEL_CLUSTER_SOURCES))
NETWORK_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(NETWORK_CLUSTER_SOURCES))
NUMERIC_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(NUMERIC_CLUSTER_SOURCES))
OBSERVABILITY_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(OBSERVABILITY_CLUSTER_SOURCES))
PERIPHERY_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(PERIPHERY_SOURCES))
PRIMITIVE_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(PRIMITIVE_CLUSTER_SOURCES))
REGISTRY_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(REGISTRY_CLUSTER_SOURCES))
REPRESENTATION_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(REPRESENTATION_CLUSTER_SOURCES))
SOURCE_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(SOURCE_CLUSTER_SOURCES))
STRUCTURE_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(STRUCTURE_CLUSTER_SOURCES))
SUBSTRATE_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(SUBSTRATE_CLUSTER_SOURCES))
TIME_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(TIME_CLUSTER_SOURCES))
TRANSLATION_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(TRANSLATION_CLUSTER_SOURCES))
TRANSPORT_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(TRANSPORT_CLUSTER_SOURCES))
TYPE_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(TYPE_CLUSTER_SOURCES))
VALUES_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(VALUES_CLUSTER_SOURCES))
VARIABLE_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(VARIABLE_CLUSTER_SOURCES))
XMACRO_CLUSTER_OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(XMACRO_CLUSTER_SOURCES))

.PHONY: all test test-pqc clean clean-state bench check-source-manifest check-self-containment check-handler-contracts check-test-bins check-no-strcpy check-no-unbounded-string check-format-hygiene check-docs-freshness
all: check-source-manifest check-self-containment check-handler-contracts check-no-strcpy check-no-unbounded-string check-format-hygiene $(TARGET)

# Compile each translation unit once and retain compiler-generated header
# dependencies. Unchanged modules are not recompiled on subsequent builds.
$(TARGET): $(OBJECTS) build_support/sources.mk build_support/sources.txt
	$(CC) $(LDFLAGS) $(CFLAGS) $(OBJECTS) -o $@ $(LDLIBS)

$(OBJECT_DIR)/%.o: %.c Makefile
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -MF $(@:.o=.d) -c $< -o $@

$(KG_CORE_OBJECT): knowledge_graph.c knowledge_graph.h Makefile
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) -DKG_CORE_ONLY $(CFLAGS) -MMD -MP -MF $(@:.o=.d) -c $< -o $@

# PQC objects are the only ones needing the security/ include path and
# OpenSSL compile flags; keep that off every other TU. pkg-config is
# only consulted when one of these objects is actually built.
$(OBJECT_DIR)/security/%.o $(OBJECT_DIR)/tests/test_pqc%.o: CPPFLAGS += -Isecurity $(shell pkg-config --cflags openssl 2>/dev/null)

# Header dependencies for every object built so far (main, tests,
# security, KG-core variant). On a clean tree there are no .d files
# yet and every object compiles fresh anyway.
-include $(wildcard $(OBJECT_DIR)/*.d $(OBJECT_DIR)/tests/*.d $(OBJECT_DIR)/security/*.d build/obj-kgcore/*.d)

test: check-source-manifest check-self-containment check-handler-contracts check-test-bins check-no-strcpy check-no-unbounded-string check-format-hygiene check-docs-freshness $(TEST_BINS) $(TEST_SMOKE_BIN)
	@set -e; for test_bin in $(TEST_BINS) $(TEST_SMOKE_BIN); do \
		echo "==> $$test_bin"; \
		./$$test_bin; \
	done
	python3 tests/test_ethernet_udp_process.py
	python3 tests/test_docs_freshness.py
	python3 tests/test_format_hygiene.py


tests/test_recursive_self_improvement: $(OBJECT_DIR)/tests/test_recursive_self_improvement.o $(OBJECT_DIR)/self_improvement.o self_improvement_proposal.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_knowledge_graph: $(OBJECT_DIR)/tests/test_knowledge_graph.o $(KG_CORE_OBJECT) knowledge_graph.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@

tests/test_knowledge_assertions: $(OBJECT_DIR)/tests/test_knowledge_assertions.o $(KG_CORE_OBJECT) knowledge_graph.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@

tests/test_knowledge_retrieval: $(OBJECT_DIR)/tests/test_knowledge_retrieval.o $(OBJECT_DIR)/reasoning.o reasoning.h $(KG_CORE_OBJECT) knowledge_graph.h $(OBJECT_DIR)/memory.o memory.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h tests/kg_seed_accepted.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_reasoning_query: $(OBJECT_DIR)/tests/test_reasoning_query.o $(OBJECT_DIR)/reasoning.o reasoning.h $(KG_CORE_OBJECT) knowledge_graph.h module.h tests/kg_seed_accepted.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_knowledge_persistence: $(OBJECT_DIR)/tests/test_knowledge_persistence.o $(KG_CORE_OBJECT) knowledge_graph.h $(OBJECT_DIR)/semantic_web.o semantic_web.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_semantic_web: $(OBJECT_DIR)/tests/test_semantic_web.o $(OBJECT_DIR)/semantic_web.o semantic_web.h $(OBJECT_DIR)/ecc.o ecc.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_inference: $(OBJECT_DIR)/tests/test_inference.o $(OBJECT_DIR)/inference.o inference.h $(OBJECT_DIR)/semantic_web.o semantic_web.h $(KG_CORE_OBJECT) knowledge_graph.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_semantic_memory_cache: $(OBJECT_DIR)/tests/test_semantic_memory_cache.o $(OBJECT_DIR)/semantic_memory.o semantic_memory.h $(KG_CORE_OBJECT) knowledge_graph.h module.h context.h $(OBJECT_DIR)/port.o $(OBJECT_DIR)/clock.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_semantic_negation: $(OBJECT_DIR)/tests/test_semantic_negation.o $(OBJECT_DIR)/semantic.o semantic.h $(OBJECT_DIR)/semantic_web.o semantic_web.h $(KG_CORE_OBJECT) knowledge_graph.h $(OBJECT_DIR)/ecc.o ecc.h memory_safety.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

# Milestone C, Stage D: persistence completion. The migration test links
# the full knowledge graph (no KG_CORE_ONLY) so the retraction hook
# fires; the merge test links the knowledge + LTM stores it exercises.
tests/test_migration: $(OBJECT_DIR)/tests/test_migration.o $(OBJECT_DIR)/migration.o migration.h $(OBJECT_DIR)/knowledge.o knowledge.h $(OBJECT_DIR)/knowledge_graph.o knowledge_graph.h $(OBJECT_DIR)/memory.o memory.h $(OBJECT_DIR)/language.o language.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/port.o port.h tests/kg_seed_accepted.h $(OBJECT_DIR)/clock.o clock.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_knowledge_merge: $(OBJECT_DIR)/tests/test_knowledge_merge.o $(OBJECT_DIR)/knowledge.o knowledge.h $(OBJECT_DIR)/knowledge_graph.o knowledge_graph.h $(OBJECT_DIR)/long_term_memory.o long_term_memory.h $(OBJECT_DIR)/resource.o resource.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

# Teach/query validation slice: the end-to-end teach -> recall ->
# consult -> contradiction -> retraction -> restart -> failure test
# links the full knowledge graph (no KG_CORE_ONLY) so the retraction
# hook fires, plus the language/reasoning/memory/LTM stores it drives.
tests/test_teach_query_e2e: $(OBJECT_DIR)/tests/test_teach_query_e2e.o $(OBJECT_DIR)/knowledge.o knowledge.h $(OBJECT_DIR)/knowledge_graph.o knowledge_graph.h $(OBJECT_DIR)/language.o language.h $(OBJECT_DIR)/reasoning.o reasoning.h $(OBJECT_DIR)/memory.o memory.h $(OBJECT_DIR)/long_term_memory.o long_term_memory.h $(OBJECT_DIR)/resource.o resource.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_runtime: $(OBJECT_DIR)/tests/test_runtime.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o port.h clock.h module.h context.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_kernel: $(OBJECT_DIR)/tests/test_kernel.o $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/router.o kernel.h scheduler.h reactor.h timer.h clock.h module.h context.h port.h router.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_memory: $(OBJECT_DIR)/tests/test_memory.o $(OBJECT_DIR)/memory.o memory.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_model_provider: $(OBJECT_DIR)/tests/test_model_provider.o $(OBJECT_DIR)/model_provider.o model_provider.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_ltm_truncated: $(OBJECT_DIR)/tests/test_ltm_truncated.o $(OBJECT_DIR)/long_term_memory.o long_term_memory.h $(OBJECT_DIR)/resource.o resource.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_resource: $(OBJECT_DIR)/tests/test_resource.o $(OBJECT_DIR)/resource.o resource.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)


tests/test_clock_timer: $(OBJECT_DIR)/tests/test_clock_timer.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o clock.h timer.h port.h module.h context.h error.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_neuron_synapse: $(OBJECT_DIR)/tests/test_neuron_synapse.o $(OBJECT_DIR)/neuron.o $(OBJECT_DIR)/synapse.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o neuron.h synapse.h nervous_system.h clock.h module.h context.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_calibration: $(OBJECT_DIR)/tests/test_calibration.o $(OBJECT_DIR)/calibration.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o calibration.h clock.h module.h context.h error.h $(OBJECT_DIR)/port.o port.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_accumulators: $(OBJECT_DIR)/tests/test_accumulators.o $(OBJECT_DIR)/accumulators.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o accumulators.h clock.h port.h module.h context.h error.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_codegen: $(OBJECT_DIR)/tests/test_codegen.o $(OBJECT_DIR)/code_generation.o $(OBJECT_DIR)/accumulators.o $(OBJECT_DIR)/arch.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(KG_CORE_OBJECT) code_generation.h accumulators.h arch.h clock.h port.h module.h context.h error.h knowledge_graph.h tests/kg_seed_accepted.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_reactor: $(OBJECT_DIR)/tests/test_reactor.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/router.o reactor.h kernel.h scheduler.h timer.h clock.h port.h module.h context.h error.h router.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_router: $(OBJECT_DIR)/tests/test_router.o $(OBJECT_DIR)/router.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o router.h module.h context.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_metacognition: $(OBJECT_DIR)/tests/test_metacognition.o $(OBJECT_DIR)/metacognition.o $(OBJECT_DIR)/calibration.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o metacognition.h calibration.h clock.h module.h context.h error.h $(OBJECT_DIR)/ttc.o ttc.h $(OBJECT_DIR)/causal_discovery.o causal_discovery.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/reasoning.o reasoning.h $(OBJECT_DIR)/knowledge_graph.o knowledge_graph.h $(OBJECT_DIR)/event_bus.o event_bus.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_sensors: $(OBJECT_DIR)/tests/test_sensors.o $(OBJECT_DIR)/sensors.o $(OBJECT_DIR)/sense.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/accumulators.o sensors.h sensor.h sense.h clock.h port.h module.h context.h error.h accumulators.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_message_path: $(OBJECT_DIR)/tests/test_message_path.o $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/sensors.o $(OBJECT_DIR)/sense.o $(OBJECT_DIR)/working_memory.o $(OBJECT_DIR)/router.o $(OBJECT_DIR)/event_bus.o $(OBJECT_DIR)/episodic_memory.o $(OBJECT_DIR)/accumulators.o kernel.h scheduler.h reactor.h timer.h clock.h module.h context.h port.h sensors.h sensor.h sense.h working_memory.h error.h router.h checked_alloc.h event_bus.h episodic_memory.h protocols.h accumulators.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_harness: $(OBJECT_DIR)/tests/test_harness.o $(OBJECT_DIR)/node_bus.o $(OBJECT_DIR)/harness.o $(OBJECT_DIR)/planning.o planning.h $(OBJECT_DIR)/semantic_web.o semantic_web.h $(OBJECT_DIR)/assembly.o harness.h node_bus.h $(OBJECT_DIR)/goal.o goal.h $(PERIPHERY_OBJECTS) $(PERIPHERY_HEADERS) $(MEMORY_CLUSTER_OBJECTS) $(AFFECT_CLUSTER_OBJECTS) $(VALUES_CLUSTER_OBJECTS) $(MIND_CLUSTER_OBJECTS) $(BODY_CLUSTER_OBJECTS) $(LANGUAGE_CLUSTER_OBJECTS) $(OBSERVABILITY_CLUSTER_OBJECTS) $(IDENTITY_CLUSTER_OBJECTS) $(DIAGNOSTICS_CLUSTER_OBJECTS) $(IPC_CLUSTER_OBJECTS) $(TIME_CLUSTER_OBJECTS) $(NETWORK_CLUSTER_OBJECTS) $(TRANSPORT_CLUSTER_OBJECTS) $(ALERTING_CLUSTER_OBJECTS) $(NUMERIC_CLUSTER_OBJECTS) $(FILES_CLUSTER_OBJECTS) $(SOURCE_CLUSTER_OBJECTS) $(TRANSLATION_CLUSTER_OBJECTS) $(FUNCTION_CLUSTER_OBJECTS) $(VARIABLE_CLUSTER_OBJECTS) $(TYPE_CLUSTER_OBJECTS) $(CONTRACT_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(INTERFACE_CLUSTER_OBJECTS) $(EVOLUTION_CLUSTER_OBJECTS) $(INTEGRITY_CLUSTER_OBJECTS) $(KERNEL_CLUSTER_OBJECTS) $(KNOWLEDGE_CLUSTER_OBJECTS) $(MEMORY_CLUSTER_HEADERS) $(AFFECT_CLUSTER_HEADERS) $(VALUES_CLUSTER_HEADERS) $(MIND_CLUSTER_HEADERS) $(BODY_CLUSTER_HEADERS) $(LANGUAGE_CLUSTER_HEADERS) $(OBSERVABILITY_CLUSTER_HEADERS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(INTERFACE_CLUSTER_HEADERS) $(EVOLUTION_CLUSTER_HEADERS) $(INTEGRITY_CLUSTER_HEADERS) $(KERNEL_CLUSTER_HEADERS) $(KNOWLEDGE_CLUSTER_HEADERS) $(OBJECT_DIR)/cognition.o cognition.h observation.h $(OBJECT_DIR)/attention.o attention.h $(OBJECT_DIR)/counter_factual.o counter_factual.h $(OBJECT_DIR)/curiosity.o curiosity.h $(OBJECT_DIR)/semantic_web.o semantic_web.h $(OBJECT_DIR)/memory.o memory.h $(OBJECT_DIR)/bus.o $(OBJECT_DIR)/interconnect.o $(OBJECT_DIR)/interconnect_bus.o $(OBJECT_DIR)/local_bus.o $(OBJECT_DIR)/fabric.o $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/sensors.o $(OBJECT_DIR)/sense.o $(OBJECT_DIR)/working_memory.o $(OBJECT_DIR)/router.o $(OBJECT_DIR)/event_bus.o $(OBJECT_DIR)/episodic_memory.o $(OBJECT_DIR)/accumulators.o $(OBJECT_DIR)/reasoning.o reasoning.h $(KG_CORE_OBJECT) knowledge_graph.h $(OBJECT_DIR)/learning.o learning.h $(OBJECT_DIR)/learning_bridge.o learning_bridge.h $(OBJECT_DIR)/metacognition.o metacognition.h $(OBJECT_DIR)/calibration.o calibration.h error.h $(COGNITION_GATEWAY_OBJECTS) $(COGNITION_GATEWAY_HEADERS) $(OBJECT_DIR)/arch.o $(OBJECT_DIR)/learning_persistence.o $(OBJECT_DIR)/sha256.o $(ENVIRONMENT_CLUSTER_OBJECTS) $(ENVIRONMENT_CLUSTER_HEADERS) $(OBJECT_DIR)/perception_fusion.o $(OBJECT_DIR)/action_selection.o $(OBJECT_DIR)/ttc.o ttc.h $(OBJECT_DIR)/causal_discovery.o causal_discovery.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/cognition_focus.o $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_cognition_observation: $(OBJECT_DIR)/tests/test_cognition_observation.o $(OBJECT_DIR)/cognition.o cognition.h observation.h $(OBJECT_DIR)/attention.o attention.h $(OBJECT_DIR)/counter_factual.o counter_factual.h $(OBJECT_DIR)/curiosity.o curiosity.h $(OBJECT_DIR)/semantic_web.o semantic_web.h $(OBJECT_DIR)/memory.o memory.h $(OBJECT_DIR)/goal.o goal.h $(OBJECT_DIR)/harness.o $(OBJECT_DIR)/planning.o planning.h $(OBJECT_DIR)/semantic_web.o semantic_web.h $(OBJECT_DIR)/assembly.o $(OBJECT_DIR)/node_bus.o harness.h node_bus.h $(PERIPHERY_OBJECTS) $(PERIPHERY_HEADERS) $(MEMORY_CLUSTER_OBJECTS) $(AFFECT_CLUSTER_OBJECTS) $(VALUES_CLUSTER_OBJECTS) $(MIND_CLUSTER_OBJECTS) $(BODY_CLUSTER_OBJECTS) $(LANGUAGE_CLUSTER_OBJECTS) $(OBSERVABILITY_CLUSTER_OBJECTS) $(IDENTITY_CLUSTER_OBJECTS) $(DIAGNOSTICS_CLUSTER_OBJECTS) $(IPC_CLUSTER_OBJECTS) $(TIME_CLUSTER_OBJECTS) $(NETWORK_CLUSTER_OBJECTS) $(TRANSPORT_CLUSTER_OBJECTS) $(ALERTING_CLUSTER_OBJECTS) $(NUMERIC_CLUSTER_OBJECTS) $(FILES_CLUSTER_OBJECTS) $(SOURCE_CLUSTER_OBJECTS) $(TRANSLATION_CLUSTER_OBJECTS) $(FUNCTION_CLUSTER_OBJECTS) $(VARIABLE_CLUSTER_OBJECTS) $(TYPE_CLUSTER_OBJECTS) $(CONTRACT_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(INTERFACE_CLUSTER_OBJECTS) $(EVOLUTION_CLUSTER_OBJECTS) $(INTEGRITY_CLUSTER_OBJECTS) $(KERNEL_CLUSTER_OBJECTS) $(KNOWLEDGE_CLUSTER_OBJECTS) $(MEMORY_CLUSTER_HEADERS) $(AFFECT_CLUSTER_HEADERS) $(VALUES_CLUSTER_HEADERS) $(MIND_CLUSTER_HEADERS) $(BODY_CLUSTER_HEADERS) $(LANGUAGE_CLUSTER_HEADERS) $(OBSERVABILITY_CLUSTER_HEADERS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(INTERFACE_CLUSTER_HEADERS) $(EVOLUTION_CLUSTER_HEADERS) $(INTEGRITY_CLUSTER_HEADERS) $(KERNEL_CLUSTER_HEADERS) $(KNOWLEDGE_CLUSTER_HEADERS) $(OBJECT_DIR)/bus.o $(OBJECT_DIR)/interconnect.o $(OBJECT_DIR)/interconnect_bus.o $(OBJECT_DIR)/local_bus.o $(OBJECT_DIR)/fabric.o $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/sensors.o $(OBJECT_DIR)/sense.o $(OBJECT_DIR)/working_memory.o $(OBJECT_DIR)/router.o $(OBJECT_DIR)/event_bus.o $(OBJECT_DIR)/episodic_memory.o $(OBJECT_DIR)/accumulators.o $(OBJECT_DIR)/reasoning.o reasoning.h $(KG_CORE_OBJECT) knowledge_graph.h kernel.h scheduler.h reactor.h timer.h clock.h module.h context.h port.h sensors.h sensor.h sense.h working_memory.h error.h router.h event_bus.h episodic_memory.h protocols.h accumulators.h $(OBJECT_DIR)/learning.o learning.h $(OBJECT_DIR)/learning_bridge.o learning_bridge.h $(OBJECT_DIR)/metacognition.o metacognition.h $(OBJECT_DIR)/calibration.o calibration.h $(COGNITION_GATEWAY_OBJECTS) $(COGNITION_GATEWAY_HEADERS) $(OBJECT_DIR)/arch.o $(OBJECT_DIR)/learning_persistence.o $(OBJECT_DIR)/sha256.o $(ENVIRONMENT_CLUSTER_OBJECTS) $(ENVIRONMENT_CLUSTER_HEADERS) $(OBJECT_DIR)/perception_fusion.o $(OBJECT_DIR)/action_selection.o $(OBJECT_DIR)/ttc.o ttc.h $(OBJECT_DIR)/causal_discovery.o causal_discovery.h tests/kg_seed_accepted.h $(OBJECT_DIR)/cognition_focus.o $(OBJECT_DIR)/knowledge_base.o $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o $(OBJECT_DIR)/sensor_grounding.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)


tests/test_checked_alloc: $(OBJECT_DIR)/tests/test_checked_alloc.o checked_alloc.h error.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@

tests/test_secure_io: $(OBJECT_DIR)/tests/test_secure_io.o secure_io.h $(OBJECT_DIR)/learning.o learning.h $(OBJECT_DIR)/learning_persistence.o learning_persistence.h $(OBJECT_DIR)/sha256.o sha256.h curiosity.h metacognition.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_drive: $(OBJECT_DIR)/tests/test_drive.o $(OBJECT_DIR)/drive.o drive.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h error.h $(OBJECT_DIR)/port.o $(OBJECT_DIR)/clock.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_simulation_guards: $(OBJECT_DIR)/tests/test_simulation_guards.o $(OBJECT_DIR)/run.o $(OBJECT_DIR)/make.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o run.h make.h context.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_interconnect: $(OBJECT_DIR)/tests/test_interconnect.o $(OBJECT_DIR)/interconnect.o interconnect.h error.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_ucie_simulator: $(OBJECT_DIR)/tests/test_ucie_simulator.o $(OBJECT_DIR)/tests/ucie_simulator.o tests/ucie_simulator.h $(OBJECT_DIR)/interconnect.o interconnect.h error.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_ucie_software_fabric: $(OBJECT_DIR)/tests/test_ucie_software_fabric.o $(OBJECT_DIR)/interconnect.o $(OBJECT_DIR)/interconnect_bus.o local_bus.h interconnect.h bus.h port.h error.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)


tests/test_shared_memory: $(OBJECT_DIR)/tests/test_shared_memory.o $(OBJECT_DIR)/shared_memory.o shared_memory.h error.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_shared_memory_os: $(OBJECT_DIR)/tests/test_shared_memory_os.o $(OBJECT_DIR)/shared_memory_os.o shared_memory_os.h error.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_values: $(OBJECT_DIR)/tests/test_values.o $(OBJECT_DIR)/values.o values.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_scheduler: $(OBJECT_DIR)/tests/test_scheduler.o $(OBJECT_DIR)/scheduler.o scheduler.h $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o module.h context.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_unavailable_integrations: $(OBJECT_DIR)/tests/test_unavailable_integrations.o $(OBJECT_DIR)/network.o $(OBJECT_DIR)/http.o $(OBJECT_DIR)/https.o $(OBJECT_DIR)/internet.o $(OBJECT_DIR)/socket.o $(OBJECT_DIR)/tcp.o $(OBJECT_DIR)/networks.o $(OBJECT_DIR)/i2p.o $(OBJECT_DIR)/p2p.o $(OBJECT_DIR)/server.o $(OBJECT_DIR)/ip.o $(OBJECT_DIR)/ipv4.o $(OBJECT_DIR)/ipv6.o $(OBJECT_DIR)/vision.o $(OBJECT_DIR)/hearing.o $(OBJECT_DIR)/speech.o $(OBJECT_DIR)/motor.o $(OBJECT_DIR)/placeholder_capability.o placeholder_capability.h $(OBJECT_DIR)/sockets.o $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h protocols.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_truthful_diagnostics: $(OBJECT_DIR)/tests/test_truthful_diagnostics.o $(OBJECT_DIR)/vitals.o $(OBJECT_DIR)/telemetry.o $(OBJECT_DIR)/audit.o $(OBJECT_DIR)/ports.o $(OBJECT_DIR)/ipc.o $(OBJECT_DIR)/log.o $(OBJECT_DIR)/logs.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/metrics.o $(OBJECT_DIR)/snapshot.o $(OBJECT_DIR)/module_manifest.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o vitals.h telemetry.h audit.h ports.h ipc.h log.h logs.h logging.h metrics.h metric.h snapshot.h module_manifest.h $(OBJECT_DIR)/port.o $(OBJECT_DIR)/clock.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_diagnostics: $(OBJECT_DIR)/tests/test_diagnostics.o $(OBJECT_DIR)/diagnostics.o diagnostics.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_research_modules: $(OBJECT_DIR)/tests/test_research_modules.o $(OBJECT_DIR)/research_modules.o research_modules.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_runtime_services: $(OBJECT_DIR)/tests/test_runtime_services.o $(OBJECT_DIR)/runtime_orchestrator.o $(OBJECT_DIR)/task_executor.o $(OBJECT_DIR)/permission_manager.o $(OBJECT_DIR)/sandbox.o $(OBJECT_DIR)/health_monitor.o runtime_orchestrator.h task_executor.h permission_manager.h sandbox.h health_monitor.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_evidence_decision: $(OBJECT_DIR)/tests/test_evidence_decision.o $(OBJECT_DIR)/hypothesis_engine.o $(OBJECT_DIR)/decision_engine.o $(OBJECT_DIR)/approval_manager.o $(OBJECT_DIR)/artifact_integrity.o hypothesis_engine.h decision_engine.h approval_manager.h artifact_integrity.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_resilience_primitives: $(OBJECT_DIR)/tests/test_resilience_primitives.o $(OBJECT_DIR)/circuit_breaker.o $(OBJECT_DIR)/rate_limiter.o $(OBJECT_DIR)/idempotency_store.o $(OBJECT_DIR)/durable_journal.o $(OBJECT_DIR)/trace_context.o circuit_breaker.h rate_limiter.h idempotency_store.h durable_journal.h trace_context.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_action_gateway_denials: $(OBJECT_DIR)/tests/test_action_gateway_denials.o $(OBJECT_DIR)/action_gateway.o action_gateway.h $(OBJECT_DIR)/approval_manager.o $(OBJECT_DIR)/permission_manager.o $(OBJECT_DIR)/sandbox.o $(OBJECT_DIR)/circuit_breaker.o $(OBJECT_DIR)/rate_limiter.o $(OBJECT_DIR)/idempotency_store.o $(OBJECT_DIR)/trace_context.o $(OBJECT_DIR)/durable_journal.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_final_foundations: $(OBJECT_DIR)/tests/test_final_foundations.o $(OBJECT_DIR)/action_gateway.o $(OBJECT_DIR)/durable_journal.o $(OBJECT_DIR)/adapter_registry.o $(OBJECT_DIR)/learning_evaluator.o action_gateway.h durable_journal.h adapter_registry.h learning_evaluator.h $(OBJECT_DIR)/approval_manager.o $(OBJECT_DIR)/permission_manager.o $(OBJECT_DIR)/sandbox.o $(OBJECT_DIR)/circuit_breaker.o $(OBJECT_DIR)/rate_limiter.o $(OBJECT_DIR)/idempotency_store.o $(OBJECT_DIR)/trace_context.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_goal_lifecycle: $(OBJECT_DIR)/tests/test_goal_lifecycle.o $(OBJECT_DIR)/goal.o goal.h module.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h protocols.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_goal_view: $(OBJECT_DIR)/tests/test_goal_view.o $(OBJECT_DIR)/goal_view.o goal_view.h $(OBJECT_DIR)/goal.o goal.h $(OBJECT_DIR)/planning.o planning.h cognition.h semantic_web.h memory_safety.h module.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h protocols.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_goal_record: $(OBJECT_DIR)/tests/test_goal_record.o $(OBJECT_DIR)/goal_record.o goal_record.h $(OBJECT_DIR)/goal_view.o goal_view.h $(OBJECT_DIR)/goal.o goal.h $(OBJECT_DIR)/planning.o planning.h cognition.h semantic_web.h memory_safety.h module.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h protocols.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_learning_rollback: $(OBJECT_DIR)/tests/test_learning_rollback.o $(OBJECT_DIR)/learning.o learning.h $(OBJECT_DIR)/learning_persistence.o $(OBJECT_DIR)/sha256.o learning_persistence.h curiosity.h metacognition.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_snapshot_digest: $(OBJECT_DIR)/tests/test_snapshot_digest.o $(OBJECT_DIR)/learning.o learning.h $(OBJECT_DIR)/learning_persistence.o $(OBJECT_DIR)/sha256.o learning_persistence.h sha256.h curiosity.h metacognition.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_experiments_rollback: $(OBJECT_DIR)/tests/test_experiments_rollback.o $(OBJECT_DIR)/experiments.o experiments.h $(OBJECT_DIR)/learning.o learning.h $(OBJECT_DIR)/learning_persistence.o $(OBJECT_DIR)/sha256.o learning_persistence.h curiosity.h metacognition.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_auto_rollback: $(OBJECT_DIR)/tests/test_auto_rollback.o $(OBJECT_DIR)/auto_rollback.o auto_rollback.h $(OBJECT_DIR)/experiments.o experiments.h $(OBJECT_DIR)/learning.o learning.h $(OBJECT_DIR)/learning_persistence.o $(OBJECT_DIR)/sha256.o learning_persistence.h curiosity.h metacognition.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_learning_control: $(OBJECT_DIR)/tests/test_learning_control.o $(OBJECT_DIR)/learning.o learning.h module.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

# Local benchmark harness (docs/BENCHMARKS.md): in-process reasoning
# chain fixture + RSI record cycle; build/status timing in the script.
benchmarks/bench_local: benchmarks/bench_main.c benchmarks/bench_harness.c benchmarks/bench_harness.h reasoning.c reasoning.h knowledge_graph.c knowledge_graph.h rsi_loop.c rsi_loop.h module.h
	$(CC) $(CPPFLAGS) -DKG_CORE_ONLY $(CFLAGS) benchmarks/bench_main.c benchmarks/bench_harness.c reasoning.c knowledge_graph.c rsi_loop.c -o $@ $(LDLIBS)

tests/test_bench_harness: tests/test_bench_harness.c benchmarks/bench_harness.c benchmarks/bench_harness.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_bench_harness.c benchmarks/bench_harness.c -o $@ $(LDLIBS)

bench:
	sh benchmarks/run_local_bench.sh

tests/test_planning_lifecycle: $(OBJECT_DIR)/tests/test_planning_lifecycle.o $(OBJECT_DIR)/planning.o planning.h semantic_web.h memory_safety.h $(OBJECT_DIR)/port.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_plan_persistence: $(OBJECT_DIR)/tests/test_plan_persistence.o $(OBJECT_DIR)/plan_persistence.o plan_persistence.h $(OBJECT_DIR)/planning_executor.o planning_executor.h $(OBJECT_DIR)/planning.o planning.h $(OBJECT_DIR)/task_executor.o task_executor.h semantic_web.h memory_safety.h $(OBJECT_DIR)/port.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_planning_executor: $(OBJECT_DIR)/tests/test_planning_executor.o $(OBJECT_DIR)/planning_executor.o planning_executor.h $(OBJECT_DIR)/planning.o planning.h $(OBJECT_DIR)/task_executor.o task_executor.h semantic_web.h memory_safety.h $(OBJECT_DIR)/port.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_integer: $(OBJECT_DIR)/tests/test_integer.o $(OBJECT_DIR)/integer.o integer.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/error.o error.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_episodic_recall: $(OBJECT_DIR)/tests/test_episodic_recall.o $(OBJECT_DIR)/episodic_memory.o episodic_memory.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h checked_alloc.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_bus_fabric: $(OBJECT_DIR)/tests/test_bus_fabric.o $(OBJECT_DIR)/bus.o $(OBJECT_DIR)/interconnect.o $(OBJECT_DIR)/interconnect_bus.o $(OBJECT_DIR)/local_bus.o $(OBJECT_DIR)/fabric.o $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/router.o bus.h fabric.h kernel.h scheduler.h reactor.h timer.h clock.h module.h context.h port.h router.h local_bus.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_node_bus: $(OBJECT_DIR)/tests/test_node_bus.o $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/router.o kernel.h scheduler.h reactor.h timer.h clock.h module.h context.h port.h router.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_platonic: $(OBJECT_DIR)/tests/test_platonic.o $(OBJECT_DIR)/platonic.o platonic.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_rsi_loop: $(OBJECT_DIR)/tests/test_rsi_loop.o $(OBJECT_DIR)/rsi_loop.o rsi_loop.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_rsi_exec: $(OBJECT_DIR)/tests/test_rsi_exec.o $(OBJECT_DIR)/rsi_exec.o rsi_exec.h $(OBJECT_DIR)/rsi_loop.o rsi_loop.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_rsi_selfmod: $(OBJECT_DIR)/tests/test_rsi_selfmod.o $(OBJECT_DIR)/rsi_selfmod.o rsi_selfmod.h $(OBJECT_DIR)/rsi_loop.o rsi_loop.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_knowledge_base: $(OBJECT_DIR)/tests/test_knowledge_base.o $(OBJECT_DIR)/knowledge_base.o knowledge_base.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_module_alias: $(OBJECT_DIR)/tests/test_module_alias.o $(OBJECT_DIR)/module_alias.o module_alias.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/router.o kernel.h scheduler.h reactor.h timer.h clock.h module.h context.h port.h router.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_spatial_map: $(OBJECT_DIR)/tests/test_spatial_map.o $(OBJECT_DIR)/spatial_map.o spatial_map.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_assembly: $(OBJECT_DIR)/tests/test_assembly.o $(OBJECT_DIR)/assembly.o assembly.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_production_callers: $(OBJECT_DIR)/tests/test_production_callers.o $(OBJECT_DIR)/production_callers.o production_callers.h $(OBJECT_DIR)/knowledge_base.o $(OBJECT_DIR)/goal_record.o $(OBJECT_DIR)/goal_view.o $(OBJECT_DIR)/goal.o $(OBJECT_DIR)/planning.o $(OBJECT_DIR)/rsi_loop.o $(OBJECT_DIR)/platonic.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/semantic_web.o $(OBJECT_DIR)/memory_consolidation.o memory_consolidation.h $(OBJECT_DIR)/world_model.o world_model.h $(OBJECT_DIR)/spatial_map.o $(OBJECT_DIR)/diagnostics.o $(OBJECT_DIR)/health_monitor.o $(OBJECT_DIR)/adapter_registry.o $(OBJECT_DIR)/artifact_integrity.o $(OBJECT_DIR)/decision_engine.o $(OBJECT_DIR)/sha256.o adapter_registry.h artifact_integrity.h decision_engine.h sha256.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h protocols.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/sensors.o sensors.h $(OBJECT_DIR)/sense.o sense.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/accumulators.o accumulators.h $(OBJECT_DIR)/active_learning.o active_learning.h $(OBJECT_DIR)/experiment_runner.o experiment_runner.h $(OBJECT_DIR)/curiosity.o curiosity.h $(OBJECT_DIR)/experiments.o experiments.h $(OBJECT_DIR)/knowledge_graph.o knowledge_graph.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_os_sandbox: $(OBJECT_DIR)/tests/test_os_sandbox.o $(OBJECT_DIR)/os_sandbox.o os_sandbox.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_persistence_durability: $(OBJECT_DIR)/tests/test_persistence_durability.o $(OBJECT_DIR)/persistence.o persistence.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

# Dynamic-loading fixture: a real shared library the test loads at
# runtime. It links no AGI code; dynload.h is its whole contract.
tests/test_dynload_plugin.so: tests/dynload_plugin_fixture.c dynload.h node_bus.h port.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -fPIC -shared tests/dynload_plugin_fixture.c -o $@

tests/test_dynload: $(OBJECT_DIR)/tests/test_dynload.o $(OBJECT_DIR)/dynload.o dynload.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/router.o kernel.h scheduler.h reactor.h timer.h clock.h module.h context.h port.h router.h tests/test_dynload_plugin.so
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS) -ldl

tests/test_app_cli: $(OBJECT_DIR)/tests/test_app_cli.o $(OBJECT_DIR)/app_cli.o app_cli.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@

tests/test_reasoning: $(OBJECT_DIR)/tests/test_reasoning.o $(OBJECT_DIR)/reasoning.o reasoning.h $(KG_CORE_OBJECT) knowledge_graph.h module.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_attention: $(OBJECT_DIR)/tests/test_attention.o $(OBJECT_DIR)/attention.o attention.h $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o module.h context.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_safety: $(OBJECT_DIR)/tests/test_safety.o $(OBJECT_DIR)/safety.o safety.h module.h cognition.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h protocols.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_state_manager: $(OBJECT_DIR)/tests/test_state_manager.o $(OBJECT_DIR)/state_manager.o state_manager.h cognition_persistence.h learning.h learning_persistence.h curiosity.h metacognition.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_cognition_persistence: $(OBJECT_DIR)/tests/test_cognition_persistence.o $(OBJECT_DIR)/cognition_persistence.o cognition_persistence.h cognition.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

# Milestone D: the learning tests. The baseline and loop tests drive
# cognition directly and mirror the test_cognition_observation link
# set (the full harness set, including reasoning.c and
# knowledge_graph.c, which cognition.c's Milestone C consult/promotion
# paths need) plus the four files cognition.c now needs (learning,
# learning_bridge, metacognition, calibration).
# The store test drives the learning store, but its encoder and
# corpus-path sections also drive cognition (the router is the only
# producer of encoded experiences), so it mirrors the loop set plus
# learning_persistence.c.
tests/test_agency_gateway: $(OBJECT_DIR)/tests/test_agency_gateway.o $(OBJECT_DIR)/cognition.o cognition.h observation.h $(OBJECT_DIR)/attention.o attention.h $(OBJECT_DIR)/counter_factual.o counter_factual.h $(OBJECT_DIR)/curiosity.o curiosity.h $(OBJECT_DIR)/semantic_web.o semantic_web.h $(OBJECT_DIR)/memory.o memory.h $(OBJECT_DIR)/goal.o goal.h $(OBJECT_DIR)/harness.o $(OBJECT_DIR)/planning.o planning.h $(OBJECT_DIR)/semantic_web.o semantic_web.h $(OBJECT_DIR)/assembly.o $(OBJECT_DIR)/node_bus.o harness.h node_bus.h $(PERIPHERY_OBJECTS) $(PERIPHERY_HEADERS) $(MEMORY_CLUSTER_OBJECTS) $(AFFECT_CLUSTER_OBJECTS) $(VALUES_CLUSTER_OBJECTS) $(MIND_CLUSTER_OBJECTS) $(BODY_CLUSTER_OBJECTS) $(LANGUAGE_CLUSTER_OBJECTS) $(OBSERVABILITY_CLUSTER_OBJECTS) $(IDENTITY_CLUSTER_OBJECTS) $(DIAGNOSTICS_CLUSTER_OBJECTS) $(IPC_CLUSTER_OBJECTS) $(TIME_CLUSTER_OBJECTS) $(NETWORK_CLUSTER_OBJECTS) $(TRANSPORT_CLUSTER_OBJECTS) $(ALERTING_CLUSTER_OBJECTS) $(NUMERIC_CLUSTER_OBJECTS) $(FILES_CLUSTER_OBJECTS) $(SOURCE_CLUSTER_OBJECTS) $(TRANSLATION_CLUSTER_OBJECTS) $(FUNCTION_CLUSTER_OBJECTS) $(VARIABLE_CLUSTER_OBJECTS) $(TYPE_CLUSTER_OBJECTS) $(CONTRACT_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(INTERFACE_CLUSTER_OBJECTS) $(EVOLUTION_CLUSTER_OBJECTS) $(INTEGRITY_CLUSTER_OBJECTS) $(KERNEL_CLUSTER_OBJECTS) $(KNOWLEDGE_CLUSTER_OBJECTS) $(MEMORY_CLUSTER_HEADERS) $(AFFECT_CLUSTER_HEADERS) $(VALUES_CLUSTER_HEADERS) $(MIND_CLUSTER_HEADERS) $(BODY_CLUSTER_HEADERS) $(LANGUAGE_CLUSTER_HEADERS) $(OBSERVABILITY_CLUSTER_HEADERS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(INTERFACE_CLUSTER_HEADERS) $(EVOLUTION_CLUSTER_HEADERS) $(INTEGRITY_CLUSTER_HEADERS) $(KERNEL_CLUSTER_HEADERS) $(KNOWLEDGE_CLUSTER_HEADERS) $(OBJECT_DIR)/bus.o $(OBJECT_DIR)/interconnect.o $(OBJECT_DIR)/interconnect_bus.o $(OBJECT_DIR)/local_bus.o $(OBJECT_DIR)/fabric.o $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/sensors.o $(OBJECT_DIR)/sense.o $(OBJECT_DIR)/working_memory.o $(OBJECT_DIR)/router.o $(OBJECT_DIR)/event_bus.o $(OBJECT_DIR)/episodic_memory.o $(OBJECT_DIR)/accumulators.o $(OBJECT_DIR)/reasoning.o reasoning.h $(OBJECT_DIR)/knowledge_graph.o knowledge_graph.h $(OBJECT_DIR)/learning.o learning.h $(OBJECT_DIR)/learning_bridge.o learning_bridge.h $(OBJECT_DIR)/metacognition.o metacognition.h $(OBJECT_DIR)/calibration.o calibration.h error.h $(COGNITION_GATEWAY_OBJECTS) $(COGNITION_GATEWAY_HEADERS) $(OBJECT_DIR)/arch.o $(OBJECT_DIR)/learning_persistence.o $(OBJECT_DIR)/sha256.o $(ENVIRONMENT_CLUSTER_OBJECTS) $(ENVIRONMENT_CLUSTER_HEADERS) $(OBJECT_DIR)/perception_fusion.o $(OBJECT_DIR)/action_selection.o $(OBJECT_DIR)/ttc.o ttc.h $(OBJECT_DIR)/causal_discovery.o causal_discovery.h $(OBJECT_DIR)/cognition_focus.o $(OBJECT_DIR)/knowledge_base.o $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o $(OBJECT_DIR)/sensor_grounding.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_learning_consolidation: $(OBJECT_DIR)/tests/test_learning_consolidation.o $(OBJECT_DIR)/cognition.o cognition.h observation.h $(OBJECT_DIR)/attention.o attention.h $(OBJECT_DIR)/counter_factual.o counter_factual.h $(OBJECT_DIR)/curiosity.o curiosity.h $(OBJECT_DIR)/semantic_web.o semantic_web.h $(OBJECT_DIR)/memory.o memory.h $(OBJECT_DIR)/goal.o goal.h $(OBJECT_DIR)/harness.o $(OBJECT_DIR)/planning.o planning.h $(OBJECT_DIR)/semantic_web.o semantic_web.h $(OBJECT_DIR)/assembly.o $(OBJECT_DIR)/node_bus.o harness.h node_bus.h $(PERIPHERY_OBJECTS) $(PERIPHERY_HEADERS) $(MEMORY_CLUSTER_OBJECTS) $(AFFECT_CLUSTER_OBJECTS) $(VALUES_CLUSTER_OBJECTS) $(MIND_CLUSTER_OBJECTS) $(BODY_CLUSTER_OBJECTS) $(LANGUAGE_CLUSTER_OBJECTS) $(OBSERVABILITY_CLUSTER_OBJECTS) $(IDENTITY_CLUSTER_OBJECTS) $(DIAGNOSTICS_CLUSTER_OBJECTS) $(IPC_CLUSTER_OBJECTS) $(TIME_CLUSTER_OBJECTS) $(NETWORK_CLUSTER_OBJECTS) $(TRANSPORT_CLUSTER_OBJECTS) $(ALERTING_CLUSTER_OBJECTS) $(NUMERIC_CLUSTER_OBJECTS) $(FILES_CLUSTER_OBJECTS) $(SOURCE_CLUSTER_OBJECTS) $(TRANSLATION_CLUSTER_OBJECTS) $(FUNCTION_CLUSTER_OBJECTS) $(VARIABLE_CLUSTER_OBJECTS) $(TYPE_CLUSTER_OBJECTS) $(CONTRACT_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(INTERFACE_CLUSTER_OBJECTS) $(EVOLUTION_CLUSTER_OBJECTS) $(INTEGRITY_CLUSTER_OBJECTS) $(KERNEL_CLUSTER_OBJECTS) $(KNOWLEDGE_CLUSTER_OBJECTS) $(MEMORY_CLUSTER_HEADERS) $(AFFECT_CLUSTER_HEADERS) $(VALUES_CLUSTER_HEADERS) $(MIND_CLUSTER_HEADERS) $(BODY_CLUSTER_HEADERS) $(LANGUAGE_CLUSTER_HEADERS) $(OBSERVABILITY_CLUSTER_HEADERS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(INTERFACE_CLUSTER_HEADERS) $(EVOLUTION_CLUSTER_HEADERS) $(INTEGRITY_CLUSTER_HEADERS) $(KERNEL_CLUSTER_HEADERS) $(KNOWLEDGE_CLUSTER_HEADERS) $(OBJECT_DIR)/bus.o $(OBJECT_DIR)/interconnect.o $(OBJECT_DIR)/interconnect_bus.o $(OBJECT_DIR)/local_bus.o $(OBJECT_DIR)/fabric.o $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/sensors.o $(OBJECT_DIR)/sense.o $(OBJECT_DIR)/working_memory.o $(OBJECT_DIR)/router.o $(OBJECT_DIR)/event_bus.o $(OBJECT_DIR)/episodic_memory.o $(OBJECT_DIR)/accumulators.o $(OBJECT_DIR)/reasoning.o reasoning.h $(OBJECT_DIR)/knowledge_graph.o knowledge_graph.h $(OBJECT_DIR)/learning.o learning.h $(OBJECT_DIR)/learning_bridge.o learning_bridge.h $(OBJECT_DIR)/metacognition.o metacognition.h $(OBJECT_DIR)/calibration.o calibration.h error.h $(COGNITION_GATEWAY_OBJECTS) $(COGNITION_GATEWAY_HEADERS) $(OBJECT_DIR)/arch.o $(OBJECT_DIR)/learning_persistence.o $(OBJECT_DIR)/sha256.o $(ENVIRONMENT_CLUSTER_OBJECTS) $(ENVIRONMENT_CLUSTER_HEADERS) $(OBJECT_DIR)/perception_fusion.o $(OBJECT_DIR)/action_selection.o $(OBJECT_DIR)/cognition_focus.o $(OBJECT_DIR)/knowledge_base.o $(OBJECT_DIR)/ttc.o ttc.h $(OBJECT_DIR)/causal_discovery.o causal_discovery.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o $(OBJECT_DIR)/sensor_grounding.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_periphery_handlers: $(OBJECT_DIR)/tests/test_periphery_handlers.o $(PERIPHERY_OBJECTS) $(PERIPHERY_HEADERS) $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h port.h $(OBJECT_DIR)/port.o $(OBJECT_DIR)/clock.o clock.h protocols.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_memory_handlers: $(OBJECT_DIR)/tests/test_memory_handlers.o $(OBJECT_DIR)/memory.o memory.h $(MEMORY_CLUSTER_OBJECTS) $(MEMORY_CLUSTER_HEADERS) $(OBJECT_DIR)/io.o io.h $(OBJECT_DIR)/speech.o speech.h $(OBJECT_DIR)/semantic_web.o semantic_web.h $(OBJECT_DIR)/knowledge_graph.o knowledge_graph.h $(OBJECT_DIR)/event_bus.o event_bus.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h error.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_affect_handlers: $(OBJECT_DIR)/tests/test_affect_handlers.o $(AFFECT_CLUSTER_OBJECTS) $(AFFECT_CLUSTER_HEADERS) $(MEMORY_CLUSTER_OBJECTS) $(MEMORY_CLUSTER_HEADERS) $(OBJECT_DIR)/io.o io.h $(OBJECT_DIR)/speech.o speech.h $(OBJECT_DIR)/semantic_web.o semantic_web.h $(OBJECT_DIR)/knowledge_graph.o knowledge_graph.h $(OBJECT_DIR)/event_bus.o event_bus.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h error.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_values_handlers: $(OBJECT_DIR)/tests/test_values_handlers.o $(VALUES_CLUSTER_OBJECTS) $(MIND_CLUSTER_OBJECTS) $(BODY_CLUSTER_OBJECTS) $(LANGUAGE_CLUSTER_OBJECTS) $(OBSERVABILITY_CLUSTER_OBJECTS) $(IDENTITY_CLUSTER_OBJECTS) $(DIAGNOSTICS_CLUSTER_OBJECTS) $(IPC_CLUSTER_OBJECTS) $(TIME_CLUSTER_OBJECTS) $(NETWORK_CLUSTER_OBJECTS) $(TRANSPORT_CLUSTER_OBJECTS) $(ALERTING_CLUSTER_OBJECTS) $(NUMERIC_CLUSTER_OBJECTS) $(FILES_CLUSTER_OBJECTS) $(SOURCE_CLUSTER_OBJECTS) $(TRANSLATION_CLUSTER_OBJECTS) $(FUNCTION_CLUSTER_OBJECTS) $(VARIABLE_CLUSTER_OBJECTS) $(TYPE_CLUSTER_OBJECTS) $(CONTRACT_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(VALUES_CLUSTER_HEADERS) $(MIND_CLUSTER_HEADERS) $(BODY_CLUSTER_HEADERS) $(LANGUAGE_CLUSTER_HEADERS) $(OBSERVABILITY_CLUSTER_HEADERS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) cognition.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h error.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_mind_handlers: $(OBJECT_DIR)/tests/test_mind_handlers.o $(OBJECT_DIR)/attention.o attention.h $(OBJECT_DIR)/reasoning.o reasoning.h $(MIND_CLUSTER_OBJECTS) $(BODY_CLUSTER_OBJECTS) $(LANGUAGE_CLUSTER_OBJECTS) $(OBSERVABILITY_CLUSTER_OBJECTS) $(IDENTITY_CLUSTER_OBJECTS) $(DIAGNOSTICS_CLUSTER_OBJECTS) $(IPC_CLUSTER_OBJECTS) $(TIME_CLUSTER_OBJECTS) $(NETWORK_CLUSTER_OBJECTS) $(TRANSPORT_CLUSTER_OBJECTS) $(ALERTING_CLUSTER_OBJECTS) $(NUMERIC_CLUSTER_OBJECTS) $(FILES_CLUSTER_OBJECTS) $(SOURCE_CLUSTER_OBJECTS) $(TRANSLATION_CLUSTER_OBJECTS) $(FUNCTION_CLUSTER_OBJECTS) $(VARIABLE_CLUSTER_OBJECTS) $(TYPE_CLUSTER_OBJECTS) $(CONTRACT_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(MIND_CLUSTER_HEADERS) $(BODY_CLUSTER_HEADERS) $(LANGUAGE_CLUSTER_HEADERS) $(OBSERVABILITY_CLUSTER_HEADERS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(MEMORY_CLUSTER_OBJECTS) $(MEMORY_CLUSTER_HEADERS) $(OBJECT_DIR)/io.o io.h $(OBJECT_DIR)/speech.o speech.h $(OBJECT_DIR)/semantic_web.o semantic_web.h $(OBJECT_DIR)/knowledge_graph.o knowledge_graph.h $(OBJECT_DIR)/event_bus.o event_bus.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h error.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_body_handlers: $(OBJECT_DIR)/tests/test_body_handlers.o $(OBJECT_DIR)/sense.o $(BODY_CLUSTER_OBJECTS) $(LANGUAGE_CLUSTER_OBJECTS) $(OBSERVABILITY_CLUSTER_OBJECTS) $(IDENTITY_CLUSTER_OBJECTS) $(DIAGNOSTICS_CLUSTER_OBJECTS) $(IPC_CLUSTER_OBJECTS) $(TIME_CLUSTER_OBJECTS) $(NETWORK_CLUSTER_OBJECTS) $(TRANSPORT_CLUSTER_OBJECTS) $(ALERTING_CLUSTER_OBJECTS) $(NUMERIC_CLUSTER_OBJECTS) $(FILES_CLUSTER_OBJECTS) $(SOURCE_CLUSTER_OBJECTS) $(TRANSLATION_CLUSTER_OBJECTS) $(FUNCTION_CLUSTER_OBJECTS) $(VARIABLE_CLUSTER_OBJECTS) $(TYPE_CLUSTER_OBJECTS) $(CONTRACT_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(BODY_CLUSTER_HEADERS) $(LANGUAGE_CLUSTER_HEADERS) $(OBSERVABILITY_CLUSTER_HEADERS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h error.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_language_handlers: $(OBJECT_DIR)/tests/test_language_handlers.o $(LANGUAGE_CLUSTER_OBJECTS) $(OBSERVABILITY_CLUSTER_OBJECTS) $(IDENTITY_CLUSTER_OBJECTS) $(DIAGNOSTICS_CLUSTER_OBJECTS) $(IPC_CLUSTER_OBJECTS) $(TIME_CLUSTER_OBJECTS) $(NETWORK_CLUSTER_OBJECTS) $(TRANSPORT_CLUSTER_OBJECTS) $(ALERTING_CLUSTER_OBJECTS) $(NUMERIC_CLUSTER_OBJECTS) $(FILES_CLUSTER_OBJECTS) $(SOURCE_CLUSTER_OBJECTS) $(TRANSLATION_CLUSTER_OBJECTS) $(FUNCTION_CLUSTER_OBJECTS) $(VARIABLE_CLUSTER_OBJECTS) $(TYPE_CLUSTER_OBJECTS) $(CONTRACT_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(LANGUAGE_CLUSTER_HEADERS) $(OBSERVABILITY_CLUSTER_HEADERS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(MEMORY_CLUSTER_OBJECTS) $(MEMORY_CLUSTER_HEADERS) $(OBJECT_DIR)/io.o io.h $(OBJECT_DIR)/speech.o speech.h $(OBJECT_DIR)/semantic_web.o semantic_web.h $(OBJECT_DIR)/knowledge_graph.o knowledge_graph.h $(OBJECT_DIR)/event_bus.o event_bus.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h error.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_observability_handlers: $(OBJECT_DIR)/tests/test_observability_handlers.o $(OBSERVABILITY_CLUSTER_OBJECTS) $(IDENTITY_CLUSTER_OBJECTS) $(DIAGNOSTICS_CLUSTER_OBJECTS) $(IPC_CLUSTER_OBJECTS) $(TIME_CLUSTER_OBJECTS) $(NETWORK_CLUSTER_OBJECTS) $(TRANSPORT_CLUSTER_OBJECTS) $(ALERTING_CLUSTER_OBJECTS) $(NUMERIC_CLUSTER_OBJECTS) $(FILES_CLUSTER_OBJECTS) $(SOURCE_CLUSTER_OBJECTS) $(TRANSLATION_CLUSTER_OBJECTS) $(FUNCTION_CLUSTER_OBJECTS) $(VARIABLE_CLUSTER_OBJECTS) $(TYPE_CLUSTER_OBJECTS) $(CONTRACT_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(OBSERVABILITY_CLUSTER_HEADERS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h error.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_identity_handlers: $(OBJECT_DIR)/tests/test_identity_handlers.o $(IDENTITY_CLUSTER_OBJECTS) $(DIAGNOSTICS_CLUSTER_OBJECTS) $(IPC_CLUSTER_OBJECTS) $(TIME_CLUSTER_OBJECTS) $(NETWORK_CLUSTER_OBJECTS) $(TRANSPORT_CLUSTER_OBJECTS) $(ALERTING_CLUSTER_OBJECTS) $(NUMERIC_CLUSTER_OBJECTS) $(FILES_CLUSTER_OBJECTS) $(SOURCE_CLUSTER_OBJECTS) $(TRANSLATION_CLUSTER_OBJECTS) $(FUNCTION_CLUSTER_OBJECTS) $(VARIABLE_CLUSTER_OBJECTS) $(TYPE_CLUSTER_OBJECTS) $(CONTRACT_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h error.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_diagnostics_handlers: $(OBJECT_DIR)/tests/test_diagnostics_handlers.o $(OBJECT_DIR)/logging.o $(DIAGNOSTICS_CLUSTER_OBJECTS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h error.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_ipc_handlers: $(OBJECT_DIR)/tests/test_ipc_handlers.o $(IPC_CLUSTER_OBJECTS) $(TIME_CLUSTER_OBJECTS) $(NETWORK_CLUSTER_OBJECTS) $(TRANSPORT_CLUSTER_OBJECTS) $(ALERTING_CLUSTER_OBJECTS) $(NUMERIC_CLUSTER_OBJECTS) $(FILES_CLUSTER_OBJECTS) $(SOURCE_CLUSTER_OBJECTS) $(TRANSLATION_CLUSTER_OBJECTS) $(FUNCTION_CLUSTER_OBJECTS) $(VARIABLE_CLUSTER_OBJECTS) $(TYPE_CLUSTER_OBJECTS) $(CONTRACT_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h error.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_learning_baseline: $(OBJECT_DIR)/tests/test_learning_baseline.o tests/learning_fixture.h $(OBJECT_DIR)/cognition.o cognition.h observation.h $(OBJECT_DIR)/attention.o attention.h $(OBJECT_DIR)/counter_factual.o counter_factual.h $(OBJECT_DIR)/curiosity.o curiosity.h $(OBJECT_DIR)/semantic_web.o semantic_web.h $(OBJECT_DIR)/memory.o memory.h $(OBJECT_DIR)/goal.o goal.h $(OBJECT_DIR)/harness.o $(OBJECT_DIR)/planning.o planning.h $(OBJECT_DIR)/semantic_web.o semantic_web.h $(OBJECT_DIR)/assembly.o $(OBJECT_DIR)/node_bus.o harness.h node_bus.h $(PERIPHERY_OBJECTS) $(PERIPHERY_HEADERS) $(MEMORY_CLUSTER_OBJECTS) $(AFFECT_CLUSTER_OBJECTS) $(VALUES_CLUSTER_OBJECTS) $(MIND_CLUSTER_OBJECTS) $(BODY_CLUSTER_OBJECTS) $(LANGUAGE_CLUSTER_OBJECTS) $(OBSERVABILITY_CLUSTER_OBJECTS) $(IDENTITY_CLUSTER_OBJECTS) $(DIAGNOSTICS_CLUSTER_OBJECTS) $(IPC_CLUSTER_OBJECTS) $(TIME_CLUSTER_OBJECTS) $(NETWORK_CLUSTER_OBJECTS) $(TRANSPORT_CLUSTER_OBJECTS) $(ALERTING_CLUSTER_OBJECTS) $(NUMERIC_CLUSTER_OBJECTS) $(FILES_CLUSTER_OBJECTS) $(SOURCE_CLUSTER_OBJECTS) $(TRANSLATION_CLUSTER_OBJECTS) $(FUNCTION_CLUSTER_OBJECTS) $(VARIABLE_CLUSTER_OBJECTS) $(TYPE_CLUSTER_OBJECTS) $(CONTRACT_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(INTERFACE_CLUSTER_OBJECTS) $(EVOLUTION_CLUSTER_OBJECTS) $(INTEGRITY_CLUSTER_OBJECTS) $(KERNEL_CLUSTER_OBJECTS) $(KNOWLEDGE_CLUSTER_OBJECTS) $(MEMORY_CLUSTER_HEADERS) $(AFFECT_CLUSTER_HEADERS) $(VALUES_CLUSTER_HEADERS) $(MIND_CLUSTER_HEADERS) $(BODY_CLUSTER_HEADERS) $(LANGUAGE_CLUSTER_HEADERS) $(OBSERVABILITY_CLUSTER_HEADERS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(INTERFACE_CLUSTER_HEADERS) $(EVOLUTION_CLUSTER_HEADERS) $(INTEGRITY_CLUSTER_HEADERS) $(KERNEL_CLUSTER_HEADERS) $(KNOWLEDGE_CLUSTER_HEADERS) $(OBJECT_DIR)/bus.o $(OBJECT_DIR)/interconnect.o $(OBJECT_DIR)/interconnect_bus.o $(OBJECT_DIR)/local_bus.o $(OBJECT_DIR)/fabric.o $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/sensors.o $(OBJECT_DIR)/sense.o $(OBJECT_DIR)/working_memory.o $(OBJECT_DIR)/router.o $(OBJECT_DIR)/event_bus.o $(OBJECT_DIR)/episodic_memory.o $(OBJECT_DIR)/accumulators.o $(OBJECT_DIR)/reasoning.o reasoning.h $(OBJECT_DIR)/knowledge_graph.o knowledge_graph.h $(OBJECT_DIR)/learning.o learning.h $(OBJECT_DIR)/learning_bridge.o learning_bridge.h $(OBJECT_DIR)/metacognition.o metacognition.h $(OBJECT_DIR)/calibration.o calibration.h error.h $(COGNITION_GATEWAY_OBJECTS) $(COGNITION_GATEWAY_HEADERS) $(OBJECT_DIR)/arch.o $(OBJECT_DIR)/learning_persistence.o $(OBJECT_DIR)/sha256.o $(ENVIRONMENT_CLUSTER_OBJECTS) $(ENVIRONMENT_CLUSTER_HEADERS) $(OBJECT_DIR)/perception_fusion.o $(OBJECT_DIR)/action_selection.o $(OBJECT_DIR)/ttc.o ttc.h $(OBJECT_DIR)/causal_discovery.o causal_discovery.h $(OBJECT_DIR)/cognition_focus.o $(OBJECT_DIR)/knowledge_base.o $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o $(OBJECT_DIR)/sensor_grounding.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_learning_loop: $(OBJECT_DIR)/tests/test_learning_loop.o tests/learning_fixture.h $(OBJECT_DIR)/cognition.o cognition.h observation.h $(OBJECT_DIR)/attention.o attention.h $(OBJECT_DIR)/counter_factual.o counter_factual.h $(OBJECT_DIR)/curiosity.o curiosity.h $(OBJECT_DIR)/semantic_web.o semantic_web.h $(OBJECT_DIR)/memory.o memory.h $(OBJECT_DIR)/goal.o goal.h $(OBJECT_DIR)/harness.o $(OBJECT_DIR)/planning.o planning.h $(OBJECT_DIR)/semantic_web.o semantic_web.h $(OBJECT_DIR)/assembly.o $(OBJECT_DIR)/node_bus.o harness.h node_bus.h $(PERIPHERY_OBJECTS) $(PERIPHERY_HEADERS) $(MEMORY_CLUSTER_OBJECTS) $(AFFECT_CLUSTER_OBJECTS) $(VALUES_CLUSTER_OBJECTS) $(MIND_CLUSTER_OBJECTS) $(BODY_CLUSTER_OBJECTS) $(LANGUAGE_CLUSTER_OBJECTS) $(OBSERVABILITY_CLUSTER_OBJECTS) $(IDENTITY_CLUSTER_OBJECTS) $(DIAGNOSTICS_CLUSTER_OBJECTS) $(IPC_CLUSTER_OBJECTS) $(TIME_CLUSTER_OBJECTS) $(NETWORK_CLUSTER_OBJECTS) $(TRANSPORT_CLUSTER_OBJECTS) $(ALERTING_CLUSTER_OBJECTS) $(NUMERIC_CLUSTER_OBJECTS) $(FILES_CLUSTER_OBJECTS) $(SOURCE_CLUSTER_OBJECTS) $(TRANSLATION_CLUSTER_OBJECTS) $(FUNCTION_CLUSTER_OBJECTS) $(VARIABLE_CLUSTER_OBJECTS) $(TYPE_CLUSTER_OBJECTS) $(CONTRACT_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(INTERFACE_CLUSTER_OBJECTS) $(EVOLUTION_CLUSTER_OBJECTS) $(INTEGRITY_CLUSTER_OBJECTS) $(KERNEL_CLUSTER_OBJECTS) $(KNOWLEDGE_CLUSTER_OBJECTS) $(MEMORY_CLUSTER_HEADERS) $(AFFECT_CLUSTER_HEADERS) $(VALUES_CLUSTER_HEADERS) $(MIND_CLUSTER_HEADERS) $(BODY_CLUSTER_HEADERS) $(LANGUAGE_CLUSTER_HEADERS) $(OBSERVABILITY_CLUSTER_HEADERS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(INTERFACE_CLUSTER_HEADERS) $(EVOLUTION_CLUSTER_HEADERS) $(INTEGRITY_CLUSTER_HEADERS) $(KERNEL_CLUSTER_HEADERS) $(KNOWLEDGE_CLUSTER_HEADERS) $(OBJECT_DIR)/bus.o $(OBJECT_DIR)/interconnect.o $(OBJECT_DIR)/interconnect_bus.o $(OBJECT_DIR)/local_bus.o $(OBJECT_DIR)/fabric.o $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/sensors.o $(OBJECT_DIR)/sense.o $(OBJECT_DIR)/working_memory.o $(OBJECT_DIR)/router.o $(OBJECT_DIR)/event_bus.o $(OBJECT_DIR)/episodic_memory.o $(OBJECT_DIR)/accumulators.o $(OBJECT_DIR)/reasoning.o reasoning.h $(OBJECT_DIR)/knowledge_graph.o knowledge_graph.h $(OBJECT_DIR)/learning.o learning.h $(OBJECT_DIR)/learning_bridge.o learning_bridge.h $(OBJECT_DIR)/metacognition.o metacognition.h $(OBJECT_DIR)/calibration.o calibration.h error.h $(COGNITION_GATEWAY_OBJECTS) $(COGNITION_GATEWAY_HEADERS) $(OBJECT_DIR)/arch.o $(OBJECT_DIR)/learning_persistence.o $(OBJECT_DIR)/sha256.o $(ENVIRONMENT_CLUSTER_OBJECTS) $(ENVIRONMENT_CLUSTER_HEADERS) $(OBJECT_DIR)/perception_fusion.o $(OBJECT_DIR)/action_selection.o $(OBJECT_DIR)/ttc.o ttc.h $(OBJECT_DIR)/causal_discovery.o causal_discovery.h $(OBJECT_DIR)/cognition_focus.o $(OBJECT_DIR)/knowledge_base.o $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o $(OBJECT_DIR)/sensor_grounding.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_learning_store: $(OBJECT_DIR)/tests/test_learning_store.o tests/learning_fixture.h $(OBJECT_DIR)/cognition.o cognition.h observation.h $(OBJECT_DIR)/attention.o attention.h $(OBJECT_DIR)/counter_factual.o counter_factual.h $(OBJECT_DIR)/curiosity.o curiosity.h $(OBJECT_DIR)/semantic_web.o semantic_web.h $(OBJECT_DIR)/memory.o memory.h $(OBJECT_DIR)/goal.o goal.h $(OBJECT_DIR)/harness.o $(OBJECT_DIR)/planning.o planning.h $(OBJECT_DIR)/semantic_web.o semantic_web.h $(OBJECT_DIR)/assembly.o $(OBJECT_DIR)/node_bus.o harness.h node_bus.h $(PERIPHERY_OBJECTS) $(PERIPHERY_HEADERS) $(MEMORY_CLUSTER_OBJECTS) $(AFFECT_CLUSTER_OBJECTS) $(VALUES_CLUSTER_OBJECTS) $(MIND_CLUSTER_OBJECTS) $(BODY_CLUSTER_OBJECTS) $(LANGUAGE_CLUSTER_OBJECTS) $(OBSERVABILITY_CLUSTER_OBJECTS) $(IDENTITY_CLUSTER_OBJECTS) $(DIAGNOSTICS_CLUSTER_OBJECTS) $(IPC_CLUSTER_OBJECTS) $(TIME_CLUSTER_OBJECTS) $(NETWORK_CLUSTER_OBJECTS) $(TRANSPORT_CLUSTER_OBJECTS) $(ALERTING_CLUSTER_OBJECTS) $(NUMERIC_CLUSTER_OBJECTS) $(FILES_CLUSTER_OBJECTS) $(SOURCE_CLUSTER_OBJECTS) $(TRANSLATION_CLUSTER_OBJECTS) $(FUNCTION_CLUSTER_OBJECTS) $(VARIABLE_CLUSTER_OBJECTS) $(TYPE_CLUSTER_OBJECTS) $(CONTRACT_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(INTERFACE_CLUSTER_OBJECTS) $(EVOLUTION_CLUSTER_OBJECTS) $(INTEGRITY_CLUSTER_OBJECTS) $(KERNEL_CLUSTER_OBJECTS) $(KNOWLEDGE_CLUSTER_OBJECTS) $(MEMORY_CLUSTER_HEADERS) $(AFFECT_CLUSTER_HEADERS) $(VALUES_CLUSTER_HEADERS) $(MIND_CLUSTER_HEADERS) $(BODY_CLUSTER_HEADERS) $(LANGUAGE_CLUSTER_HEADERS) $(OBSERVABILITY_CLUSTER_HEADERS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(INTERFACE_CLUSTER_HEADERS) $(EVOLUTION_CLUSTER_HEADERS) $(INTEGRITY_CLUSTER_HEADERS) $(KERNEL_CLUSTER_HEADERS) $(KNOWLEDGE_CLUSTER_HEADERS) $(OBJECT_DIR)/bus.o $(OBJECT_DIR)/interconnect.o $(OBJECT_DIR)/interconnect_bus.o $(OBJECT_DIR)/local_bus.o $(OBJECT_DIR)/fabric.o $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/sensors.o $(OBJECT_DIR)/sense.o $(OBJECT_DIR)/working_memory.o $(OBJECT_DIR)/router.o $(OBJECT_DIR)/event_bus.o $(OBJECT_DIR)/episodic_memory.o $(OBJECT_DIR)/accumulators.o $(OBJECT_DIR)/reasoning.o reasoning.h $(OBJECT_DIR)/knowledge_graph.o knowledge_graph.h $(OBJECT_DIR)/learning.o learning.h $(OBJECT_DIR)/learning_persistence.o $(OBJECT_DIR)/sha256.o learning_persistence.h $(OBJECT_DIR)/learning_bridge.o learning_bridge.h $(OBJECT_DIR)/metacognition.o metacognition.h $(OBJECT_DIR)/calibration.o calibration.h error.h $(COGNITION_GATEWAY_OBJECTS) $(COGNITION_GATEWAY_HEADERS) $(OBJECT_DIR)/arch.o $(ENVIRONMENT_CLUSTER_OBJECTS) $(ENVIRONMENT_CLUSTER_HEADERS) $(OBJECT_DIR)/perception_fusion.o $(OBJECT_DIR)/action_selection.o $(OBJECT_DIR)/ttc.o ttc.h $(OBJECT_DIR)/causal_discovery.o causal_discovery.h $(OBJECT_DIR)/cognition_focus.o $(OBJECT_DIR)/knowledge_base.o $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o $(OBJECT_DIR)/sensor_grounding.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

$(TEST_SMOKE_BIN): $(OBJECT_DIR)/tests/test_smoke.o module_registry.h x_macros.h | $(TARGET)
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@

tests/test_homeostasis_watchdog: $(OBJECT_DIR)/tests/test_homeostasis_watchdog.o $(OBJECT_DIR)/homeostasis_regulation.o $(OBJECT_DIR)/watchdog_monitor.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o homeostasis_regulation.h watchdog_monitor.h module.h context.h port.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_device_embodiment: $(OBJECT_DIR)/tests/test_device_embodiment.o $(OBJECT_DIR)/device_probe.o $(OBJECT_DIR)/device_backend_video.o $(OBJECT_DIR)/embodiment_interface.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o device_probe.h device_backend_video.h embodiment_interface.h module.h context.h port.h error.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_resource_modules: $(OBJECT_DIR)/tests/test_resource_modules.o $(OBJECT_DIR)/resource_governor.o resource_governor.h $(OBJECT_DIR)/checked_allocation.o checked_allocation.h checked_alloc.h $(OBJECT_DIR)/resource_budget.o resource_budget.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_perception_fusion_action_selection: $(OBJECT_DIR)/tests/test_perception_fusion_action_selection.o $(OBJECT_DIR)/perception_fusion.o perception_fusion.h $(OBJECT_DIR)/action_selection.o action_selection.h $(OBJECT_DIR)/module.o module.h port.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_active_learning: $(OBJECT_DIR)/tests/test_active_learning.o $(OBJECT_DIR)/active_learning.o $(OBJECT_DIR)/experiment_runner.o $(OBJECT_DIR)/experiments.o $(OBJECT_DIR)/curiosity.o $(OBJECT_DIR)/semantic_web.o $(KG_CORE_OBJECT) $(OBJECT_DIR)/learning.o $(OBJECT_DIR)/learning_persistence.o $(OBJECT_DIR)/sha256.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/clock.o active_learning.h clock.h experiment_runner.h experiments.h curiosity.h semantic_web.h knowledge_graph.h learning.h learning_persistence.h module.h context.h port.h tests/kg_seed_accepted.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_environment_tool_use: $(OBJECT_DIR)/tests/test_environment_tool_use.o $(OBJECT_DIR)/environment_interface.o $(OBJECT_DIR)/tool_use.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o environment_interface.h tool_use.h module.h context.h error.h port.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_reactor_bus_dispatch: $(OBJECT_DIR)/tests/test_reactor_bus_dispatch.o $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/router.o kernel.h scheduler.h reactor.h timer.h clock.h module.h context.h port.h router.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_emergence_rsi: $(OBJECT_DIR)/tests/test_emergence_rsi.o $(OBJECT_DIR)/emergence_rsi.o emergence_rsi.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_emergence_caller: $(OBJECT_DIR)/tests/test_emergence_caller.o $(OBJECT_DIR)/emergence_caller.o emergence_caller.h $(OBJECT_DIR)/emergence_rsi.o emergence_rsi.h $(OBJECT_DIR)/rsi_loop.o rsi_loop.h $(OBJECT_DIR)/sha256.o sha256.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_emergence_yield: $(OBJECT_DIR)/tests/test_emergence_yield.o $(OBJECT_DIR)/emergence_yield.o emergence_yield.h $(OBJECT_DIR)/emergence_population.o emergence_population.h $(OBJECT_DIR)/emergence_rsi.o emergence_rsi.h $(OBJECT_DIR)/assembly.o assembly.h $(OBJECT_DIR)/router.o router.h $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o module.h context.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_emergence_population: $(OBJECT_DIR)/tests/test_emergence_population.o $(OBJECT_DIR)/emergence_population.o emergence_population.h $(OBJECT_DIR)/emergence_rsi.o emergence_rsi.h $(OBJECT_DIR)/assembly.o assembly.h $(OBJECT_DIR)/router.o router.h $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o module.h context.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_rsi_closed_loop: $(OBJECT_DIR)/tests/test_rsi_closed_loop.o $(OBJECT_DIR)/rsi_closed_loop.o rsi_closed_loop.h $(OBJECT_DIR)/rsi_exec.o rsi_exec.h $(OBJECT_DIR)/rsi_loop.o rsi_loop.h $(OBJECT_DIR)/rsi_selfmod.o rsi_selfmod.h $(OBJECT_DIR)/os_sandbox.o os_sandbox.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_rsi_cycle_cli: $(OBJECT_DIR)/tests/test_rsi_cycle_cli.o $(OBJECT_DIR)/rsi_cycle_cli.o rsi_cycle_cli.h $(OBJECT_DIR)/rsi_closed_loop.o rsi_closed_loop.h $(OBJECT_DIR)/rsi_exec.o rsi_exec.h $(OBJECT_DIR)/rsi_loop.o rsi_loop.h $(OBJECT_DIR)/rsi_selfmod.o rsi_selfmod.h $(OBJECT_DIR)/os_sandbox.o os_sandbox.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_rsi_build: $(OBJECT_DIR)/tests/test_rsi_build.o $(OBJECT_DIR)/rsi_build.o rsi_build.h $(OBJECT_DIR)/os_sandbox.o os_sandbox.h $(OBJECT_DIR)/sha256.o sha256.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

check-source-manifest:
	python3 build_support/check_source_manifest.py

check-self-containment:
	python3 build_support/check_self_containment.py

# clean removes build products only; persistent application state
# (state.kb, *.dat, agi_log.txt) is preserved. Use clean-state to
# delete persisted state explicitly.
clean:
	rm -f $(TARGET) agi.exe $(TEST_BINS) tests/test_dynload_plugin.so $(TEST_SMOKE_BIN) tests/test_pqc_quic_tls tests/test_pqc_quic_transport tests/test_pqc_identity_policy tests/test_pqc_replay_window
	rm -rf build

clean-state:
	rm -f state.kb cognition.dat ltm.dat agi_log.txt agi_backup.dat knowledge.dat semantic_web.dat memory.dat wm.dat episodes.dat counterfactuals.dat knowledge_graph.dat learning.dat calibration.dat agi_plan.dat

tests/test_pqc_identity_policy: $(OBJECT_DIR)/tests/test_pqc_identity_policy.o $(OBJECT_DIR)/security/pqc_identity_policy.o security/pqc_identity_policy.h interconnect_wire.h port.h security/pqc_identity_policy.c
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $$(pkg-config --cflags --libs openssl)

# Portable wire codec and real UDP loopback provider test.
tests/test_ethernet_udp: $(OBJECT_DIR)/tests/test_ethernet_udp.o $(OBJECT_DIR)/ethernet_udp.o $(OBJECT_DIR)/interconnect_wire.o $(OBJECT_DIR)/interconnect.o $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/router.o ethernet_udp.h interconnect_wire.h interconnect.h port.h kernel.h error.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

# Optional PQC/QUIC TLS policy test. Requires OpenSSL 3.5+ (native QUIC API).
test-pqc: tests/test_pqc_quic_tls tests/test_pqc_quic_transport tests/test_pqc_identity_policy tests/test_pqc_replay_window
	sh tests/test_pqc_quic_tls.sh ./tests/test_pqc_quic_tls
	./tests/test_pqc_replay_window
	sh tests/test_pqc_quic_transport.sh ./tests/test_pqc_quic_transport ./tests/test_pqc_identity_policy

tests/test_pqc_quic_tls: $(OBJECT_DIR)/tests/test_pqc_quic_tls.o $(OBJECT_DIR)/security/pqc_quic_tls.o security/pqc_quic_tls.h security/pqc_quic_tls.c
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $$(pkg-config --cflags --libs openssl)

tests/test_pqc_quic_transport: $(OBJECT_DIR)/tests/test_pqc_quic_transport.o $(OBJECT_DIR)/security/pqc_quic_transport.o security/pqc_quic_transport.h $(OBJECT_DIR)/security/pqc_quic_tls.o security/pqc_quic_tls.h $(OBJECT_DIR)/security/pqc_replay_window.o security/pqc_replay_window.h $(OBJECT_DIR)/security/pqc_action_gateway_adapter.o security/pqc_action_gateway_adapter.h $(OBJECT_DIR)/security/pqc_identity_policy.o security/pqc_identity_policy.h $(OBJECT_DIR)/action_gateway.o action_gateway.h $(OBJECT_DIR)/idempotency_store.o idempotency_store.h $(OBJECT_DIR)/durable_journal.o durable_journal.h $(OBJECT_DIR)/permission_manager.o permission_manager.h $(OBJECT_DIR)/sandbox.o sandbox.h $(OBJECT_DIR)/approval_manager.o approval_manager.h $(OBJECT_DIR)/circuit_breaker.o circuit_breaker.h $(OBJECT_DIR)/rate_limiter.o rate_limiter.h $(OBJECT_DIR)/trace_context.o trace_context.h $(OBJECT_DIR)/interconnect_wire.o interconnect_wire.h security/pqc_quic_transport.c security/pqc_quic_tls.c security/pqc_replay_window.c security/pqc_action_gateway_adapter.c security/pqc_identity_policy.c
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(shell pkg-config --cflags --libs openssl) -pthread -lm

tests/test_pqc_replay_window: $(OBJECT_DIR)/tests/test_pqc_replay_window.o $(OBJECT_DIR)/security/pqc_replay_window.o security/pqc_replay_window.h $(OBJECT_DIR)/security/pqc_identity_policy.o security/pqc_identity_policy.h $(OBJECT_DIR)/interconnect_wire.o interconnect_wire.h security/pqc_replay_window.c security/pqc_identity_policy.c
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(shell pkg-config --cflags --libs openssl) -pthread
tests/test_time_handlers: $(OBJECT_DIR)/tests/test_time_handlers.o $(TIME_CLUSTER_OBJECTS) $(TIME_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h error.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_network_handlers: $(OBJECT_DIR)/tests/test_network_handlers.o $(NETWORK_CLUSTER_OBJECTS) $(NETWORK_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h error.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_transport_handlers: $(OBJECT_DIR)/tests/test_transport_handlers.o $(TRANSPORT_CLUSTER_OBJECTS) $(ALERTING_CLUSTER_OBJECTS) $(NUMERIC_CLUSTER_OBJECTS) $(FILES_CLUSTER_OBJECTS) $(SOURCE_CLUSTER_OBJECTS) $(TRANSLATION_CLUSTER_OBJECTS) $(FUNCTION_CLUSTER_OBJECTS) $(VARIABLE_CLUSTER_OBJECTS) $(TYPE_CLUSTER_OBJECTS) $(CONTRACT_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h error.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_alerting_handlers: $(OBJECT_DIR)/tests/test_alerting_handlers.o $(ALERTING_CLUSTER_OBJECTS) $(NUMERIC_CLUSTER_OBJECTS) $(FILES_CLUSTER_OBJECTS) $(SOURCE_CLUSTER_OBJECTS) $(TRANSLATION_CLUSTER_OBJECTS) $(FUNCTION_CLUSTER_OBJECTS) $(VARIABLE_CLUSTER_OBJECTS) $(TYPE_CLUSTER_OBJECTS) $(CONTRACT_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_numeric_handlers: $(OBJECT_DIR)/tests/test_numeric_handlers.o $(NUMERIC_CLUSTER_OBJECTS) $(FILES_CLUSTER_OBJECTS) $(SOURCE_CLUSTER_OBJECTS) $(TRANSLATION_CLUSTER_OBJECTS) $(FUNCTION_CLUSTER_OBJECTS) $(VARIABLE_CLUSTER_OBJECTS) $(TYPE_CLUSTER_OBJECTS) $(CONTRACT_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_files_handlers: $(OBJECT_DIR)/tests/test_files_handlers.o $(FILES_CLUSTER_OBJECTS) $(SOURCE_CLUSTER_OBJECTS) $(TRANSLATION_CLUSTER_OBJECTS) $(FUNCTION_CLUSTER_OBJECTS) $(VARIABLE_CLUSTER_OBJECTS) $(TYPE_CLUSTER_OBJECTS) $(CONTRACT_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_source_handlers: $(OBJECT_DIR)/tests/test_source_handlers.o $(SOURCE_CLUSTER_OBJECTS) $(TRANSLATION_CLUSTER_OBJECTS) $(FUNCTION_CLUSTER_OBJECTS) $(VARIABLE_CLUSTER_OBJECTS) $(TYPE_CLUSTER_OBJECTS) $(CONTRACT_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_translation_handlers: $(OBJECT_DIR)/tests/test_translation_handlers.o $(TRANSLATION_CLUSTER_OBJECTS) $(FUNCTION_CLUSTER_OBJECTS) $(VARIABLE_CLUSTER_OBJECTS) $(TYPE_CLUSTER_OBJECTS) $(CONTRACT_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_function_handlers: $(OBJECT_DIR)/tests/test_function_handlers.o $(FUNCTION_CLUSTER_OBJECTS) $(VARIABLE_CLUSTER_OBJECTS) $(TYPE_CLUSTER_OBJECTS) $(CONTRACT_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_variable_handlers: $(OBJECT_DIR)/tests/test_variable_handlers.o $(VARIABLE_CLUSTER_OBJECTS) $(TYPE_CLUSTER_OBJECTS) $(CONTRACT_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_type_handlers: $(OBJECT_DIR)/tests/test_type_handlers.o $(TYPE_CLUSTER_OBJECTS) $(CONTRACT_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_contract_handlers: $(OBJECT_DIR)/tests/test_contract_handlers.o $(CONTRACT_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_change_handlers: $(OBJECT_DIR)/tests/test_change_handlers.o $(CHANGE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_build_handlers: $(OBJECT_DIR)/tests/test_build_handlers.o $(BUILD_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_lexical_handlers: $(OBJECT_DIR)/tests/test_lexical_handlers.o $(LEXICAL_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_layout_handlers: $(OBJECT_DIR)/tests/test_layout_handlers.o $(LAYOUT_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_representation_handlers: $(OBJECT_DIR)/tests/test_representation_handlers.o $(REPRESENTATION_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(REPRESENTATION_CLUSTER_HEADERS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_attribute_handlers: $(OBJECT_DIR)/tests/test_attribute_handlers.o $(ATTRIBUTE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(ATTRIBUTE_CLUSTER_HEADERS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_registry_handlers: $(OBJECT_DIR)/tests/test_registry_handlers.o $(REGISTRY_CLUSTER_OBJECTS) $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(REGISTRY_CLUSTER_HEADERS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_action_handlers: $(OBJECT_DIR)/tests/test_action_handlers.o $(ACTION_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(ACTION_CLUSTER_HEADERS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_channel_handlers: $(OBJECT_DIR)/tests/test_channel_handlers.o $(CHANNEL_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_OBJECTS) $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(CHANNEL_CLUSTER_HEADERS) $(PRIMITIVE_CLUSTER_HEADERS) $(XMACRO_CLUSTER_HEADERS) $(STRUCTURE_CLUSTER_HEADERS) $(GROWTH_CLUSTER_HEADERS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_primitive_handlers: $(OBJECT_DIR)/tests/test_primitive_handlers.o $(PRIMITIVE_CLUSTER_OBJECTS) $(PRIMITIVE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_xmacro_handlers: $(OBJECT_DIR)/tests/test_xmacro_handlers.o $(XMACRO_CLUSTER_OBJECTS) $(XMACRO_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_structure_handlers: $(OBJECT_DIR)/tests/test_structure_handlers.o $(STRUCTURE_CLUSTER_OBJECTS) $(STRUCTURE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_growth_handlers: $(OBJECT_DIR)/tests/test_growth_handlers.o $(GROWTH_CLUSTER_OBJECTS) $(GROWTH_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_model_handlers: $(OBJECT_DIR)/tests/test_model_handlers.o $(MODEL_CLUSTER_OBJECTS) $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(MODEL_CLUSTER_HEADERS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_metacode_handlers: $(OBJECT_DIR)/tests/test_metacode_handlers.o $(METACODE_CLUSTER_OBJECTS) $(SUBSTRATE_CLUSTER_OBJECTS) $(METACODE_CLUSTER_HEADERS) $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_substrate_handlers: $(OBJECT_DIR)/tests/test_substrate_handlers.o $(SUBSTRATE_CLUSTER_OBJECTS) $(OBJECT_DIR)/counter_factual.o $(SUBSTRATE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_interface_handlers: $(OBJECT_DIR)/tests/test_interface_handlers.o $(INTERFACE_CLUSTER_OBJECTS) $(INTERFACE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h cognition.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_evolution_handlers: $(OBJECT_DIR)/tests/test_evolution_handlers.o $(OBJECT_DIR)/ai.o $(EVOLUTION_CLUSTER_OBJECTS) $(EVOLUTION_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_integrity_handlers: $(OBJECT_DIR)/tests/test_integrity_handlers.o $(OBJECT_DIR)/identity.o $(OBJECT_DIR)/metacognition.o $(OBJECT_DIR)/calibration.o $(INTEGRITY_CLUSTER_OBJECTS) $(INTEGRITY_CLUSTER_HEADERS) $(OBJECT_DIR)/ai.o $(OBJECT_DIR)/knowledge.o $(KG_CORE_OBJECT) $(OBJECT_DIR)/memory.o $(OBJECT_DIR)/language.o $(OBJECT_DIR)/accumulators.o $(OBJECT_DIR)/arch.o $(OBJECT_DIR)/learning.o $(OBJECT_DIR)/learning_persistence.o $(OBJECT_DIR)/sha256.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/curiosity.o curiosity.h semantic_web.h $(OBJECT_DIR)/ttc.o ttc.h $(OBJECT_DIR)/causal_discovery.o causal_discovery.h $(OBJECT_DIR)/reasoning.o reasoning.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_kernel_handlers: $(OBJECT_DIR)/tests/test_kernel_handlers.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/router.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/accumulators.o $(OBJECT_DIR)/modules.o $(OBJECT_DIR)/x_macros.o $(OBJECT_DIR)/tests.o $(KERNEL_CLUSTER_HEADERS) $(OBJECT_DIR)/capabilities.o $(OBJECT_DIR)/registry.o $(OBJECT_DIR)/test.o $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/error.o $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_knowledge_handlers: $(OBJECT_DIR)/tests/test_knowledge_handlers.o $(OBJECT_DIR)/knowledge.o $(OBJECT_DIR)/knowledge_graph.o $(OBJECT_DIR)/learning.o $(OBJECT_DIR)/learn.o $(KNOWLEDGE_CLUSTER_HEADERS) $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(ENVIRONMENT_CLUSTER_HEADERS) $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

check-test-bins:
	python3 build_support/check_test_bins.py

check-no-strcpy:
	python3 build_support/check_no_strcpy.py

check-no-unbounded-string:
	python3 build_support/check_no_unbounded_string.py

check-format-hygiene:
	python3 build_support/check_format_hygiene.py

check-docs-freshness:
	python3 build_support/check_docs_freshness.py

tests/test_memory_consolidation: $(OBJECT_DIR)/tests/test_memory_consolidation.o $(OBJECT_DIR)/memory_consolidation.o memory_consolidation.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_safe_strcpy: $(OBJECT_DIR)/tests/test_safe_strcpy.o $(OBJECT_DIR)/shell.o shell.h memory_safety.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/context.o context.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_strcpy_tranche2: $(OBJECT_DIR)/tests/test_strcpy_tranche2.o $(OBJECT_DIR)/localization.o localization.h $(OBJECT_DIR)/faith.o faith.h memory_safety.h $(OBJECT_DIR)/module.o module.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_strcpy_tranche3: $(OBJECT_DIR)/tests/test_strcpy_tranche3.o $(OBJECT_DIR)/variable.o variable.h $(OBJECT_DIR)/contract.o contract.h $(OBJECT_DIR)/programming.o programming.h $(OBJECT_DIR)/macro.o macro.h memory_safety.h $(OBJECT_DIR)/module.o module.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_strcpy_tranche10: $(OBJECT_DIR)/tests/test_strcpy_tranche10.o $(OBJECT_DIR)/names.o $(OBJECT_DIR)/telemetry.o $(OBJECT_DIR)/id.o $(OBJECT_DIR)/weak.o $(OBJECT_DIR)/case_range.o $(OBJECT_DIR)/consciousness.o names.h telemetry.h id.h weak.h case_range.h consciousness.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/port.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/clock.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_strcat_sprintf: $(OBJECT_DIR)/tests/test_strcat_sprintf.o $(OBJECT_DIR)/semantics.o semantics.h $(OBJECT_DIR)/semantic.o semantic.h $(OBJECT_DIR)/semantic_web.o semantic_web.h $(KG_CORE_OBJECT) knowledge_graph.h $(OBJECT_DIR)/ecc.o ecc.h memory_safety.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

# Handler/frontier/batch test rules converted to object style in mega-refresh.
tests/test_reply_correlation: $(OBJECT_DIR)/tests/test_reply_correlation.o $(OBJECT_DIR)/goal.o goal.h $(OBJECT_DIR)/io.o io.h $(OBJECT_DIR)/safety.o safety.h $(OBJECT_DIR)/speech.o speech.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h protocols.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h cognition.h $(OBJECT_DIR)/sensors.o $(OBJECT_DIR)/sense.o $(OBJECT_DIR)/accumulators.o $(OBJECT_DIR)/planning.o $(OBJECT_DIR)/evaluator.o $(OBJECT_DIR)/autonomous.o $(OBJECT_DIR)/drive.o $(OBJECT_DIR)/aspirations.o $(OBJECT_DIR)/history.o $(OBJECT_DIR)/notes.o $(OBJECT_DIR)/brain.o $(OBJECT_DIR)/vitals.o $(MEMORY_CLUSTER_OBJECTS) $(MEMORY_CLUSTER_HEADERS) $(OBJECT_DIR)/semantic_web.o $(OBJECT_DIR)/knowledge_graph.o $(OBJECT_DIR)/event_bus.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_supporting_handlers: $(OBJECT_DIR)/tests/test_supporting_handlers.o $(OBJECT_DIR)/capabilities.o capabilities.h $(OBJECT_DIR)/registry.o registry.h $(OBJECT_DIR)/theory_of_mind.o theory_of_mind.h $(OBJECT_DIR)/world_model.o world_model.h $(OBJECT_DIR)/error.o error.h $(OBJECT_DIR)/errors.o errors.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o $(OBJECT_DIR)/node_bus.o $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o $(OBJECT_DIR)/knowledge_base.o knowledge_base.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_chain_search: $(OBJECT_DIR)/tests/test_chain_search.o tests/kg_seed_accepted.h $(OBJECT_DIR)/chain_search.o chain_search.h $(OBJECT_DIR)/reasoning.o reasoning.h $(KG_CORE_OBJECT) knowledge_graph.h module.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_population_archive: $(OBJECT_DIR)/tests/test_population_archive.o $(OBJECT_DIR)/population_archive.o population_archive.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_spec_check: $(OBJECT_DIR)/tests/test_spec_check.o $(OBJECT_DIR)/spec_check.o spec_check.h $(OBJECT_DIR)/code_generation.o $(OBJECT_DIR)/accumulators.o $(OBJECT_DIR)/arch.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(KG_CORE_OBJECT) $(OBJECT_DIR)/rsi_loop.o rsi_loop.h code_generation.h accumulators.h arch.h clock.h port.h module.h context.h error.h knowledge_graph.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_formal_invariants: $(OBJECT_DIR)/tests/test_formal_invariants.o $(OBJECT_DIR)/formal_invariants.o formal_invariants.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/rsi_loop.o rsi_loop.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_agent_card: $(OBJECT_DIR)/tests/test_agent_card.o $(OBJECT_DIR)/agent_card.o agent_card.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_spike_population: $(OBJECT_DIR)/tests/test_spike_population.o $(OBJECT_DIR)/spike_population.o spike_population.h $(OBJECT_DIR)/neuron.o neuron.h $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_identity_time_handlers: $(OBJECT_DIR)/tests/test_identity_time_handlers.o $(OBJECT_DIR)/identity.o $(OBJECT_DIR)/time_module.o $(OBJECT_DIR)/ai.o $(OBJECT_DIR)/date.o $(OBJECT_DIR)/id.o $(OBJECT_DIR)/identification.o $(OBJECT_DIR)/link.o $(OBJECT_DIR)/pipes.o $(OBJECT_DIR)/sense.o $(OBJECT_DIR)/spatial.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/clock.o identity.h time_module.h ai.h date.h id.h identification.h link.h pipes.h sense.h spatial.h module.h port.h context.h clock.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_continual_eval: $(OBJECT_DIR)/tests/test_continual_eval.o $(OBJECT_DIR)/continual_eval.o continual_eval.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_substrate_callers: $(OBJECT_DIR)/tests/test_substrate_callers.o $(OBJECT_DIR)/substrate_callers.o substrate_callers.h $(OBJECT_DIR)/hypothesis_engine.o hypothesis_engine.h $(OBJECT_DIR)/learning_evaluator.o learning_evaluator.h $(OBJECT_DIR)/runtime_orchestrator.o runtime_orchestrator.h $(OBJECT_DIR)/reflexes.o reflexes.h memory_safety.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_module_command: $(OBJECT_DIR)/tests/test_module_command.o $(OBJECT_DIR)/module_command.o module_command.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/working_memory.o $(OBJECT_DIR)/router.o $(OBJECT_DIR)/event_bus.o $(OBJECT_DIR)/episodic_memory.o $(OBJECT_DIR)/accumulators.o kernel.h scheduler.h reactor.h timer.h clock.h module.h context.h port.h working_memory.h router.h event_bus.h episodic_memory.h protocols.h accumulators.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_server_transport_callers: $(OBJECT_DIR)/tests/test_server_transport_callers.o $(OBJECT_DIR)/module_server.o module_server.h $(OBJECT_DIR)/ethernet_udp.o ethernet_udp.h $(OBJECT_DIR)/interconnect_wire.o $(OBJECT_DIR)/interconnect.o $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/router.o interconnect_wire.h interconnect.h port.h kernel.h error.h module_registry.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_supporting7_handlers: $(OBJECT_DIR)/tests/test_supporting7_handlers.o $(OBJECT_DIR)/counter_factual.o counter_factual.h $(OBJECT_DIR)/evolve.o evolve.h $(OBJECT_DIR)/self_improvement.o self_improvement_proposal.h $(OBJECT_DIR)/programming.o programming.h $(OBJECT_DIR)/macro.o macro.h $(OBJECT_DIR)/test.o test.h $(OBJECT_DIR)/module.o module.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_eval_corpus: $(OBJECT_DIR)/tests/test_eval_corpus.o $(OBJECT_DIR)/eval_corpus.o eval_corpus.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_eval_evolution: $(OBJECT_DIR)/tests/test_eval_evolution.o $(OBJECT_DIR)/eval_evolution.o eval_evolution.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_cognition_focus: $(OBJECT_DIR)/tests/test_cognition_focus.o $(OBJECT_DIR)/cognition_focus.o cognition_focus.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_external_agent: $(OBJECT_DIR)/tests/test_external_agent.o $(OBJECT_DIR)/external_agent.o external_agent.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_plan_tree: $(OBJECT_DIR)/tests/test_plan_tree.o $(OBJECT_DIR)/plan_tree.o plan_tree.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_language_grounding: $(OBJECT_DIR)/tests/test_language_grounding.o $(OBJECT_DIR)/language_grounding.o language_grounding.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_math_bedrock: $(OBJECT_DIR)/tests/test_math_bedrock.o $(OBJECT_DIR)/math_bedrock.o math_bedrock.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_symmetry_fractal: $(OBJECT_DIR)/tests/test_symmetry_fractal.o $(OBJECT_DIR)/symmetry_fractal.o symmetry_fractal.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_empathy_response: $(OBJECT_DIR)/tests/test_empathy_response.o $(OBJECT_DIR)/empathy_response.o empathy_response.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_observability: $(OBJECT_DIR)/tests/test_observability.o $(OBJECT_DIR)/observability.o observability.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_parallel: $(OBJECT_DIR)/tests/test_parallel.o $(OBJECT_DIR)/parallel.o parallel.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_collaboration: $(OBJECT_DIR)/tests/test_collaboration.o $(OBJECT_DIR)/collaboration.o collaboration.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_lane_ledger: $(OBJECT_DIR)/tests/test_lane_ledger.o $(OBJECT_DIR)/lane_ledger.o lane_ledger.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_desktop_adapter: $(OBJECT_DIR)/tests/test_desktop_adapter.o $(OBJECT_DIR)/desktop_adapter.o desktop_adapter.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_eval_cases: $(OBJECT_DIR)/tests/test_eval_cases.o $(OBJECT_DIR)/eval_cases.o eval_cases.h $(OBJECT_DIR)/eval_corpus.o eval_corpus.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_eval_real_cases: $(OBJECT_DIR)/tests/test_eval_real_cases.o $(OBJECT_DIR)/eval_real_cases.o eval_real_cases.h $(OBJECT_DIR)/eval_cases.o eval_cases.h $(OBJECT_DIR)/eval_corpus.o eval_corpus.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_eval_wire: $(OBJECT_DIR)/tests/test_eval_wire.o $(OBJECT_DIR)/eval_wire.o eval_wire.h $(OBJECT_DIR)/eval_cases.o eval_cases.h $(OBJECT_DIR)/eval_real_cases.o eval_real_cases.h $(OBJECT_DIR)/eval_corpus.o eval_corpus.h $(OBJECT_DIR)/rsi_exec.o rsi_exec.h $(OBJECT_DIR)/rsi_loop.o rsi_loop.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_eval_runner: $(OBJECT_DIR)/tests/test_eval_runner.o $(OBJECT_DIR)/eval_runner.o eval_runner.h $(OBJECT_DIR)/eval_cases.o eval_cases.h $(OBJECT_DIR)/eval_real_cases.o eval_real_cases.h $(OBJECT_DIR)/eval_corpus.o eval_corpus.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_eval_answer: $(OBJECT_DIR)/tests/test_eval_answer.o $(OBJECT_DIR)/eval_answer.o eval_answer.h $(OBJECT_DIR)/eval_runner.o eval_runner.h $(OBJECT_DIR)/eval_cases.o eval_cases.h $(OBJECT_DIR)/eval_real_cases.o eval_real_cases.h $(OBJECT_DIR)/eval_corpus.o eval_corpus.h $(OBJECT_DIR)/reasoning.o reasoning.h $(KG_CORE_OBJECT) knowledge_graph.h module.h tests/kg_seed_accepted.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_attention_language_handlers: $(OBJECT_DIR)/tests/test_attention_language_handlers.o $(OBJECT_DIR)/attention.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/localization.o $(OBJECT_DIR)/messaging.o $(OBJECT_DIR)/vocabulary.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/port.o attention.h clock.h localization.h messaging.h vocabulary.h module.h context.h port.h error.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_body_memory_handlers: $(OBJECT_DIR)/tests/test_body_memory_handlers.o $(OBJECT_DIR)/history.o $(OBJECT_DIR)/notes.o $(OBJECT_DIR)/brain.o $(OBJECT_DIR)/vitals.o history.h notes.h brain.h vitals.h $(MEMORY_CLUSTER_OBJECTS) $(MEMORY_CLUSTER_HEADERS) $(OBJECT_DIR)/io.o $(OBJECT_DIR)/speech.o $(OBJECT_DIR)/semantic_web.o $(OBJECT_DIR)/knowledge_graph.o $(OBJECT_DIR)/event_bus.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_agency_handlers: $(OBJECT_DIR)/tests/test_agency_handlers.o $(OBJECT_DIR)/planning.o $(OBJECT_DIR)/evaluator.o $(OBJECT_DIR)/autonomous.o $(OBJECT_DIR)/drive.o $(OBJECT_DIR)/aspirations.o planning.h evaluator.h autonomous.h drive.h aspirations.h semantic_web.h cognition.h $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_mind_command_handlers: $(OBJECT_DIR)/tests/test_mind_command_handlers.o $(OBJECT_DIR)/knowledge_graph.o $(OBJECT_DIR)/knowledge.o $(OBJECT_DIR)/learning.o $(OBJECT_DIR)/learn.o $(OBJECT_DIR)/metacognition.o $(OBJECT_DIR)/calibration.o $(OBJECT_DIR)/code_generation.o $(OBJECT_DIR)/migration.o $(OBJECT_DIR)/memory.o $(OBJECT_DIR)/accumulators.o $(OBJECT_DIR)/arch.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o knowledge_graph.h knowledge.h learning.h learn.h metacognition.h calibration.h code_generation.h migration.h port.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_latent_predictor: $(OBJECT_DIR)/tests/test_latent_predictor.o $(OBJECT_DIR)/latent_predictor.o latent_predictor.h $(OBJECT_DIR)/platonic.o platonic.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_ttc: $(OBJECT_DIR)/tests/test_ttc.o tests/kg_seed_accepted.h $(OBJECT_DIR)/ttc.o ttc.h $(OBJECT_DIR)/reasoning.o reasoning.h $(KG_CORE_OBJECT) knowledge_graph.h module.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_causal_discovery: $(OBJECT_DIR)/tests/test_causal_discovery.o $(OBJECT_DIR)/causal_discovery.o causal_discovery.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_hardware_target: $(OBJECT_DIR)/tests/test_hardware_target.o $(OBJECT_DIR)/hardware_target.o hardware_target.h $(OBJECT_DIR)/arch.o arch.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

tests/test_emergence_probe: $(OBJECT_DIR)/tests/test_emergence_probe.o $(OBJECT_DIR)/emergence_probe.o emergence_probe.h $(OBJECT_DIR)/reasoning.o reasoning.h $(KG_CORE_OBJECT) knowledge_graph.h module.h tests/kg_seed_accepted.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_action_selection_gates: $(OBJECT_DIR)/tests/test_action_selection_gates.o $(OBJECT_DIR)/action_selection.o $(OBJECT_DIR)/action_selection_gates.o $(OBJECT_DIR)/safety.o $(OBJECT_DIR)/ethics.o $(OBJECT_DIR)/module.o action_selection.h action_selection_gates.h safety.h ethics.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/accumulators.o accumulators.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_sensor_grounding: $(OBJECT_DIR)/tests/test_sensor_grounding.o $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h observation.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_eval_planning_language_cases: $(OBJECT_DIR)/tests/test_eval_planning_language_cases.o $(OBJECT_DIR)/eval_planning_language_cases.o eval_planning_language_cases.h $(OBJECT_DIR)/eval_corpus.o eval_corpus.h memory_safety.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_homeostasis_watchdog_feeding: $(OBJECT_DIR)/tests/test_homeostasis_watchdog_feeding.o $(OBJECT_DIR)/homeostasis_watchdog_feeding.o $(OBJECT_DIR)/homeostasis_regulation.o $(OBJECT_DIR)/watchdog_monitor.o $(OBJECT_DIR)/sensors.o $(OBJECT_DIR)/sense.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/accumulators.o homeostasis_watchdog_feeding.h homeostasis_regulation.h watchdog_monitor.h sensors.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_active_experiment: $(OBJECT_DIR)/tests/test_active_experiment.o $(OBJECT_DIR)/production_callers.o production_callers.h $(OBJECT_DIR)/active_learning.o $(OBJECT_DIR)/experiment_runner.o $(OBJECT_DIR)/knowledge_base.o $(OBJECT_DIR)/goal_record.o $(OBJECT_DIR)/goal_view.o $(OBJECT_DIR)/goal.o $(OBJECT_DIR)/planning.o $(OBJECT_DIR)/rsi_loop.o $(OBJECT_DIR)/platonic.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/semantic_web.o $(OBJECT_DIR)/curiosity.o $(OBJECT_DIR)/experiments.o $(OBJECT_DIR)/knowledge_graph.o $(OBJECT_DIR)/memory_consolidation.o memory_consolidation.h $(OBJECT_DIR)/world_model.o world_model.h $(OBJECT_DIR)/spatial_map.o $(OBJECT_DIR)/diagnostics.o $(OBJECT_DIR)/health_monitor.o $(OBJECT_DIR)/adapter_registry.o $(OBJECT_DIR)/artifact_integrity.o $(OBJECT_DIR)/decision_engine.o $(OBJECT_DIR)/sha256.o adapter_registry.h artifact_integrity.h decision_engine.h sha256.h $(OBJECT_DIR)/port.o port.h $(OBJECT_DIR)/clock.o clock.h protocols.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/sensors.o sensors.h $(OBJECT_DIR)/sense.o sense.h $(OBJECT_DIR)/context.o context.h $(OBJECT_DIR)/accumulators.o accumulators.h active_learning.h experiment_runner.h curiosity.h experiments.h knowledge_graph.h $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/router.o
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)

# command/query/notify contract gate; fails on undeclared or drifted contracts.
check-handler-contracts:
	python3 build_support/check_handler_contracts.py

tests/test_semantic_tx_observation: $(OBJECT_DIR)/tests/test_semantic_tx_observation.o $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/semantic_tx_observation.o semantic_tx_observation.h $(OBJECT_DIR)/sensor_grounding.o sensor_grounding.h $(OBJECT_DIR)/knowledge_base.o knowledge_base.h $(OBJECT_DIR)/world_model.o world_model.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/router.o kernel.h scheduler.h reactor.h timer.h clock.h module.h context.h port.h router.h observation.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_semantic_tx_conclusion: $(OBJECT_DIR)/tests/test_semantic_tx_conclusion.o $(OBJECT_DIR)/semantic_tx_conclusion.o semantic_tx_conclusion.h $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/planning.o planning.h $(OBJECT_DIR)/semantic_web.o semantic_web.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/router.o kernel.h scheduler.h reactor.h timer.h clock.h module.h context.h port.h router.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_semantic_tx_recall: $(OBJECT_DIR)/tests/test_semantic_tx_recall.o $(OBJECT_DIR)/semantic_tx_recall.o semantic_tx_recall.h $(OBJECT_DIR)/reasoning.o reasoning.h $(KG_CORE_OBJECT) knowledge_graph.h $(OBJECT_DIR)/node_bus.o node_bus.h $(OBJECT_DIR)/kernel.o $(OBJECT_DIR)/scheduler.o $(OBJECT_DIR)/reactor.o $(OBJECT_DIR)/logging.o $(OBJECT_DIR)/timer.o $(OBJECT_DIR)/clock.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o $(OBJECT_DIR)/port.o $(OBJECT_DIR)/router.o kernel.h scheduler.h reactor.h timer.h clock.h module.h context.h port.h router.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
tests/test_device_backend_video: $(OBJECT_DIR)/tests/test_device_backend_video.o $(OBJECT_DIR)/device_backend_video.o $(OBJECT_DIR)/device_probe.o $(OBJECT_DIR)/module.o $(OBJECT_DIR)/context.o device_backend_video.h device_probe.h module.h context.h port.h error.h
	$(CC) $(LDFLAGS) $(CFLAGS) $(filter %.o,$^) -o $@ $(LDLIBS)
