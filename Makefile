CC ?= cc
CFLAGS ?= -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -Werror -O2
CPPFLAGS ?= -I.
LDLIBS ?= -lm -pthread

TARGET := agi
include build_support/sources.mk
SOURCES := $(AGI_SOURCES)
OBJECT_DIR := build/obj
OBJECTS := $(patsubst %.c,$(OBJECT_DIR)/%.o,$(SOURCES))
DEPFILES := $(OBJECTS:.o=.d)
TEST_BINS := tests/test_runtime tests/test_kernel tests/test_memory tests/test_model_provider tests/test_ltm_truncated tests/test_clock_timer tests/test_neuron_synapse tests/test_calibration tests/test_accumulators tests/test_codegen tests/test_reactor tests/test_router tests/test_metacognition tests/test_sensors tests/test_message_path tests/test_checked_alloc tests/test_drive tests/test_scheduler tests/test_unavailable_integrations tests/test_truthful_diagnostics tests/test_diagnostics tests/test_research_modules tests/test_runtime_services tests/test_evidence_decision tests/test_resilience_primitives tests/test_final_foundations tests/test_integer tests/test_episodic_recall tests/test_bus_fabric tests/test_attention tests/test_app_cli tests/test_reasoning tests/test_safety tests/test_state_manager tests/test_cognition_persistence tests/test_cognition_observation tests/test_harness tests/test_values tests/test_simulation_guards tests/test_interconnect tests/test_ucie_simulator tests/test_ucie_software_fabric tests/test_shared_memory tests/test_shared_memory_os tests/test_knowledge_assertions tests/test_knowledge_graph tests/test_knowledge_retrieval tests/test_reasoning_query tests/test_knowledge_persistence tests/test_semantic_web tests/test_inference tests/test_semantic_memory_cache tests/test_semantic_negation tests/test_learning_control tests/test_planning_lifecycle tests/test_planning_executor tests/test_goal_lifecycle tests/test_learning_baseline tests/test_learning_loop tests/test_learning_store tests/test_migration tests/test_knowledge_merge tests/test_ethernet_udp tests/test_teach_query_e2e tests/test_recursive_self_improvement tests/test_learning_rollback tests/test_agency_gateway tests/test_experiments_rollback tests/test_learning_consolidation tests/test_periphery_handlers tests/test_memory_handlers tests/test_affect_handlers tests/test_values_handlers tests/test_mind_handlers tests/test_body_handlers tests/test_language_handlers tests/test_observability_handlers tests/test_identity_handlers tests/test_diagnostics_handlers tests/test_ipc_handlers tests/test_time_handlers tests/test_network_handlers tests/test_transport_handlers tests/test_alerting_handlers tests/test_numeric_handlers tests/test_files_handlers tests/test_source_handlers tests/test_translation_handlers tests/test_function_handlers tests/test_variable_handlers tests/test_type_handlers tests/test_contract_handlers tests/test_change_handlers tests/test_build_handlers tests/test_lexical_handlers tests/test_layout_handlers tests/test_representation_handlers
TEST_SMOKE_BIN := tests/test_smoke
COGNITION_GATEWAY_SOURCES := action_gateway.c permission_manager.c sandbox.c approval_manager.c circuit_breaker.c rate_limiter.c trace_context.c idempotency_store.c durable_journal.c
PERIPHERY_SOURCES := vision.c hearing.c speech.c motor.c spatial.c io.c
PERIPHERY_HEADERS := vision.h hearing.h speech.h motor.h spatial.h io.h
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
COGNITION_GATEWAY_HEADERS := action_gateway.h permission_manager.h sandbox.h approval_manager.h circuit_breaker.h rate_limiter.h trace_context.h idempotency_store.h durable_journal.h

.PHONY: all test test-pqc clean check-source-manifest check-self-containment
all: check-source-manifest check-self-containment $(TARGET)

# Compile each translation unit once and retain compiler-generated header
# dependencies. Unchanged modules are not recompiled on subsequent builds.
$(TARGET): $(OBJECTS) build_support/sources.mk build_support/sources.txt
	$(CC) $(LDFLAGS) $(CFLAGS) $(OBJECTS) -o $@ $(LDLIBS)

$(OBJECT_DIR)/%.o: %.c Makefile
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -MF $(@:.o=.d) -c $< -o $@

-include $(DEPFILES)

test: check-source-manifest check-self-containment $(TEST_BINS) $(TEST_SMOKE_BIN)
	@set -e; for test_bin in $(TEST_BINS) $(TEST_SMOKE_BIN); do \
		echo "==> $$test_bin"; \
		./$$test_bin; \
	done
	python3 tests/test_ethernet_udp_process.py


tests/test_recursive_self_improvement: tests/test_recursive_self_improvement.c self_improvement.c self_improvement_proposal.h module.c module.h context.c context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_recursive_self_improvement.c self_improvement.c module.c context.c -o $@ $(LDLIBS)

tests/test_knowledge_graph: tests/test_knowledge_graph.c knowledge_graph.c knowledge_graph.h
	$(CC) $(CPPFLAGS) -DKG_CORE_ONLY $(CFLAGS) tests/test_knowledge_graph.c knowledge_graph.c -o $@

tests/test_knowledge_assertions: tests/test_knowledge_assertions.c knowledge_graph.c knowledge_graph.h
	$(CC) $(CPPFLAGS) -DKG_CORE_ONLY $(CFLAGS) tests/test_knowledge_assertions.c knowledge_graph.c -o $@

tests/test_knowledge_retrieval: tests/test_knowledge_retrieval.c reasoning.c reasoning.h knowledge_graph.c knowledge_graph.h memory.c memory.h module.c module.h context.c context.h
	$(CC) $(CPPFLAGS) -DKG_CORE_ONLY $(CFLAGS) tests/test_knowledge_retrieval.c reasoning.c knowledge_graph.c memory.c module.c context.c -o $@ $(LDLIBS)

tests/test_reasoning_query: tests/test_reasoning_query.c reasoning.c reasoning.h knowledge_graph.c knowledge_graph.h module.h
	$(CC) $(CPPFLAGS) -DKG_CORE_ONLY $(CFLAGS) tests/test_reasoning_query.c reasoning.c knowledge_graph.c -o $@ $(LDLIBS)

tests/test_knowledge_persistence: tests/test_knowledge_persistence.c knowledge_graph.c knowledge_graph.h semantic_web.c semantic_web.h
	$(CC) $(CPPFLAGS) -DKG_CORE_ONLY $(CFLAGS) tests/test_knowledge_persistence.c knowledge_graph.c semantic_web.c -o $@ $(LDLIBS)

tests/test_semantic_web: tests/test_semantic_web.c semantic_web.c semantic_web.h ecc.c ecc.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_semantic_web.c semantic_web.c ecc.c -o $@ $(LDLIBS)

tests/test_inference: tests/test_inference.c inference.c inference.h semantic_web.c semantic_web.h knowledge_graph.c knowledge_graph.h
	$(CC) $(CPPFLAGS) -DKG_CORE_ONLY $(CFLAGS) tests/test_inference.c inference.c semantic_web.c knowledge_graph.c -o $@ $(LDLIBS)

tests/test_semantic_memory_cache: tests/test_semantic_memory_cache.c semantic_memory.c semantic_memory.h knowledge_graph.c knowledge_graph.h module.h context.h
	$(CC) $(CPPFLAGS) -DKG_CORE_ONLY $(CFLAGS) tests/test_semantic_memory_cache.c semantic_memory.c knowledge_graph.c -o $@ $(LDLIBS)

tests/test_semantic_negation: tests/test_semantic_negation.c semantic.c semantic.h semantic_web.c semantic_web.h knowledge_graph.c knowledge_graph.h ecc.c ecc.h memory_safety.h
	$(CC) $(CPPFLAGS) -DKG_CORE_ONLY $(CFLAGS) tests/test_semantic_negation.c semantic.c semantic_web.c ecc.c knowledge_graph.c -o $@ $(LDLIBS)

# Milestone C, Stage D: persistence completion. The migration test links
# the full knowledge graph (no KG_CORE_ONLY) so the retraction hook
# fires; the merge test links the knowledge + LTM stores it exercises.
tests/test_migration: tests/test_migration.c migration.c migration.h knowledge.c knowledge.h knowledge_graph.c knowledge_graph.h memory.c memory.h language.c language.h module.c module.h context.c context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_migration.c migration.c knowledge.c knowledge_graph.c memory.c language.c module.c context.c -o $@ $(LDLIBS)

tests/test_knowledge_merge: tests/test_knowledge_merge.c knowledge.c knowledge.h knowledge_graph.c knowledge_graph.h long_term_memory.c long_term_memory.h resource.c resource.h module.c module.h context.c context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_knowledge_merge.c knowledge.c knowledge_graph.c long_term_memory.c resource.c module.c context.c -o $@ $(LDLIBS)

# Teach/query validation slice: the end-to-end teach -> recall ->
# consult -> contradiction -> retraction -> restart -> failure test
# links the full knowledge graph (no KG_CORE_ONLY) so the retraction
# hook fires, plus the language/reasoning/memory/LTM stores it drives.
tests/test_teach_query_e2e: tests/test_teach_query_e2e.c knowledge.c knowledge.h knowledge_graph.c knowledge_graph.h language.c language.h reasoning.c reasoning.h memory.c memory.h long_term_memory.c long_term_memory.h resource.c resource.h module.c module.h context.c context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_teach_query_e2e.c knowledge.c knowledge_graph.c language.c reasoning.c memory.c long_term_memory.c resource.c module.c context.c -o $@ $(LDLIBS)

tests/test_runtime: tests/test_runtime.c port.c clock.c module.c context.c port.h clock.h module.h context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_runtime.c port.c clock.c module.c context.c -o $@ $(LDLIBS)

tests/test_kernel: tests/test_kernel.c kernel.c scheduler.c reactor.c logging.c timer.c clock.c module.c context.c port.c router.c kernel.h scheduler.h reactor.h timer.h clock.h module.h context.h port.h router.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_kernel.c kernel.c scheduler.c reactor.c logging.c timer.c clock.c module.c context.c port.c router.c -o $@ $(LDLIBS)

tests/test_memory: tests/test_memory.c memory.c memory.h module.c module.h context.c context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_memory.c memory.c module.c context.c -o $@ $(LDLIBS)

tests/test_model_provider: tests/test_model_provider.c model_provider.c model_provider.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_model_provider.c model_provider.c -o $@ $(LDLIBS)

tests/test_ltm_truncated: tests/test_ltm_truncated.c long_term_memory.c long_term_memory.h resource.c resource.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_ltm_truncated.c long_term_memory.c resource.c -o $@ $(LDLIBS)

tests/test_clock_timer: tests/test_clock_timer.c clock.c timer.c port.c module.c context.c clock.h timer.h port.h module.h context.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_clock_timer.c clock.c timer.c port.c module.c context.c -o $@ $(LDLIBS)

tests/test_neuron_synapse: tests/test_neuron_synapse.c neuron.c synapse.c clock.c module.c context.c neuron.h synapse.h nervous_system.h clock.h module.h context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_neuron_synapse.c neuron.c synapse.c clock.c module.c context.c -o $@ $(LDLIBS)

tests/test_calibration: tests/test_calibration.c calibration.c clock.c module.c context.c calibration.h clock.h module.h context.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_calibration.c calibration.c clock.c module.c context.c -o $@ $(LDLIBS)

tests/test_accumulators: tests/test_accumulators.c accumulators.c clock.c port.c module.c context.c accumulators.h clock.h port.h module.h context.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_accumulators.c accumulators.c clock.c port.c module.c context.c -o $@ $(LDLIBS)

tests/test_codegen: tests/test_codegen.c code_generation.c accumulators.c arch.c clock.c port.c module.c context.c knowledge_graph.c code_generation.h accumulators.h arch.h clock.h port.h module.h context.h error.h knowledge_graph.h
	$(CC) $(CPPFLAGS) -DKG_CORE_ONLY $(CFLAGS) tests/test_codegen.c code_generation.c accumulators.c arch.c clock.c port.c module.c context.c knowledge_graph.c -o $@ $(LDLIBS)

tests/test_reactor: tests/test_reactor.c reactor.c kernel.c scheduler.c logging.c timer.c clock.c port.c module.c context.c router.c reactor.h kernel.h scheduler.h timer.h clock.h port.h module.h context.h error.h router.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_reactor.c reactor.c kernel.c scheduler.c logging.c timer.c clock.c port.c module.c context.c router.c -o $@ $(LDLIBS)

tests/test_router: tests/test_router.c router.c module.c context.c router.h module.h context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_router.c router.c module.c context.c -o $@ $(LDLIBS)

tests/test_metacognition: tests/test_metacognition.c metacognition.c calibration.c clock.c module.c context.c metacognition.h calibration.h clock.h module.h context.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_metacognition.c metacognition.c calibration.c clock.c module.c context.c -o $@ $(LDLIBS)

tests/test_sensors: tests/test_sensors.c sensors.c sense.c clock.c port.c module.c context.c accumulators.c sensors.h sensor.h sense.h clock.h port.h module.h context.h error.h accumulators.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_sensors.c sensors.c sense.c clock.c port.c module.c context.c accumulators.c -o $@ $(LDLIBS)

tests/test_message_path: tests/test_message_path.c kernel.c scheduler.c reactor.c logging.c timer.c clock.c module.c context.c port.c sensors.c sense.c working_memory.c router.c event_bus.c episodic_memory.c accumulators.c kernel.h scheduler.h reactor.h timer.h clock.h module.h context.h port.h sensors.h sensor.h sense.h working_memory.h error.h router.h checked_alloc.h event_bus.h episodic_memory.h protocols.h accumulators.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_message_path.c kernel.c scheduler.c reactor.c logging.c timer.c clock.c module.c context.c port.c sensors.c sense.c working_memory.c router.c event_bus.c episodic_memory.c accumulators.c -o $@ $(LDLIBS)

tests/test_harness: tests/test_harness.c harness.c harness.h goal.c goal.h $(PERIPHERY_SOURCES) $(PERIPHERY_HEADERS) $(MEMORY_CLUSTER_SOURCES) $(AFFECT_CLUSTER_SOURCES) $(VALUES_CLUSTER_SOURCES) $(MIND_CLUSTER_SOURCES) $(BODY_CLUSTER_SOURCES) $(LANGUAGE_CLUSTER_SOURCES) $(OBSERVABILITY_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(MEMORY_CLUSTER_HEADERS) $(AFFECT_CLUSTER_HEADERS) $(VALUES_CLUSTER_HEADERS) $(MIND_CLUSTER_HEADERS) $(BODY_CLUSTER_HEADERS) $(LANGUAGE_CLUSTER_HEADERS) $(OBSERVABILITY_CLUSTER_HEADERS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) cognition.c cognition.h observation.h attention.c attention.h counter_factual.c counter_factual.h curiosity.c curiosity.h semantic_web.c semantic_web.h memory.c memory.h bus.c interconnect.c interconnect_bus.c local_bus.c fabric.c kernel.c scheduler.c reactor.c logging.c timer.c clock.c module.c context.c port.c sensors.c sense.c working_memory.c router.c event_bus.c episodic_memory.c accumulators.c reasoning.c reasoning.h knowledge_graph.c knowledge_graph.h learning.c learning.h learning_bridge.c learning_bridge.h metacognition.c metacognition.h calibration.c calibration.h error.h $(COGNITION_GATEWAY_SOURCES) $(COGNITION_GATEWAY_HEADERS)
	$(CC) $(CPPFLAGS) -DKG_CORE_ONLY $(CFLAGS) tests/test_harness.c cognition.c attention.c counter_factual.c curiosity.c semantic_web.c memory.c goal.c harness.c $(PERIPHERY_SOURCES) $(MEMORY_CLUSTER_SOURCES) $(AFFECT_CLUSTER_SOURCES) $(VALUES_CLUSTER_SOURCES) $(MIND_CLUSTER_SOURCES) $(BODY_CLUSTER_SOURCES) $(LANGUAGE_CLUSTER_SOURCES) $(OBSERVABILITY_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) bus.c interconnect.c interconnect_bus.c local_bus.c fabric.c kernel.c scheduler.c reactor.c logging.c timer.c clock.c module.c context.c port.c sensors.c sense.c working_memory.c router.c event_bus.c episodic_memory.c accumulators.c reasoning.c knowledge_graph.c learning.c learning_bridge.c metacognition.c calibration.c $(COGNITION_GATEWAY_SOURCES) -o $@ $(LDLIBS)

tests/test_cognition_observation: tests/test_cognition_observation.c cognition.c cognition.h observation.h attention.c attention.h counter_factual.c counter_factual.h curiosity.c curiosity.h semantic_web.c semantic_web.h memory.c memory.h goal.c goal.h harness.c harness.h $(PERIPHERY_SOURCES) $(PERIPHERY_HEADERS) $(MEMORY_CLUSTER_SOURCES) $(AFFECT_CLUSTER_SOURCES) $(VALUES_CLUSTER_SOURCES) $(MIND_CLUSTER_SOURCES) $(BODY_CLUSTER_SOURCES) $(LANGUAGE_CLUSTER_SOURCES) $(OBSERVABILITY_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(MEMORY_CLUSTER_HEADERS) $(AFFECT_CLUSTER_HEADERS) $(VALUES_CLUSTER_HEADERS) $(MIND_CLUSTER_HEADERS) $(BODY_CLUSTER_HEADERS) $(LANGUAGE_CLUSTER_HEADERS) $(OBSERVABILITY_CLUSTER_HEADERS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) bus.c interconnect.c interconnect_bus.c local_bus.c fabric.c kernel.c scheduler.c reactor.c logging.c timer.c clock.c module.c context.c port.c sensors.c sense.c working_memory.c router.c event_bus.c episodic_memory.c accumulators.c reasoning.c reasoning.h knowledge_graph.c knowledge_graph.h kernel.h scheduler.h reactor.h timer.h clock.h module.h context.h port.h sensors.h sensor.h sense.h working_memory.h error.h router.h event_bus.h episodic_memory.h protocols.h accumulators.h learning.c learning.h learning_bridge.c learning_bridge.h metacognition.c metacognition.h calibration.c calibration.h $(COGNITION_GATEWAY_SOURCES) $(COGNITION_GATEWAY_HEADERS)
	$(CC) $(CPPFLAGS) -DKG_CORE_ONLY $(CFLAGS) tests/test_cognition_observation.c cognition.c attention.c counter_factual.c curiosity.c semantic_web.c memory.c goal.c harness.c $(PERIPHERY_SOURCES) $(MEMORY_CLUSTER_SOURCES) $(AFFECT_CLUSTER_SOURCES) $(VALUES_CLUSTER_SOURCES) $(MIND_CLUSTER_SOURCES) $(BODY_CLUSTER_SOURCES) $(LANGUAGE_CLUSTER_SOURCES) $(OBSERVABILITY_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) bus.c interconnect.c interconnect_bus.c local_bus.c fabric.c kernel.c scheduler.c reactor.c logging.c timer.c clock.c module.c context.c port.c sensors.c sense.c working_memory.c router.c event_bus.c episodic_memory.c accumulators.c reasoning.c knowledge_graph.c learning.c learning_bridge.c metacognition.c calibration.c $(COGNITION_GATEWAY_SOURCES) -o $@ $(LDLIBS)


tests/test_checked_alloc: tests/test_checked_alloc.c checked_alloc.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_checked_alloc.c -o $@

tests/test_drive: tests/test_drive.c drive.c drive.h module.c module.h context.c context.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_drive.c drive.c module.c context.c -o $@ $(LDLIBS)

tests/test_simulation_guards: tests/test_simulation_guards.c run.c make.c module.c context.c run.h make.h context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_simulation_guards.c run.c make.c module.c context.c -o $@ $(LDLIBS)

tests/test_interconnect: tests/test_interconnect.c interconnect.c interconnect.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_interconnect.c interconnect.c -o $@ $(LDLIBS)

tests/test_ucie_simulator: tests/test_ucie_simulator.c tests/ucie_simulator.c tests/ucie_simulator.h interconnect.c interconnect.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -Itests tests/test_ucie_simulator.c tests/ucie_simulator.c interconnect.c -o $@ $(LDLIBS)

tests/test_ucie_software_fabric: tests/test_ucie_software_fabric.c interconnect.c interconnect_bus.c local_bus.h interconnect.h bus.h port.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_ucie_software_fabric.c interconnect.c interconnect_bus.c -o $@ $(LDLIBS)


tests/test_shared_memory: tests/test_shared_memory.c shared_memory.c shared_memory.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_shared_memory.c shared_memory.c -o $@ $(LDLIBS)

tests/test_shared_memory_os: tests/test_shared_memory_os.c shared_memory_os.c shared_memory_os.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_shared_memory_os.c shared_memory_os.c -o $@ $(LDLIBS)

tests/test_values: tests/test_values.c values.c values.h module.c module.h context.c context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_values.c values.c module.c context.c -o $@ $(LDLIBS)

tests/test_scheduler: tests/test_scheduler.c scheduler.c scheduler.h module.c context.c module.h context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_scheduler.c scheduler.c module.c context.c -o $@ $(LDLIBS)

tests/test_unavailable_integrations: tests/test_unavailable_integrations.c network.c http.c https.c internet.c socket.c tcp.c networks.c i2p.c p2p.c server.c ip.c ipv4.c ipv6.c vision.c hearing.c speech.c motor.c
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_unavailable_integrations.c network.c http.c https.c internet.c socket.c tcp.c networks.c i2p.c p2p.c server.c ip.c ipv4.c ipv6.c vision.c hearing.c speech.c motor.c -o $@ $(LDLIBS)

tests/test_truthful_diagnostics: tests/test_truthful_diagnostics.c vitals.c telemetry.c audit.c ports.c ipc.c log.c logs.c logging.c metrics.c snapshot.c module_manifest.c module.c context.c vitals.h telemetry.h audit.h ports.h ipc.h log.h logs.h logging.h metrics.h metric.h snapshot.h module_manifest.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_truthful_diagnostics.c vitals.c telemetry.c audit.c ports.c ipc.c log.c logs.c logging.c metrics.c snapshot.c module_manifest.c module.c context.c -o $@ $(LDLIBS)

tests/test_diagnostics: tests/test_diagnostics.c diagnostics.c diagnostics.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_diagnostics.c diagnostics.c -o $@ $(LDLIBS)

tests/test_research_modules: tests/test_research_modules.c research_modules.c research_modules.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_research_modules.c research_modules.c -o $@ $(LDLIBS)

tests/test_runtime_services: tests/test_runtime_services.c runtime_orchestrator.c task_executor.c permission_manager.c sandbox.c health_monitor.c runtime_orchestrator.h task_executor.h permission_manager.h sandbox.h health_monitor.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_runtime_services.c runtime_orchestrator.c task_executor.c permission_manager.c sandbox.c health_monitor.c -o $@ $(LDLIBS)

tests/test_evidence_decision: tests/test_evidence_decision.c hypothesis_engine.c decision_engine.c approval_manager.c artifact_integrity.c hypothesis_engine.h decision_engine.h approval_manager.h artifact_integrity.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_evidence_decision.c hypothesis_engine.c decision_engine.c approval_manager.c artifact_integrity.c -o $@ $(LDLIBS)

tests/test_resilience_primitives: tests/test_resilience_primitives.c circuit_breaker.c rate_limiter.c idempotency_store.c durable_journal.c trace_context.c circuit_breaker.h rate_limiter.h idempotency_store.h durable_journal.h trace_context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_resilience_primitives.c circuit_breaker.c rate_limiter.c idempotency_store.c durable_journal.c trace_context.c -o $@ $(LDLIBS)

tests/test_final_foundations: tests/test_final_foundations.c action_gateway.c durable_journal.c adapter_registry.c learning_evaluator.c action_gateway.h durable_journal.h adapter_registry.h learning_evaluator.h approval_manager.c permission_manager.c sandbox.c circuit_breaker.c rate_limiter.c idempotency_store.c trace_context.c
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_final_foundations.c action_gateway.c durable_journal.c adapter_registry.c learning_evaluator.c approval_manager.c permission_manager.c sandbox.c circuit_breaker.c rate_limiter.c idempotency_store.c trace_context.c -o $@ $(LDLIBS)

tests/test_goal_lifecycle: tests/test_goal_lifecycle.c goal.c goal.h module.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_goal_lifecycle.c goal.c -o $@ $(LDLIBS)

tests/test_learning_rollback: tests/test_learning_rollback.c learning.c learning.h learning_persistence.c learning_persistence.h curiosity.h metacognition.h module.c module.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_learning_rollback.c learning.c learning_persistence.c module.c -o $@ $(LDLIBS)

tests/test_experiments_rollback: tests/test_experiments_rollback.c experiments.c experiments.h learning.c learning.h learning_persistence.c learning_persistence.h curiosity.h metacognition.h module.c module.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_experiments_rollback.c experiments.c learning.c learning_persistence.c module.c -o $@ $(LDLIBS)

tests/test_learning_control: tests/test_learning_control.c learning.c learning.h module.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_learning_control.c learning.c -o $@ $(LDLIBS)

tests/test_planning_lifecycle: tests/test_planning_lifecycle.c planning.c planning.h semantic_web.h memory_safety.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_planning_lifecycle.c planning.c -o $@ $(LDLIBS)
tests/test_planning_executor: tests/test_planning_executor.c planning_executor.c planning_executor.h planning.c planning.h task_executor.c task_executor.h semantic_web.h memory_safety.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_planning_executor.c planning_executor.c planning.c task_executor.c -o $@ $(LDLIBS)

tests/test_integer: tests/test_integer.c integer.c integer.h module.c module.h context.c context.h error.c error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_integer.c integer.c module.c context.c error.c -o $@ $(LDLIBS)

tests/test_episodic_recall: tests/test_episodic_recall.c episodic_memory.c episodic_memory.h module.c module.h context.c context.h port.c port.h clock.c clock.h checked_alloc.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_episodic_recall.c episodic_memory.c module.c context.c port.c clock.c -o $@ $(LDLIBS)

tests/test_bus_fabric: tests/test_bus_fabric.c bus.c interconnect.c interconnect_bus.c local_bus.c fabric.c kernel.c scheduler.c reactor.c logging.c timer.c clock.c module.c context.c port.c router.c bus.h fabric.h kernel.h scheduler.h reactor.h timer.h clock.h module.h context.h port.h router.h local_bus.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_bus_fabric.c bus.c interconnect.c interconnect_bus.c local_bus.c fabric.c kernel.c scheduler.c reactor.c logging.c timer.c clock.c module.c context.c port.c router.c -o $@ $(LDLIBS)

tests/test_app_cli: tests/test_app_cli.c app_cli.c app_cli.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_app_cli.c app_cli.c -o $@

tests/test_reasoning: tests/test_reasoning.c reasoning.c reasoning.h knowledge_graph.c knowledge_graph.h module.h
	$(CC) $(CPPFLAGS) -DKG_CORE_ONLY $(CFLAGS) tests/test_reasoning.c reasoning.c knowledge_graph.c -o $@ $(LDLIBS)

tests/test_attention: tests/test_attention.c attention.c attention.h module.c context.c module.h context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_attention.c attention.c module.c context.c -o $@ $(LDLIBS)

tests/test_safety: tests/test_safety.c safety.c safety.h module.h cognition.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_safety.c safety.c -o $@ $(LDLIBS)

tests/test_state_manager: tests/test_state_manager.c state_manager.c state_manager.h cognition_persistence.h learning.h learning_persistence.h curiosity.h metacognition.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_state_manager.c state_manager.c -o $@ $(LDLIBS)

tests/test_cognition_persistence: tests/test_cognition_persistence.c cognition_persistence.c cognition_persistence.h cognition.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_cognition_persistence.c cognition_persistence.c -o $@ $(LDLIBS)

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
tests/test_agency_gateway: tests/test_agency_gateway.c cognition.c cognition.h observation.h attention.c attention.h counter_factual.c counter_factual.h curiosity.c curiosity.h semantic_web.c semantic_web.h memory.c memory.h goal.c goal.h harness.c harness.h $(PERIPHERY_SOURCES) $(PERIPHERY_HEADERS) $(MEMORY_CLUSTER_SOURCES) $(AFFECT_CLUSTER_SOURCES) $(VALUES_CLUSTER_SOURCES) $(MIND_CLUSTER_SOURCES) $(BODY_CLUSTER_SOURCES) $(LANGUAGE_CLUSTER_SOURCES) $(OBSERVABILITY_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(MEMORY_CLUSTER_HEADERS) $(AFFECT_CLUSTER_HEADERS) $(VALUES_CLUSTER_HEADERS) $(MIND_CLUSTER_HEADERS) $(BODY_CLUSTER_HEADERS) $(LANGUAGE_CLUSTER_HEADERS) $(OBSERVABILITY_CLUSTER_HEADERS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) bus.c interconnect.c interconnect_bus.c local_bus.c fabric.c kernel.c scheduler.c reactor.c logging.c timer.c clock.c module.c context.c port.c sensors.c sense.c working_memory.c router.c event_bus.c episodic_memory.c accumulators.c reasoning.c reasoning.h knowledge_graph.c knowledge_graph.h learning.c learning.h learning_bridge.c learning_bridge.h metacognition.c metacognition.h calibration.c calibration.h error.h $(COGNITION_GATEWAY_SOURCES) $(COGNITION_GATEWAY_HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_agency_gateway.c cognition.c attention.c counter_factual.c curiosity.c semantic_web.c memory.c goal.c harness.c $(PERIPHERY_SOURCES) $(MEMORY_CLUSTER_SOURCES) $(AFFECT_CLUSTER_SOURCES) $(VALUES_CLUSTER_SOURCES) $(MIND_CLUSTER_SOURCES) $(BODY_CLUSTER_SOURCES) $(LANGUAGE_CLUSTER_SOURCES) $(OBSERVABILITY_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) bus.c interconnect.c interconnect_bus.c local_bus.c fabric.c kernel.c scheduler.c reactor.c logging.c timer.c clock.c module.c context.c port.c sensors.c sense.c working_memory.c router.c event_bus.c episodic_memory.c accumulators.c reasoning.c knowledge_graph.c learning.c learning_bridge.c metacognition.c calibration.c $(COGNITION_GATEWAY_SOURCES) -o $@ $(LDLIBS)
tests/test_learning_consolidation: tests/test_learning_consolidation.c cognition.c cognition.h observation.h attention.c attention.h counter_factual.c counter_factual.h curiosity.c curiosity.h semantic_web.c semantic_web.h memory.c memory.h goal.c goal.h harness.c harness.h $(PERIPHERY_SOURCES) $(PERIPHERY_HEADERS) $(MEMORY_CLUSTER_SOURCES) $(AFFECT_CLUSTER_SOURCES) $(VALUES_CLUSTER_SOURCES) $(MIND_CLUSTER_SOURCES) $(BODY_CLUSTER_SOURCES) $(LANGUAGE_CLUSTER_SOURCES) $(OBSERVABILITY_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(MEMORY_CLUSTER_HEADERS) $(AFFECT_CLUSTER_HEADERS) $(VALUES_CLUSTER_HEADERS) $(MIND_CLUSTER_HEADERS) $(BODY_CLUSTER_HEADERS) $(LANGUAGE_CLUSTER_HEADERS) $(OBSERVABILITY_CLUSTER_HEADERS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) bus.c interconnect.c interconnect_bus.c local_bus.c fabric.c kernel.c scheduler.c reactor.c logging.c timer.c clock.c module.c context.c port.c sensors.c sense.c working_memory.c router.c event_bus.c episodic_memory.c accumulators.c reasoning.c reasoning.h knowledge_graph.c knowledge_graph.h learning.c learning.h learning_bridge.c learning_bridge.h metacognition.c metacognition.h calibration.c calibration.h error.h $(COGNITION_GATEWAY_SOURCES) $(COGNITION_GATEWAY_HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_learning_consolidation.c cognition.c attention.c counter_factual.c curiosity.c semantic_web.c memory.c goal.c harness.c $(PERIPHERY_SOURCES) $(MEMORY_CLUSTER_SOURCES) $(AFFECT_CLUSTER_SOURCES) $(VALUES_CLUSTER_SOURCES) $(MIND_CLUSTER_SOURCES) $(BODY_CLUSTER_SOURCES) $(LANGUAGE_CLUSTER_SOURCES) $(OBSERVABILITY_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) bus.c interconnect.c interconnect_bus.c local_bus.c fabric.c kernel.c scheduler.c reactor.c logging.c timer.c clock.c module.c context.c port.c sensors.c sense.c working_memory.c router.c event_bus.c episodic_memory.c accumulators.c reasoning.c knowledge_graph.c learning.c learning_bridge.c metacognition.c calibration.c $(COGNITION_GATEWAY_SOURCES) -o $@ $(LDLIBS)
tests/test_periphery_handlers: tests/test_periphery_handlers.c $(PERIPHERY_SOURCES) $(PERIPHERY_HEADERS) module.c module.h context.c context.h port.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_periphery_handlers.c $(PERIPHERY_SOURCES) module.c context.c -o $@ $(LDLIBS)
tests/test_memory_handlers: tests/test_memory_handlers.c memory.c memory.h $(MEMORY_CLUSTER_SOURCES) $(MEMORY_CLUSTER_HEADERS) io.c io.h speech.c speech.h semantic_web.c semantic_web.h knowledge_graph.c knowledge_graph.h event_bus.c event_bus.h port.c port.h clock.c clock.h module.c module.h context.c context.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_memory_handlers.c memory.c $(MEMORY_CLUSTER_SOURCES) io.c speech.c semantic_web.c knowledge_graph.c event_bus.c port.c clock.c module.c context.c -o $@ $(LDLIBS)
tests/test_affect_handlers: tests/test_affect_handlers.c $(AFFECT_CLUSTER_SOURCES) $(AFFECT_CLUSTER_HEADERS) $(MEMORY_CLUSTER_SOURCES) $(MEMORY_CLUSTER_HEADERS) io.c io.h speech.c speech.h semantic_web.c semantic_web.h knowledge_graph.c knowledge_graph.h event_bus.c event_bus.h port.c port.h clock.c clock.h module.c module.h context.c context.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_affect_handlers.c $(AFFECT_CLUSTER_SOURCES) $(MEMORY_CLUSTER_SOURCES) io.c speech.c semantic_web.c knowledge_graph.c event_bus.c port.c clock.c module.c context.c -o $@ $(LDLIBS)
tests/test_values_handlers: tests/test_values_handlers.c $(VALUES_CLUSTER_SOURCES) $(MIND_CLUSTER_SOURCES) $(BODY_CLUSTER_SOURCES) $(LANGUAGE_CLUSTER_SOURCES) $(OBSERVABILITY_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(VALUES_CLUSTER_HEADERS) $(MIND_CLUSTER_HEADERS) $(BODY_CLUSTER_HEADERS) $(LANGUAGE_CLUSTER_HEADERS) $(OBSERVABILITY_CLUSTER_HEADERS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) cognition.h port.c port.h clock.c clock.h module.c module.h context.c context.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_values_handlers.c $(VALUES_CLUSTER_SOURCES) $(MIND_CLUSTER_SOURCES) $(BODY_CLUSTER_SOURCES) $(LANGUAGE_CLUSTER_SOURCES) $(OBSERVABILITY_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) port.c clock.c module.c context.c -o $@ $(LDLIBS)
tests/test_mind_handlers: tests/test_mind_handlers.c attention.c attention.h reasoning.c reasoning.h $(MIND_CLUSTER_SOURCES) $(BODY_CLUSTER_SOURCES) $(LANGUAGE_CLUSTER_SOURCES) $(OBSERVABILITY_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(MIND_CLUSTER_HEADERS) $(BODY_CLUSTER_HEADERS) $(LANGUAGE_CLUSTER_HEADERS) $(OBSERVABILITY_CLUSTER_HEADERS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(MEMORY_CLUSTER_SOURCES) $(MEMORY_CLUSTER_HEADERS) io.c io.h speech.c speech.h semantic_web.c semantic_web.h knowledge_graph.c knowledge_graph.h event_bus.c event_bus.h port.c port.h clock.c clock.h module.c module.h context.c context.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_mind_handlers.c attention.c reasoning.c $(MIND_CLUSTER_SOURCES) $(BODY_CLUSTER_SOURCES) $(LANGUAGE_CLUSTER_SOURCES) $(OBSERVABILITY_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(MEMORY_CLUSTER_SOURCES) io.c speech.c semantic_web.c knowledge_graph.c event_bus.c port.c clock.c module.c context.c -o $@ $(LDLIBS)
tests/test_body_handlers: tests/test_body_handlers.c sense.c $(BODY_CLUSTER_SOURCES) $(LANGUAGE_CLUSTER_SOURCES) $(OBSERVABILITY_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(BODY_CLUSTER_HEADERS) $(LANGUAGE_CLUSTER_HEADERS) $(OBSERVABILITY_CLUSTER_HEADERS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) port.c port.h clock.c clock.h module.c module.h context.c context.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_body_handlers.c sense.c $(BODY_CLUSTER_SOURCES) $(LANGUAGE_CLUSTER_SOURCES) $(OBSERVABILITY_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) port.c clock.c module.c context.c -o $@ $(LDLIBS)
tests/test_language_handlers: tests/test_language_handlers.c $(LANGUAGE_CLUSTER_SOURCES) $(OBSERVABILITY_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(LANGUAGE_CLUSTER_HEADERS) $(OBSERVABILITY_CLUSTER_HEADERS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) $(MEMORY_CLUSTER_SOURCES) $(MEMORY_CLUSTER_HEADERS) io.c io.h speech.c speech.h semantic_web.c semantic_web.h knowledge_graph.c knowledge_graph.h event_bus.c event_bus.h port.c port.h clock.c clock.h module.c module.h context.c context.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_language_handlers.c $(LANGUAGE_CLUSTER_SOURCES) $(OBSERVABILITY_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(MEMORY_CLUSTER_SOURCES) io.c speech.c semantic_web.c knowledge_graph.c event_bus.c port.c clock.c module.c context.c -o $@ $(LDLIBS)
tests/test_observability_handlers: tests/test_observability_handlers.c $(OBSERVABILITY_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(OBSERVABILITY_CLUSTER_HEADERS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) port.c port.h clock.c clock.h module.c module.h context.c context.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_observability_handlers.c $(OBSERVABILITY_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) port.c clock.c module.c context.c -o $@ $(LDLIBS)
tests/test_identity_handlers: tests/test_identity_handlers.c $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) port.c port.h clock.c clock.h module.c module.h context.c context.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_identity_handlers.c $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) port.c clock.c module.c context.c -o $@ $(LDLIBS)
tests/test_diagnostics_handlers: tests/test_diagnostics_handlers.c logging.c $(DIAGNOSTICS_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_HEADERS) port.c port.h clock.c clock.h module.c module.h context.c context.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_diagnostics_handlers.c logging.c $(DIAGNOSTICS_CLUSTER_SOURCES) port.c clock.c module.c context.c -o $@ $(LDLIBS)
tests/test_ipc_handlers: tests/test_ipc_handlers.c $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) port.c port.h clock.c clock.h module.c module.h context.c context.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_ipc_handlers.c $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) port.c clock.c module.c context.c -o $@ $(LDLIBS)

tests/test_learning_baseline: tests/test_learning_baseline.c tests/learning_fixture.h cognition.c cognition.h observation.h attention.c attention.h counter_factual.c counter_factual.h curiosity.c curiosity.h semantic_web.c semantic_web.h memory.c memory.h goal.c goal.h harness.c harness.h $(PERIPHERY_SOURCES) $(PERIPHERY_HEADERS) $(MEMORY_CLUSTER_SOURCES) $(AFFECT_CLUSTER_SOURCES) $(VALUES_CLUSTER_SOURCES) $(MIND_CLUSTER_SOURCES) $(BODY_CLUSTER_SOURCES) $(LANGUAGE_CLUSTER_SOURCES) $(OBSERVABILITY_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(MEMORY_CLUSTER_HEADERS) $(AFFECT_CLUSTER_HEADERS) $(VALUES_CLUSTER_HEADERS) $(MIND_CLUSTER_HEADERS) $(BODY_CLUSTER_HEADERS) $(LANGUAGE_CLUSTER_HEADERS) $(OBSERVABILITY_CLUSTER_HEADERS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) bus.c interconnect.c interconnect_bus.c local_bus.c fabric.c kernel.c scheduler.c reactor.c logging.c timer.c clock.c module.c context.c port.c sensors.c sense.c working_memory.c router.c event_bus.c episodic_memory.c accumulators.c reasoning.c reasoning.h knowledge_graph.c knowledge_graph.h learning.c learning.h learning_bridge.c learning_bridge.h metacognition.c metacognition.h calibration.c calibration.h error.h $(COGNITION_GATEWAY_SOURCES) $(COGNITION_GATEWAY_HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_learning_baseline.c cognition.c attention.c counter_factual.c curiosity.c semantic_web.c memory.c goal.c harness.c $(PERIPHERY_SOURCES) $(MEMORY_CLUSTER_SOURCES) $(AFFECT_CLUSTER_SOURCES) $(VALUES_CLUSTER_SOURCES) $(MIND_CLUSTER_SOURCES) $(BODY_CLUSTER_SOURCES) $(LANGUAGE_CLUSTER_SOURCES) $(OBSERVABILITY_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) bus.c interconnect.c interconnect_bus.c local_bus.c fabric.c kernel.c scheduler.c reactor.c logging.c timer.c clock.c module.c context.c port.c sensors.c sense.c working_memory.c router.c event_bus.c episodic_memory.c accumulators.c reasoning.c knowledge_graph.c learning.c learning_bridge.c metacognition.c calibration.c $(COGNITION_GATEWAY_SOURCES) -o $@ $(LDLIBS)

tests/test_learning_loop: tests/test_learning_loop.c tests/learning_fixture.h cognition.c cognition.h observation.h attention.c attention.h counter_factual.c counter_factual.h curiosity.c curiosity.h semantic_web.c semantic_web.h memory.c memory.h goal.c goal.h harness.c harness.h $(PERIPHERY_SOURCES) $(PERIPHERY_HEADERS) $(MEMORY_CLUSTER_SOURCES) $(AFFECT_CLUSTER_SOURCES) $(VALUES_CLUSTER_SOURCES) $(MIND_CLUSTER_SOURCES) $(BODY_CLUSTER_SOURCES) $(LANGUAGE_CLUSTER_SOURCES) $(OBSERVABILITY_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(MEMORY_CLUSTER_HEADERS) $(AFFECT_CLUSTER_HEADERS) $(VALUES_CLUSTER_HEADERS) $(MIND_CLUSTER_HEADERS) $(BODY_CLUSTER_HEADERS) $(LANGUAGE_CLUSTER_HEADERS) $(OBSERVABILITY_CLUSTER_HEADERS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) bus.c interconnect.c interconnect_bus.c local_bus.c fabric.c kernel.c scheduler.c reactor.c logging.c timer.c clock.c module.c context.c port.c sensors.c sense.c working_memory.c router.c event_bus.c episodic_memory.c accumulators.c reasoning.c reasoning.h knowledge_graph.c knowledge_graph.h learning.c learning.h learning_bridge.c learning_bridge.h metacognition.c metacognition.h calibration.c calibration.h error.h $(COGNITION_GATEWAY_SOURCES) $(COGNITION_GATEWAY_HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_learning_loop.c cognition.c attention.c counter_factual.c curiosity.c semantic_web.c memory.c goal.c harness.c $(PERIPHERY_SOURCES) $(MEMORY_CLUSTER_SOURCES) $(AFFECT_CLUSTER_SOURCES) $(VALUES_CLUSTER_SOURCES) $(MIND_CLUSTER_SOURCES) $(BODY_CLUSTER_SOURCES) $(LANGUAGE_CLUSTER_SOURCES) $(OBSERVABILITY_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) bus.c interconnect.c interconnect_bus.c local_bus.c fabric.c kernel.c scheduler.c reactor.c logging.c timer.c clock.c module.c context.c port.c sensors.c sense.c working_memory.c router.c event_bus.c episodic_memory.c accumulators.c reasoning.c knowledge_graph.c learning.c learning_bridge.c metacognition.c calibration.c $(COGNITION_GATEWAY_SOURCES) -o $@ $(LDLIBS)

tests/test_learning_store: tests/test_learning_store.c tests/learning_fixture.h cognition.c cognition.h observation.h attention.c attention.h counter_factual.c counter_factual.h curiosity.c curiosity.h semantic_web.c semantic_web.h memory.c memory.h goal.c goal.h harness.c harness.h $(PERIPHERY_SOURCES) $(PERIPHERY_HEADERS) $(MEMORY_CLUSTER_SOURCES) $(AFFECT_CLUSTER_SOURCES) $(VALUES_CLUSTER_SOURCES) $(MIND_CLUSTER_SOURCES) $(BODY_CLUSTER_SOURCES) $(LANGUAGE_CLUSTER_SOURCES) $(OBSERVABILITY_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(MEMORY_CLUSTER_HEADERS) $(AFFECT_CLUSTER_HEADERS) $(VALUES_CLUSTER_HEADERS) $(MIND_CLUSTER_HEADERS) $(BODY_CLUSTER_HEADERS) $(LANGUAGE_CLUSTER_HEADERS) $(OBSERVABILITY_CLUSTER_HEADERS) $(IDENTITY_CLUSTER_HEADERS) $(DIAGNOSTICS_CLUSTER_HEADERS) $(IPC_CLUSTER_HEADERS) $(TIME_CLUSTER_HEADERS) $(NETWORK_CLUSTER_HEADERS) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) bus.c interconnect.c interconnect_bus.c local_bus.c fabric.c kernel.c scheduler.c reactor.c logging.c timer.c clock.c module.c context.c port.c sensors.c sense.c working_memory.c router.c event_bus.c episodic_memory.c accumulators.c reasoning.c reasoning.h knowledge_graph.c knowledge_graph.h learning.c learning.h learning_persistence.c learning_persistence.h learning_bridge.c learning_bridge.h metacognition.c metacognition.h calibration.c calibration.h error.h $(COGNITION_GATEWAY_SOURCES) $(COGNITION_GATEWAY_HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_learning_store.c cognition.c attention.c counter_factual.c curiosity.c semantic_web.c memory.c goal.c harness.c $(PERIPHERY_SOURCES) $(MEMORY_CLUSTER_SOURCES) $(AFFECT_CLUSTER_SOURCES) $(VALUES_CLUSTER_SOURCES) $(MIND_CLUSTER_SOURCES) $(BODY_CLUSTER_SOURCES) $(LANGUAGE_CLUSTER_SOURCES) $(OBSERVABILITY_CLUSTER_SOURCES) $(IDENTITY_CLUSTER_SOURCES) $(DIAGNOSTICS_CLUSTER_SOURCES) $(IPC_CLUSTER_SOURCES) $(TIME_CLUSTER_SOURCES) $(NETWORK_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) bus.c interconnect.c interconnect_bus.c local_bus.c fabric.c kernel.c scheduler.c reactor.c logging.c timer.c clock.c module.c context.c port.c sensors.c sense.c working_memory.c router.c event_bus.c episodic_memory.c accumulators.c reasoning.c knowledge_graph.c learning.c learning_persistence.c learning_bridge.c metacognition.c calibration.c $(COGNITION_GATEWAY_SOURCES) -o $@ $(LDLIBS)

$(TEST_SMOKE_BIN): tests/test_smoke.c module_registry.h x_macros.h | $(TARGET)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_smoke.c -o $@

check-source-manifest:
	python3 build_support/check_source_manifest.py

check-self-containment:
	python3 build_support/check_self_containment.py

clean:
	rm -f $(TARGET) agi.exe $(TEST_BINS) $(TEST_SMOKE_BIN) state.kb ltm.dat agi_log.txt knowledge.dat semantic_web.dat memory.dat wm.dat episodes.dat counterfactuals.dat knowledge_graph.dat learning.dat calibration.dat tests/test_pqc_quic_tls tests/test_pqc_quic_transport tests/test_pqc_identity_policy tests/test_pqc_replay_window
	rm -rf build

tests/test_pqc_identity_policy: tests/test_pqc_identity_policy.c security/pqc_identity_policy.c security/pqc_identity_policy.h interconnect_wire.h port.h
	$(CC) $(CPPFLAGS) -Isecurity $(CFLAGS) tests/test_pqc_identity_policy.c security/pqc_identity_policy.c -o $@ $$(pkg-config --cflags --libs openssl)

# Portable wire codec and real UDP loopback provider test.
tests/test_ethernet_udp: tests/test_ethernet_udp.c ethernet_udp.c interconnect_wire.c interconnect.c kernel.c scheduler.c reactor.c logging.c timer.c clock.c module.c context.c port.c router.c ethernet_udp.h interconnect_wire.h interconnect.h port.h kernel.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_ethernet_udp.c ethernet_udp.c interconnect_wire.c interconnect.c kernel.c scheduler.c reactor.c logging.c timer.c clock.c module.c context.c port.c router.c -o $@ $(LDLIBS)

# Optional PQC/QUIC TLS policy test. Requires OpenSSL 3.5+ (native QUIC API).
test-pqc: tests/test_pqc_quic_tls tests/test_pqc_quic_transport tests/test_pqc_identity_policy tests/test_pqc_replay_window
	sh tests/test_pqc_quic_tls.sh ./tests/test_pqc_quic_tls
	./tests/test_pqc_replay_window
	sh tests/test_pqc_quic_transport.sh ./tests/test_pqc_quic_transport ./tests/test_pqc_identity_policy

tests/test_pqc_quic_tls: tests/test_pqc_quic_tls.c security/pqc_quic_tls.c security/pqc_quic_tls.h
	$(CC) $(CPPFLAGS) -Isecurity $(CFLAGS) $< security/pqc_quic_tls.c -o $@ $$(pkg-config --cflags --libs openssl)

tests/test_pqc_quic_transport: tests/test_pqc_quic_transport.c security/pqc_quic_transport.c security/pqc_quic_transport.h security/pqc_quic_tls.c security/pqc_quic_tls.h security/pqc_replay_window.c security/pqc_replay_window.h security/pqc_action_gateway_adapter.c security/pqc_action_gateway_adapter.h security/pqc_identity_policy.c security/pqc_identity_policy.h action_gateway.c action_gateway.h idempotency_store.c idempotency_store.h durable_journal.c durable_journal.h permission_manager.c permission_manager.h sandbox.c sandbox.h approval_manager.c approval_manager.h circuit_breaker.c circuit_breaker.h rate_limiter.c rate_limiter.h trace_context.c trace_context.h interconnect_wire.c interconnect_wire.h
	$(CC) $(CPPFLAGS) -Isecurity $(CFLAGS) tests/test_pqc_quic_transport.c security/pqc_quic_transport.c security/pqc_quic_tls.c security/pqc_identity_policy.c security/pqc_replay_window.c security/pqc_action_gateway_adapter.c action_gateway.c idempotency_store.c durable_journal.c permission_manager.c sandbox.c approval_manager.c circuit_breaker.c rate_limiter.c trace_context.c interconnect_wire.c -o $@ $(shell pkg-config --cflags --libs openssl) -pthread -lm

tests/test_pqc_replay_window: tests/test_pqc_replay_window.c security/pqc_replay_window.c security/pqc_replay_window.h security/pqc_identity_policy.c security/pqc_identity_policy.h interconnect_wire.c interconnect_wire.h
	$(CC) $(CPPFLAGS) -Isecurity $(CFLAGS) tests/test_pqc_replay_window.c security/pqc_replay_window.c security/pqc_identity_policy.c interconnect_wire.c -o $@ $(shell pkg-config --cflags --libs openssl) -pthread
tests/test_time_handlers: tests/test_time_handlers.c $(TIME_CLUSTER_SOURCES) $(TIME_CLUSTER_HEADERS) clock.c timer.c port.c port.h module.c module.h context.c context.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_time_handlers.c $(TIME_CLUSTER_SOURCES) clock.c timer.c port.c module.c context.c -o $@ $(LDLIBS)
tests/test_network_handlers: tests/test_network_handlers.c $(NETWORK_CLUSTER_SOURCES) $(NETWORK_CLUSTER_HEADERS) clock.c clock.h port.c port.h module.c module.h context.c context.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_network_handlers.c $(NETWORK_CLUSTER_SOURCES) clock.c port.c module.c context.c -o $@ $(LDLIBS)
tests/test_transport_handlers: tests/test_transport_handlers.c $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(TRANSPORT_CLUSTER_HEADERS) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) clock.c clock.h port.c port.h module.c module.h context.c context.h error.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_transport_handlers.c $(TRANSPORT_CLUSTER_SOURCES) $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) clock.c port.c module.c context.c -o $@ $(LDLIBS)
tests/test_alerting_handlers: tests/test_alerting_handlers.c $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(ALERTING_CLUSTER_HEADERS) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) clock.c clock.h port.c port.h module.c module.h context.c context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_alerting_handlers.c $(ALERTING_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) clock.c port.c module.c context.c -o $@ $(LDLIBS)
tests/test_numeric_handlers: tests/test_numeric_handlers.c $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(NUMERIC_CLUSTER_HEADERS) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) clock.c clock.h port.c port.h module.c module.h context.c context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_numeric_handlers.c $(NUMERIC_CLUSTER_SOURCES) $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) clock.c port.c module.c context.c -o $@ $(LDLIBS)
tests/test_files_handlers: tests/test_files_handlers.c $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(FILES_CLUSTER_HEADERS) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) clock.c clock.h port.c port.h module.c module.h context.c context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_files_handlers.c $(FILES_CLUSTER_SOURCES) $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) clock.c port.c module.c context.c -o $@ $(LDLIBS)
tests/test_source_handlers: tests/test_source_handlers.c $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(SOURCE_CLUSTER_HEADERS) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) clock.c clock.h port.c port.h module.c module.h context.c context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_source_handlers.c $(SOURCE_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) clock.c port.c module.c context.c -o $@ $(LDLIBS)
tests/test_translation_handlers: tests/test_translation_handlers.c $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(TRANSLATION_CLUSTER_HEADERS) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) clock.c clock.h port.c port.h module.c module.h context.c context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_translation_handlers.c $(TRANSLATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) clock.c port.c module.c context.c -o $@ $(LDLIBS)
tests/test_function_handlers: tests/test_function_handlers.c $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(FUNCTION_CLUSTER_HEADERS) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) clock.c clock.h port.c port.h module.c module.h context.c context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_function_handlers.c $(FUNCTION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) clock.c port.c module.c context.c -o $@ $(LDLIBS)
tests/test_variable_handlers: tests/test_variable_handlers.c $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(VARIABLE_CLUSTER_HEADERS) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) clock.c clock.h port.c port.h module.c module.h context.c context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_variable_handlers.c $(VARIABLE_CLUSTER_SOURCES) $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) clock.c port.c module.c context.c -o $@ $(LDLIBS)
tests/test_type_handlers: tests/test_type_handlers.c $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(TYPE_CLUSTER_HEADERS) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) clock.c clock.h port.c port.h module.c module.h context.c context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_type_handlers.c $(TYPE_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) clock.c port.c module.c context.c -o $@ $(LDLIBS)
tests/test_contract_handlers: tests/test_contract_handlers.c $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(CONTRACT_CLUSTER_HEADERS) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) clock.c clock.h port.c port.h module.c module.h context.c context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_contract_handlers.c $(CONTRACT_CLUSTER_SOURCES) $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) clock.c port.c module.c context.c -o $@ $(LDLIBS)
tests/test_change_handlers: tests/test_change_handlers.c $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(CHANGE_CLUSTER_HEADERS) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) clock.c clock.h port.c port.h module.c module.h context.c context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_change_handlers.c $(CHANGE_CLUSTER_SOURCES) $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) clock.c port.c module.c context.c -o $@ $(LDLIBS)
tests/test_build_handlers: tests/test_build_handlers.c $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(BUILD_CLUSTER_HEADERS) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) clock.c clock.h port.c port.h module.c module.h context.c context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_build_handlers.c $(BUILD_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) clock.c port.c module.c context.c -o $@ $(LDLIBS)
tests/test_lexical_handlers: tests/test_lexical_handlers.c $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(LEXICAL_CLUSTER_HEADERS) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) clock.c clock.h port.c port.h module.c module.h context.c context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_lexical_handlers.c $(LEXICAL_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) clock.c port.c module.c context.c -o $@ $(LDLIBS)
tests/test_layout_handlers: tests/test_layout_handlers.c $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) $(LAYOUT_CLUSTER_HEADERS) $(REPRESENTATION_CLUSTER_HEADERS) clock.c clock.h port.c port.h module.c module.h context.c context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_layout_handlers.c $(LAYOUT_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_SOURCES) clock.c port.c module.c context.c -o $@ $(LDLIBS)
tests/test_representation_handlers: tests/test_representation_handlers.c $(REPRESENTATION_CLUSTER_SOURCES) $(REPRESENTATION_CLUSTER_HEADERS) clock.c clock.h port.c port.h module.c module.h context.c context.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_representation_handlers.c $(REPRESENTATION_CLUSTER_SOURCES) clock.c port.c module.c context.c -o $@ $(LDLIBS)
