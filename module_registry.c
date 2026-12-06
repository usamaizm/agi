#include "module_registry.h"
#include "kernel.h"
#include "modules.h"


#include "x.h"
#include "x_y.h"
#include "x_y_z.h"
#include "x_y_z_t.h"
#include "modules.h"
#include "server.h"
#include "constructor.h"
#include "spine.h"
#include "module_manifest.h"
#include "feature_flag.h"
#include "feature_flags.h"
#include "telemetry.h"
#include "complaints.h"
#include "health.h"
#include "health_check.h"
#include "health_checks.h"
#include "snapshot.h"
#include "snapshots.h"
#include "metric.h"
#include "metrics.h"
#include "task.h"
#include "tasks.h"


#include "ai.h"
#include "brain.h"
#include "neural.h"
#include "nervous_system.h"
#include "cognition.h"
#include "reasoning.h"
#include "thinking.h"
#include "think.h"
#include "attention.h"
#include "working_memory.h"
#include "counter_factual.h"
#include "theory_of_mind.h"
#include "autonomous.h"
#include "vocabulary.h"
#include "language.h"
#include "knowledge.h"
#include "knowledge_graph.h"
#include "consciousness.h"
#include "awareness.h"
#include "self_awareness.h"
#include "self.h"
#include "self_preservation.h"
#include "identity.h"
#include "logic.h"


#include "learning.h"
#include "learn.h"
#include "adapt.h"
#include "evolve.h"
#include "metaprogramming.h"
#include "memory.h"
#include "recall.h"
#include "improve.h"
#include "consolidation.h"


#include "emotion.h"
#include "emotions.h"
#include "heart.h"
#include "soul.h"
#include "feelings.h"
#include "faith.h"
#include "gut.h"
#include "intuition.h"


#include "goal.h"
#include "goals.h"
#include "drive.h"
#include "aspirations.h"


#include "io.h"
#include "vision.h"
#include "hearing.h"
#include "speech.h"
#include "network.h"
#include "motor.h"
#include "sense.h"
#include "sensors.h"
#include "spatial.h"


#include "walk.h"
#include "walking.h"
#include "stand.h"
#include "running.h"
#include "create.h"
#include "make.h"
#include "cleanup.h"
#include "organize.h"
#include "run.h"


#include "vitals.h"
#include "spawn.h"
#include "reproduction.h"


#include "creativity.h"
#include "confusion.h"
#include "void.h"
#include "propagation.h"
#include "programming.h"


#include "stream.h"
#include "time_module.h"
#include "history.h"
#include "date.h"
#include "sleep.h"
#include "sleeping.h"
#include "dream.h"
#include "dreams.h"


#include "read.h"
#include "write.h"
#include "notes.h"
#include "backup.h"
#include "encrypt.h"
#include "decrypt.h"
#include "translate.h"
#include "localization.h"


#include "cli.h"
#include "command.h"
#include "shell.h"
#include "terminal.h"
#include "tui.h"


#include "memset.h"
#include "clamp.h"
#include "counter.h"


#include "id.h"
#include "ids.h"
#include "identification.h"
#include "identifications.h"


#include "name.h"
#include "names.h"


#include "int.h"
#include "integer.h"
#include "number.h"
#include "numbers.h"


#include "switch.h"
#include "enum.h"
#include "consts.h"


#include "link.h"
#include "links.h"
#include "compound.h"
#include "compounds.h"
#include "function.h"
#include "functions.h"
#include "variable.h"
#include "variables.h"
#include "object.h"
#include "objects.h"
#include "struct.h"
#include "structs.h"
#include "symbol.h"
#include "symbols.h"
#include "type.h"
#include "types.h"
#include "field.h"
#include "fields.h"
#include "parameter.h"
#include "parameters.h"
#include "return_value.h"
#include "return_values.h"
#include "dependency.h"
#include "dependencies.h"
#include "invariant.h"
#include "invariants.h"
#include "contract.h"
#include "contracts.h"
#include "source_file.h"
#include "source_files.h"
#include "header_file.h"
#include "header_files.h"
#include "include.h"
#include "includes.h"
#include "macro_definition.h"
#include "macro_definitions.h"
#include "translation_unit.h"
#include "translation_units.h"
#include "namespace.h"
#include "namespaces.h"
#include "mutation.h"
#include "mutations.h"
#include "patch.h"
#include "patches.h"
#include "review.h"
#include "reviews.h"


#include "track.h"
#include "tracking.h"


#include "scan.h"
#include "scanning.h"


#include "event.h"
#include "event_log.h"
#include "event_bus.h"
#include "evaluator.h"
#include "scheduler.h"
#include "resource_budget.h"
#include "world_model.h"
#include "episodic_memory.h"
#include "semantic_memory.h"
#include "self_improvement_proposal.h"
#include "experiments.h"
#include "audit.h"


#include "ipc.h"
#include "ports.h"
#include "pipes.h"
#include "pipe.h"
#include "pipeline.h"
#include "pipelines.h"
#include "message.h"
#include "messages.h"
#include "messaging.h"
#include "messenger.h"


#include "networks.h"
#include "internet.h"
#include "http.h"
#include "https.h"
#include "ip.h"
#include "ipv4.h"
#include "ipv6.h"
#include "tcp.h"
#include "socket.h"
#include "sockets.h"
#include "i2p.h"
#include "p2p.h"


#include "morals.h"
#include "ethics.h"
#include "danger.h"
#include "safety.h"
#include "restrict.h"
#include "restriction.h"
#include "restrictions.h"


#include "alert.h"
#include "alertness.h"
#include "warning.h"
#include "warnings.h"


#include "calendar.h"


#include "macro.h"
#include "macros.h"


#include "logging.h"


#include "compile.h"
#include "compiler.h"
#include "compiling.h"


#include "dispatch.h"
#include "send.h"
#include "receive.h"


#include "error.h"
#include "errors.h"
#include "agent.h"
#include "agents.h"
#include "log.h"
#include "logs.h"


#include "token.h"
#include "tokens.h"


#include "test.h"


#include "container.h"
#include "containers.h"


#include "construct.h"


#include "x_macro.h"



extern void x_macros_init(void*);
extern void x_macros_run(void*);
extern void x_macros_cleanup(void*);
extern void* x_macros_module_state(void);
extern Module* x_macros_module(void);


#include "values.h"
#include "value.h"


#include "bitfield.h"


#include "jump.h"


#include "void_pointer.h"


#include "case_range.h"


#include "complex_numbers.h"


#include "unused.h"


#include "flex_array.h"
#include "token_paste.h"


#include "deprecated.h"
#include "must_check.h"
#include "path_hint.h"


#include "branch.h"
#include "noreturn.h"
#include "alignment.h"
#include "pack.h"
#include "offset.h"
#include "scope.h"
#include "format.h"
#include "weak.h"


#include "api.h"
#include "config.h"
#include "events.h"
#include "tests.h"
#include "registry.h"
#include "capabilities.h"
#include "reactor.h"
#include "clock.h"
#include "timer.h"
#include "neuron.h"
#include "synapse.h"
#include "metacognition.h"
#include "calibration.h"
#include "accumulators.h"
#include "code_generation.h"
#include "router.h"

#include <stdio.h>
#include <string.h>

#define MODULE_ENTRY(ptok, runfn) PORT_##ptok,
const char* const module_port_names[] = {
    #include "x_macros.h"
};
#undef MODULE_ENTRY

typedef char module_registry_capacity_check[
    (sizeof(module_port_names) / sizeof(module_port_names[0]) <= MAX_PORTS) ? 1 : -1
];

static int dummy_handler(const Message* msg) {
    (void)msg;
    return 0;
}

static void* module_registry_lookup_state(const char* name) {
    if (!name) return NULL;
    if (strcmp(name, "x") == 0) return x_module_state();
    if (strcmp(name, "x_y") == 0) return x_y_module_state();
    if (strcmp(name, "x_y_z") == 0) return x_y_z_module_state();
    if (strcmp(name, "x_y_z_t") == 0) return x_y_z_t_module_state();
    if (strcmp(name, "modules") == 0) return modules_module_state();
    if (strcmp(name, "server") == 0) return server_module_state();
    if (strcmp(name, "constructor") == 0) return constructor_module_state();
    if (strcmp(name, "spine") == 0) return spine_module_state();
    if (strcmp(name, "module_manifest") == 0) return module_manifest_module_state();
    if (strcmp(name, "feature_flag") == 0) return feature_flag_module_state();
    if (strcmp(name, "feature_flags") == 0) return feature_flags_module_state();
    if (strcmp(name, "telemetry") == 0) return telemetry_module_state();
    if (strcmp(name, "complaints") == 0) return complaints_module_state();
    if (strcmp(name, "health") == 0) return health_module_state();
    if (strcmp(name, "health_check") == 0) return health_check_module_state();
    if (strcmp(name, "health_checks") == 0) return health_checks_module_state();
    if (strcmp(name, "snapshot") == 0) return snapshot_module_state();
    if (strcmp(name, "snapshots") == 0) return snapshots_module_state();
    if (strcmp(name, "metric") == 0) return metric_module_state();
    if (strcmp(name, "metrics") == 0) return metrics_module_state();
    if (strcmp(name, "task") == 0) return task_module_state();
    if (strcmp(name, "tasks") == 0) return tasks_module_state();
    if (strcmp(name, "ai") == 0) return ai_module_state();
    if (strcmp(name, "brain") == 0) return brain_module_state();
    if (strcmp(name, "neural") == 0) return neural_module_state();
    if (strcmp(name, "nervous_system") == 0) return nervous_system_module_state();
    if (strcmp(name, "cognition") == 0) return cognition_module_state();
    if (strcmp(name, "reasoning") == 0) return reasoning_module_state();
    if (strcmp(name, "thinking") == 0) return thinking_module_state();
    if (strcmp(name, "think") == 0) return think_module_state();
    if (strcmp(name, "attention") == 0) return attention_module_state();
    if (strcmp(name, "working_memory") == 0) return working_memory_module_state();
    if (strcmp(name, "counter_factual") == 0) return counter_factual_module_state();
    if (strcmp(name, "theory_of_mind") == 0) return theory_of_mind_module_state();
    if (strcmp(name, "autonomous") == 0) return autonomous_module_state();
    if (strcmp(name, "vocabulary") == 0) return vocabulary_module_state();
    if (strcmp(name, "language") == 0) return language_module_state();
    if (strcmp(name, "knowledge") == 0) return knowledge_module_state();
    if (strcmp(name, "knowledge_graph") == 0) return knowledge_graph_module_state();
    if (strcmp(name, "consciousness") == 0) return consciousness_module_state();
    if (strcmp(name, "awareness") == 0) return awareness_module_state();
    if (strcmp(name, "self_awareness") == 0) return self_awareness_module_state();
    if (strcmp(name, "self") == 0) return self_module_state();
    if (strcmp(name, "self_preservation") == 0) return self_preservation_module_state();
    if (strcmp(name, "identity") == 0) return identity_module_state();
    if (strcmp(name, "logic") == 0) return logic_module_state();
    if (strcmp(name, "learning") == 0) return learning_module_state();
    if (strcmp(name, "learn") == 0) return learn_module_state();
    if (strcmp(name, "adapt") == 0) return adapt_module_state();
    if (strcmp(name, "evolve") == 0) return evolve_module_state();
    if (strcmp(name, "metaprogramming") == 0) return metapgm_module_state();
    if (strcmp(name, "memory") == 0) return memory_module_state();
    if (strcmp(name, "recall") == 0) return recall_module_state();
    if (strcmp(name, "improve") == 0) return improve_module_state();
    if (strcmp(name, "consolidation") == 0) return consolidation_module_state();
    if (strcmp(name, "emotion") == 0) return emotion_module_state();
    if (strcmp(name, "emotions") == 0) return emotions_module_state();
    if (strcmp(name, "heart") == 0) return heart_module_state();
    if (strcmp(name, "soul") == 0) return soul_module_state();
    if (strcmp(name, "feelings") == 0) return feelings_module_state();
    if (strcmp(name, "faith") == 0) return faith_module_state();
    if (strcmp(name, "gut") == 0) return gut_module_state();
    if (strcmp(name, "intuition") == 0) return intuition_module_state();
    if (strcmp(name, "goal") == 0) return goal_module_state();
    if (strcmp(name, "goals") == 0) return goals_module_state();
    if (strcmp(name, "drive") == 0) return drive_module_state();
    if (strcmp(name, "aspirations") == 0) return aspirations_module_state();
    if (strcmp(name, "io") == 0) return io_module_state();
    if (strcmp(name, "vision") == 0) return vision_module_state();
    if (strcmp(name, "hearing") == 0) return hearing_module_state();
    if (strcmp(name, "speech") == 0) return speech_module_state();
    if (strcmp(name, "network") == 0) return network_module_state();
    if (strcmp(name, "motor") == 0) return motor_module_state();
    if (strcmp(name, "sense") == 0) return sense_module_state();
    if (strcmp(name, "sensors") == 0) return sensors_module_state();
    if (strcmp(name, "spatial") == 0) return spatial_module_state();
    if (strcmp(name, "walk") == 0) return walk_module_state();
    if (strcmp(name, "walking") == 0) return walking_module_state();
    if (strcmp(name, "stand") == 0) return stand_module_state();
    if (strcmp(name, "running") == 0) return running_module_state();
    if (strcmp(name, "create") == 0) return create_module_state();
    if (strcmp(name, "make") == 0) return make_module_state();
    if (strcmp(name, "cleanup") == 0) return cleanup_module_state();
    if (strcmp(name, "organize") == 0) return organize_module_state();
    if (strcmp(name, "run") == 0) return run_module_state();
    if (strcmp(name, "vitals") == 0) return vitals_module_state();
    if (strcmp(name, "spawn") == 0) return spawn_module_state();
    if (strcmp(name, "reproduction") == 0) return reproduction_module_state();
    if (strcmp(name, "creativity") == 0) return creativity_module_state();
    if (strcmp(name, "confusion") == 0) return confusion_module_state();
    if (strcmp(name, "void") == 0) return void_module_state();
    if (strcmp(name, "propagation") == 0) return propagation_module_state();
    if (strcmp(name, "programming") == 0) return programming_module_state();
    if (strcmp(name, "stream") == 0) return stream_module_state();
    if (strcmp(name, "time") == 0) return time_module_module_state();
    if (strcmp(name, "history") == 0) return history_module_state();
    if (strcmp(name, "date") == 0) return date_module_state();
    if (strcmp(name, "sleep") == 0) return sleep_module_state();
    if (strcmp(name, "sleeping") == 0) return sleeping_module_state();
    if (strcmp(name, "dream") == 0) return dream_module_state();
    if (strcmp(name, "dreams") == 0) return dreams_module_state();
    if (strcmp(name, "read") == 0) return read_module_state();
    if (strcmp(name, "write") == 0) return write_module_state();
    if (strcmp(name, "notes") == 0) return notes_module_state();
    if (strcmp(name, "backup") == 0) return backup_module_state();
    if (strcmp(name, "encrypt") == 0) return encrypt_module_state();
    if (strcmp(name, "decrypt") == 0) return decrypt_module_state();
    if (strcmp(name, "translate") == 0) return translate_module_state();
    if (strcmp(name, "localization") == 0) return localization_module_state();
    if (strcmp(name, "cli") == 0) return cli_module_state();
    if (strcmp(name, "command") == 0) return command_module_state();
    if (strcmp(name, "shell") == 0) return shell_module_state();
    if (strcmp(name, "terminal") == 0) return terminal_module_state();
    if (strcmp(name, "tui") == 0) return tui_module_state();
    if (strcmp(name, "memset") == 0) return memset_module_state();
    if (strcmp(name, "clamp") == 0) return clamp_module_state();
    if (strcmp(name, "counter") == 0) return counter_module_state();
    if (strcmp(name, "id") == 0) return id_module_state();
    if (strcmp(name, "ids") == 0) return ids_module_state();
    if (strcmp(name, "identification") == 0) return identification_module_state();
    if (strcmp(name, "identifications") == 0) return identifications_module_state();
    if (strcmp(name, "name") == 0) return name_module_state();
    if (strcmp(name, "names") == 0) return names_module_state();
    if (strcmp(name, "int") == 0) return int_module_state();
    if (strcmp(name, "integer") == 0) return integer_module_state();
    if (strcmp(name, "number") == 0) return number_module_state();
    if (strcmp(name, "numbers") == 0) return numbers_module_state();
    if (strcmp(name, "switch") == 0) return switch_module_state();
    if (strcmp(name, "enum") == 0) return enum_module_state();
    if (strcmp(name, "consts") == 0) return consts_module_state();
    if (strcmp(name, "link") == 0) return link_module_state();
    if (strcmp(name, "links") == 0) return links_module_state();
    if (strcmp(name, "compound") == 0) return compound_module_state();
    if (strcmp(name, "compounds") == 0) return compounds_module_state();
    if (strcmp(name, "function") == 0) return function_module_state();
    if (strcmp(name, "functions") == 0) return functions_module_state();
    if (strcmp(name, "variable") == 0) return variable_module_state();
    if (strcmp(name, "variables") == 0) return variables_module_state();
    if (strcmp(name, "object") == 0) return object_module_state();
    if (strcmp(name, "objects") == 0) return objects_module_state();
    if (strcmp(name, "struct") == 0) return struct_module_state();
    if (strcmp(name, "structs") == 0) return structs_module_state();
    if (strcmp(name, "symbol") == 0) return symbol_module_state();
    if (strcmp(name, "symbols") == 0) return symbols_module_state();
    if (strcmp(name, "type") == 0) return type_module_state();
    if (strcmp(name, "types") == 0) return types_module_state();
    if (strcmp(name, "field") == 0) return field_module_state();
    if (strcmp(name, "fields") == 0) return fields_module_state();
    if (strcmp(name, "parameter") == 0) return parameter_module_state();
    if (strcmp(name, "parameters") == 0) return parameters_module_state();
    if (strcmp(name, "return_value") == 0) return return_value_module_state();
    if (strcmp(name, "return_values") == 0) return return_values_module_state();
    if (strcmp(name, "dependency") == 0) return dependency_module_state();
    if (strcmp(name, "dependencies") == 0) return dependencies_module_state();
    if (strcmp(name, "invariant") == 0) return invariant_module_state();
    if (strcmp(name, "invariants") == 0) return invariants_module_state();
    if (strcmp(name, "contract") == 0) return contract_module_state();
    if (strcmp(name, "contracts") == 0) return contracts_module_state();
    if (strcmp(name, "source_file") == 0) return source_file_module_state();
    if (strcmp(name, "source_files") == 0) return source_files_module_state();
    if (strcmp(name, "header_file") == 0) return header_file_module_state();
    if (strcmp(name, "header_files") == 0) return header_files_module_state();
    if (strcmp(name, "include") == 0) return include_module_state();
    if (strcmp(name, "includes") == 0) return includes_module_state();
    if (strcmp(name, "macro_definition") == 0) return macro_definition_module_state();
    if (strcmp(name, "macro_definitions") == 0) return macro_definitions_module_state();
    if (strcmp(name, "translation_unit") == 0) return translation_unit_module_state();
    if (strcmp(name, "translation_units") == 0) return translation_units_module_state();
    if (strcmp(name, "namespace") == 0) return namespace_module_state();
    if (strcmp(name, "namespaces") == 0) return namespaces_module_state();
    if (strcmp(name, "mutation") == 0) return mutation_module_state();
    if (strcmp(name, "mutations") == 0) return mutations_module_state();
    if (strcmp(name, "patch") == 0) return patch_module_state();
    if (strcmp(name, "patches") == 0) return patches_module_state();
    if (strcmp(name, "review") == 0) return review_module_state();
    if (strcmp(name, "reviews") == 0) return reviews_module_state();
    if (strcmp(name, "track") == 0) return track_module_state();
    if (strcmp(name, "tracking") == 0) return tracking_module_state();
    if (strcmp(name, "scan") == 0) return scan_module_state();
    if (strcmp(name, "scanning") == 0) return scanning_module_state();
    if (strcmp(name, "event") == 0) return event_module_state();
    if (strcmp(name, "event_log") == 0) return event_log_module_state();
    if (strcmp(name, "event_bus") == 0) return event_bus_module_state();
    if (strcmp(name, "evaluator") == 0) return evaluator_module_state();
    if (strcmp(name, "scheduler") == 0) return scheduler_module_state();
    if (strcmp(name, "resource_budget") == 0) return resource_budget_module_state();
    if (strcmp(name, "world_model") == 0) return world_model_module_state();
    if (strcmp(name, "episodic_memory") == 0) return episodic_memory_module_state();
    if (strcmp(name, "semantic_memory") == 0) return semantic_memory_module_state();
    if (strcmp(name, "self_improvement_proposal") == 0) return self_improvement_proposal_module_state();
    if (strcmp(name, "experiments") == 0) return experiments_module_state();
    if (strcmp(name, "audit") == 0) return audit_module_state();
    if (strcmp(name, "ipc") == 0) return ipc_module_state();
    if (strcmp(name, "ports") == 0) return ports_module_state();
    if (strcmp(name, "pipe") == 0) return pipes_connection_state();
    if (strcmp(name, "pipes") == 0) return pipes_module_state();
    if (strcmp(name, "pipeline") == 0) return pipeline_module_state();
    if (strcmp(name, "pipelines") == 0) return pipelines_module_state();
    if (strcmp(name, "message") == 0) return message_module_state();
    if (strcmp(name, "messages") == 0) return messages_module_state();
    if (strcmp(name, "messaging") == 0) return messaging_module_state();
    if (strcmp(name, "messenger") == 0) return messenger_module_state();
    if (strcmp(name, "networks") == 0) return networks_module_state();
    if (strcmp(name, "internet") == 0) return internet_module_state();
    if (strcmp(name, "http") == 0) return http_module_state();
    if (strcmp(name, "https") == 0) return https_module_state();
    if (strcmp(name, "ip") == 0) return ip_module_state();
    if (strcmp(name, "ipv4") == 0) return ipv4_module_state();
    if (strcmp(name, "ipv6") == 0) return ipv6_module_state();
    if (strcmp(name, "tcp") == 0) return tcp_module_state();
    if (strcmp(name, "socket") == 0) return socket_module_state();
    if (strcmp(name, "sockets") == 0) return sockets_module_state();
    if (strcmp(name, "i2p") == 0) return i2p_module_state();
    if (strcmp(name, "p2p") == 0) return p2p_module_state();
    if (strcmp(name, "morals") == 0) return morals_module_state();
    if (strcmp(name, "ethics") == 0) return ethics_module_state();
    if (strcmp(name, "danger") == 0) return danger_module_state();
    if (strcmp(name, "safety") == 0) return safety_module_state();
    if (strcmp(name, "restrict") == 0) return restrict_module_state();
    if (strcmp(name, "restriction") == 0) return restriction_module_state();
    if (strcmp(name, "restrictions") == 0) return restrictions_module_state();
    if (strcmp(name, "alert") == 0) return alert_module_state();
    if (strcmp(name, "alertness") == 0) return alertness_module_state();
    if (strcmp(name, "warning") == 0) return warning_module_state();
    if (strcmp(name, "warnings") == 0) return warnings_module_state();
    if (strcmp(name, "macro") == 0) return macro_module_state();
    if (strcmp(name, "macros") == 0) return macros_module_state();
    if (strcmp(name, "logging") == 0) return logging_module_state();
    if (strcmp(name, "compile") == 0) return compile_module_state();
    if (strcmp(name, "compiler") == 0) return compiler_module_state();
    if (strcmp(name, "compiling") == 0) return compiling_module_state();
    if (strcmp(name, "dispatch") == 0) return dispatch_module_state();
    if (strcmp(name, "send") == 0) return send_module_state();
    if (strcmp(name, "receive") == 0) return receive_module_state();
    if (strcmp(name, "calendar") == 0) return calendar_module_state();
    if (strcmp(name, "error") == 0) return error_module_state();
    if (strcmp(name, "errors") == 0) return errors_module_state();
    if (strcmp(name, "agent") == 0) return agent_module_state();
    if (strcmp(name, "agents") == 0) return agents_module_state();
    if (strcmp(name, "log") == 0) return log_module_state();
    if (strcmp(name, "logs") == 0) return logs_module_state();
    if (strcmp(name, "token") == 0) return token_module_state();
    if (strcmp(name, "tokens") == 0) return tokens_module_state();
    if (strcmp(name, "test") == 0) return test_module_state();
    if (strcmp(name, "container") == 0) return container_module_state();
    if (strcmp(name, "containers") == 0) return containers_module_state();
    if (strcmp(name, "construct") == 0) return construct_module_state();
    if (strcmp(name, "x_macro") == 0) return x_macro_module_state();
    if (strcmp(name, "x_macros") == 0) return x_macros_module_state();
    if (strcmp(name, "values") == 0) return values_module_state();
    if (strcmp(name, "value") == 0) return value_module_state();
    if (strcmp(name, "bitfield") == 0) return bitfield_module_state();
    if (strcmp(name, "jump") == 0) return jump_module_state();
    if (strcmp(name, "void_pointer") == 0) return void_pointer_module_state();
    if (strcmp(name, "case_range") == 0) return case_range_module_state();
    if (strcmp(name, "complex_numbers") == 0) return complex_numbers_module_state();
    if (strcmp(name, "unused") == 0) return unused_module_state();
    if (strcmp(name, "flex_array") == 0) return flex_array_module_state();
    if (strcmp(name, "token_paste") == 0) return token_paste_module_state();
    if (strcmp(name, "deprecated") == 0) return deprecated_module_state();
    if (strcmp(name, "must_check") == 0) return must_check_module_state();
    if (strcmp(name, "path_hint") == 0) return path_hint_module_state();
    if (strcmp(name, "branch") == 0) return branch_module_state();
    if (strcmp(name, "noreturn") == 0) return noreturn_module_state();
    if (strcmp(name, "alignment") == 0) return alignment_module_state();
    if (strcmp(name, "pack") == 0) return pack_module_state();
    if (strcmp(name, "offset") == 0) return offset_module_state();
    if (strcmp(name, "scope") == 0) return scope_module_state();
    if (strcmp(name, "format") == 0) return format_module_state();
    if (strcmp(name, "weak") == 0) return weak_module_state();
    if (strcmp(name, "api") == 0) return api_module_state();
    if (strcmp(name, "config") == 0) return config_module_state();
    if (strcmp(name, "reactor") == 0) return reactor_module_state();
    if (strcmp(name, "clock") == 0) return clock_module_state();
    if (strcmp(name, "timer") == 0) return timer_module_state();
    if (strcmp(name, "neuron") == 0) return neuron_module_state();
    if (strcmp(name, "synapse") == 0) return synapse_module_state();
    if (strcmp(name, "metacognition") == 0) return metacognition_module_state();
    if (strcmp(name, "calibration") == 0) return calibration_module_state();
    if (strcmp(name, "accumulators") == 0) return accumulators_module_state();
    if (strcmp(name, "code_generation") == 0) return code_generation_module_state();
    if (strcmp(name, "router") == 0) return router_module_state();
    if (strcmp(name, "capabilities") == 0) return capabilities_module_state();
    if (strcmp(name, "registry") == 0) return registry_module_state();
    if (strcmp(name, "tests") == 0) return tests_module_state();
    if (strcmp(name, "events") == 0) return events_module_state();
    return NULL;
}

#define REG(mod, port, run_fn) do { \
    mod.run_autonomous = run_fn; \
    if (kernel_register_module(port, &mod) < 0) { \
        fprintf(stderr, "[ModuleRegistry] Failed to register '%s'.\n", port); \
        registration_failures++; \
    } \
} while(0)

int module_registry_register_all(void) {
    KernelModule mod = {0};
    int registration_failures = 0;
    const int declared_count = (int)(sizeof(module_port_names) / sizeof(module_port_names[0]));
    mod.handle_message = dummy_handler;

    #define MODULE_ENTRY(ptok, runfn) REG(mod, PORT_##ptok, runfn);
    #include "x_macros.h"

    int count = kernel_module_count();
    for (int i = 0; i < count; i++) {
        const char* mname = kernel_module_name(i);
        void* st = module_registry_lookup_state(mname);
        if (st) {
            kernel_set_module_state(mname, st);
        }
    }

    int registered_count = kernel_module_count();
    printf("[ModuleRegistry] Registered %d of %d modules (%d failures).\n",
           registered_count, declared_count, registration_failures);
    int missing_count = declared_count > registered_count ? declared_count - registered_count : 0;
    return registration_failures + missing_count;
}

int module_registry_init_by_name(const char* name) {
    if (!name) return -1;
    if (strcmp(name, "x") == 0) { Module* m = x_module(); module_init(m); return 0; }
    if (strcmp(name, "x_y") == 0) { Module* m = x_y_module(); module_init(m); return 0; }
    if (strcmp(name, "x_y_z") == 0) { Module* m = x_y_z_module(); module_init(m); return 0; }
    if (strcmp(name, "x_y_z_t") == 0) { Module* m = x_y_z_t_module(); module_init(m); return 0; }
    if (strcmp(name, "modules") == 0) { Module* m = modules_get_module(); module_init(m); return 0; }
    if (strcmp(name, "server") == 0) { Module* m = server_get_module(); module_init(m); return 0; }
    if (strcmp(name, "constructor") == 0) { Module* m = constructor_module(); module_init(m); return 0; }
    if (strcmp(name, "spine") == 0) { Module* m = spine_module(); module_init(m); return 0; }
    if (strcmp(name, "module_manifest") == 0) { Module* m = module_manifest_module(); module_init(m); return 0; }
    if (strcmp(name, "feature_flag") == 0) { Module* m = feature_flag_module(); module_init(m); return 0; }
    if (strcmp(name, "feature_flags") == 0) { Module* m = feature_flags_module(); module_init(m); return 0; }
    if (strcmp(name, "telemetry") == 0) { Module* m = telemetry_module(); module_init(m); return 0; }
    if (strcmp(name, "complaints") == 0) { Module* m = complaints_module(); module_init(m); return 0; }
    if (strcmp(name, "health") == 0) { Module* m = health_module(); module_init(m); return 0; }
    if (strcmp(name, "health_check") == 0) { Module* m = health_check_module(); module_init(m); return 0; }
    if (strcmp(name, "health_checks") == 0) { Module* m = health_checks_module(); module_init(m); return 0; }
    if (strcmp(name, "snapshot") == 0) { Module* m = snapshot_module(); module_init(m); return 0; }
    if (strcmp(name, "snapshots") == 0) { Module* m = snapshots_module(); module_init(m); return 0; }
    if (strcmp(name, "metric") == 0) { Module* m = metric_module(); module_init(m); return 0; }
    if (strcmp(name, "metrics") == 0) { Module* m = metrics_module(); module_init(m); return 0; }
    if (strcmp(name, "task") == 0) { Module* m = task_module(); module_init(m); return 0; }
    if (strcmp(name, "tasks") == 0) { Module* m = tasks_module(); module_init(m); return 0; }
    if (strcmp(name, "ai") == 0) { Module* m = ai_module(); module_init(m); return 0; }
    if (strcmp(name, "brain") == 0) { Module* m = brain_module(); module_init(m); return 0; }
    if (strcmp(name, "neural") == 0) { Module* m = neural_module(); module_init(m); return 0; }
    if (strcmp(name, "nervous_system") == 0) { Module* m = nervous_system_module(); module_init(m); return 0; }
    if (strcmp(name, "cognition") == 0) { Module* m = cognition_module(); module_init(m); return 0; }
    if (strcmp(name, "reasoning") == 0) { Module* m = reasoning_module(); module_init(m); return 0; }
    if (strcmp(name, "thinking") == 0) { Module* m = thinking_module(); module_init(m); return 0; }
    if (strcmp(name, "think") == 0) { Module* m = think_module(); module_init(m); return 0; }
    if (strcmp(name, "attention") == 0) { Module* m = attention_module(); module_init(m); return 0; }
    if (strcmp(name, "working_memory") == 0) { Module* m = working_memory_module(); module_init(m); return 0; }
    if (strcmp(name, "counter_factual") == 0) { Module* m = counter_factual_module(); module_init(m); return 0; }
    if (strcmp(name, "theory_of_mind") == 0) { Module* m = theory_of_mind_module(); module_init(m); return 0; }
    if (strcmp(name, "autonomous") == 0) { Module* m = autonomous_module(); module_init(m); return 0; }
    if (strcmp(name, "vocabulary") == 0) { Module* m = vocabulary_module(); module_init(m); return 0; }
    if (strcmp(name, "language") == 0) { Module* m = language_module(); module_init(m); return 0; }
    if (strcmp(name, "knowledge") == 0) { Module* m = knowledge_module(); module_init(m); return 0; }
    if (strcmp(name, "knowledge_graph") == 0) { Module* m = knowledge_graph_module(); module_init(m); return 0; }
    if (strcmp(name, "consciousness") == 0) { Module* m = consciousness_module(); module_init(m); return 0; }
    if (strcmp(name, "awareness") == 0) { Module* m = awareness_module(); module_init(m); return 0; }
    if (strcmp(name, "self_awareness") == 0) { Module* m = self_awareness_module(); module_init(m); return 0; }
    if (strcmp(name, "self") == 0) { Module* m = self_module(); module_init(m); return 0; }
    if (strcmp(name, "self_preservation") == 0) { Module* m = self_preservation_module(); module_init(m); return 0; }
    if (strcmp(name, "identity") == 0) { Module* m = identity_module(); module_init(m); return 0; }
    if (strcmp(name, "logic") == 0) { Module* m = logic_module(); module_init(m); return 0; }
    if (strcmp(name, "learning") == 0) { Module* m = learning_module(); module_init(m); return 0; }
    if (strcmp(name, "learn") == 0) { Module* m = learn_module(); module_init(m); return 0; }
    if (strcmp(name, "adapt") == 0) { Module* m = adapt_module(); module_init(m); return 0; }
    if (strcmp(name, "evolve") == 0) { Module* m = evolve_module(); module_init(m); return 0; }
    if (strcmp(name, "metaprogramming") == 0) { Module* m = metapgm_module(); module_init(m); return 0; }
    if (strcmp(name, "memory") == 0) { Module* m = memory_module(); module_init(m); return 0; }
    if (strcmp(name, "recall") == 0) { Module* m = recall_module(); module_init(m); return 0; }
    if (strcmp(name, "improve") == 0) { Module* m = improve_module(); module_init(m); return 0; }
    if (strcmp(name, "consolidation") == 0) { Module* m = consolidation_module(); module_init(m); return 0; }
    if (strcmp(name, "emotion") == 0) { Module* m = emotion_module(); module_init(m); return 0; }
    if (strcmp(name, "emotions") == 0) { Module* m = emotions_module(); module_init(m); return 0; }
    if (strcmp(name, "heart") == 0) { Module* m = heart_module(); module_init(m); return 0; }
    if (strcmp(name, "soul") == 0) { Module* m = soul_module(); module_init(m); return 0; }
    if (strcmp(name, "feelings") == 0) { Module* m = feelings_module(); module_init(m); return 0; }
    if (strcmp(name, "faith") == 0) { Module* m = faith_module(); module_init(m); return 0; }
    if (strcmp(name, "gut") == 0) { Module* m = gut_module(); module_init(m); return 0; }
    if (strcmp(name, "intuition") == 0) { Module* m = intuition_module(); module_init(m); return 0; }
    if (strcmp(name, "goal") == 0) { Module* m = goal_module(); module_init(m); return 0; }
    if (strcmp(name, "goals") == 0) { Module* m = goals_module(); module_init(m); return 0; }
    if (strcmp(name, "drive") == 0) { Module* m = drive_module(); module_init(m); return 0; }
    if (strcmp(name, "aspirations") == 0) { Module* m = aspirations_module(); module_init(m); return 0; }
    if (strcmp(name, "io") == 0) { Module* m = io_module(); module_init(m); return 0; }
    if (strcmp(name, "vision") == 0) { Module* m = vision_module(); module_init(m); return 0; }
    if (strcmp(name, "hearing") == 0) { Module* m = hearing_module(); module_init(m); return 0; }
    if (strcmp(name, "speech") == 0) { Module* m = speech_module(); module_init(m); return 0; }
    if (strcmp(name, "network") == 0) { Module* m = network_module(); module_init(m); return 0; }
    if (strcmp(name, "motor") == 0) { Module* m = motor_module(); module_init(m); return 0; }
    if (strcmp(name, "sense") == 0) { Module* m = sense_module(); module_init(m); return 0; }
    if (strcmp(name, "sensors") == 0) { Module* m = sensors_module(); module_init(m); return 0; }
    if (strcmp(name, "spatial") == 0) { Module* m = spatial_module(); module_init(m); return 0; }
    if (strcmp(name, "walk") == 0) { Module* m = walk_module(); module_init(m); return 0; }
    if (strcmp(name, "walking") == 0) { Module* m = walking_module(); module_init(m); return 0; }
    if (strcmp(name, "stand") == 0) { Module* m = stand_module(); module_init(m); return 0; }
    if (strcmp(name, "running") == 0) { Module* m = running_module(); module_init(m); return 0; }
    if (strcmp(name, "create") == 0) { Module* m = create_module(); module_init(m); return 0; }
    if (strcmp(name, "make") == 0) { Module* m = make_module(); module_init(m); return 0; }
    if (strcmp(name, "cleanup") == 0) { Module* m = cleanup_module(); module_init(m); return 0; }
    if (strcmp(name, "organize") == 0) { Module* m = organize_module(); module_init(m); return 0; }
    if (strcmp(name, "run") == 0) { Module* m = run_module(); module_init(m); return 0; }
    if (strcmp(name, "vitals") == 0) { Module* m = vitals_module(); module_init(m); return 0; }
    if (strcmp(name, "spawn") == 0) { Module* m = spawn_module(); module_init(m); return 0; }
    if (strcmp(name, "reproduction") == 0) { Module* m = reproduction_module(); module_init(m); return 0; }
    if (strcmp(name, "creativity") == 0) { Module* m = creativity_module(); module_init(m); return 0; }
    if (strcmp(name, "confusion") == 0) { Module* m = confusion_module(); module_init(m); return 0; }
    if (strcmp(name, "void") == 0) { Module* m = void_module(); module_init(m); return 0; }
    if (strcmp(name, "propagation") == 0) { Module* m = propagation_module(); module_init(m); return 0; }
    if (strcmp(name, "programming") == 0) { Module* m = programming_module(); module_init(m); return 0; }
    if (strcmp(name, "stream") == 0) { Module* m = stream_module(); module_init(m); return 0; }
    if (strcmp(name, "time") == 0) { Module* m = time_module_module(); module_init(m); return 0; }
    if (strcmp(name, "history") == 0) { Module* m = history_module(); module_init(m); return 0; }
    if (strcmp(name, "date") == 0) { Module* m = date_module(); module_init(m); return 0; }
    if (strcmp(name, "sleep") == 0) { Module* m = sleep_module(); module_init(m); return 0; }
    if (strcmp(name, "sleeping") == 0) { Module* m = sleeping_module(); module_init(m); return 0; }
    if (strcmp(name, "dream") == 0) { Module* m = dream_module(); module_init(m); return 0; }
    if (strcmp(name, "dreams") == 0) { Module* m = dreams_module(); module_init(m); return 0; }
    if (strcmp(name, "read") == 0) { Module* m = read_module(); module_init(m); return 0; }
    if (strcmp(name, "write") == 0) { Module* m = write_module(); module_init(m); return 0; }
    if (strcmp(name, "notes") == 0) { Module* m = notes_module(); module_init(m); return 0; }
    if (strcmp(name, "backup") == 0) { Module* m = backup_module(); module_init(m); return 0; }
    if (strcmp(name, "encrypt") == 0) { Module* m = encrypt_module(); module_init(m); return 0; }
    if (strcmp(name, "decrypt") == 0) { Module* m = decrypt_module(); module_init(m); return 0; }
    if (strcmp(name, "translate") == 0) { Module* m = translate_module(); module_init(m); return 0; }
    if (strcmp(name, "localization") == 0) { Module* m = localization_module(); module_init(m); return 0; }
    if (strcmp(name, "cli") == 0) { Module* m = cli_module(); module_init(m); return 0; }
    if (strcmp(name, "command") == 0) { Module* m = command_module(); module_init(m); return 0; }
    if (strcmp(name, "shell") == 0) { Module* m = shell_module(); module_init(m); return 0; }
    if (strcmp(name, "terminal") == 0) { Module* m = terminal_module(); module_init(m); return 0; }
    if (strcmp(name, "tui") == 0) { Module* m = tui_module(); module_init(m); return 0; }
    if (strcmp(name, "memset") == 0) { Module* m = memset_module(); module_init(m); return 0; }
    if (strcmp(name, "clamp") == 0) { Module* m = clamp_module(); module_init(m); return 0; }
    if (strcmp(name, "counter") == 0) { Module* m = counter_module(); module_init(m); return 0; }
    if (strcmp(name, "id") == 0) { Module* m = id_module(); module_init(m); return 0; }
    if (strcmp(name, "ids") == 0) { Module* m = ids_module(); module_init(m); return 0; }
    if (strcmp(name, "identification") == 0) { Module* m = identification_module(); module_init(m); return 0; }
    if (strcmp(name, "identifications") == 0) { Module* m = identifications_module(); module_init(m); return 0; }
    if (strcmp(name, "name") == 0) { Module* m = name_module(); module_init(m); return 0; }
    if (strcmp(name, "names") == 0) { Module* m = names_module(); module_init(m); return 0; }
    if (strcmp(name, "int") == 0) { Module* m = int_module(); module_init(m); return 0; }
    if (strcmp(name, "integer") == 0) { Module* m = integer_module(); module_init(m); return 0; }
    if (strcmp(name, "number") == 0) { Module* m = number_module(); module_init(m); return 0; }
    if (strcmp(name, "numbers") == 0) { Module* m = numbers_module(); module_init(m); return 0; }
    if (strcmp(name, "switch") == 0) { Module* m = switch_module(); module_init(m); return 0; }
    if (strcmp(name, "enum") == 0) { Module* m = enum_module(); module_init(m); return 0; }
    if (strcmp(name, "consts") == 0) { Module* m = consts_module(); module_init(m); return 0; }
    if (strcmp(name, "link") == 0) { Module* m = link_module(); module_init(m); return 0; }
    if (strcmp(name, "links") == 0) { Module* m = links_module(); module_init(m); return 0; }
    if (strcmp(name, "compound") == 0) { Module* m = compound_module(); module_init(m); return 0; }
    if (strcmp(name, "compounds") == 0) { Module* m = compounds_module(); module_init(m); return 0; }
    if (strcmp(name, "function") == 0) { Module* m = function_module(); module_init(m); return 0; }
    if (strcmp(name, "functions") == 0) { Module* m = functions_module(); module_init(m); return 0; }
    if (strcmp(name, "variable") == 0) { Module* m = variable_module(); module_init(m); return 0; }
    if (strcmp(name, "variables") == 0) { Module* m = variables_module(); module_init(m); return 0; }
    if (strcmp(name, "object") == 0) { Module* m = object_module(); module_init(m); return 0; }
    if (strcmp(name, "objects") == 0) { Module* m = objects_module(); module_init(m); return 0; }
    if (strcmp(name, "struct") == 0) { Module* m = struct_module(); module_init(m); return 0; }
    if (strcmp(name, "structs") == 0) { Module* m = structs_module(); module_init(m); return 0; }
    if (strcmp(name, "symbol") == 0) { Module* m = symbol_module(); module_init(m); return 0; }
    if (strcmp(name, "symbols") == 0) { Module* m = symbols_module(); module_init(m); return 0; }
    if (strcmp(name, "type") == 0) { Module* m = type_module(); module_init(m); return 0; }
    if (strcmp(name, "types") == 0) { Module* m = types_module(); module_init(m); return 0; }
    if (strcmp(name, "field") == 0) { Module* m = field_module(); module_init(m); return 0; }
    if (strcmp(name, "fields") == 0) { Module* m = fields_module(); module_init(m); return 0; }
    if (strcmp(name, "parameter") == 0) { Module* m = parameter_module(); module_init(m); return 0; }
    if (strcmp(name, "parameters") == 0) { Module* m = parameters_module(); module_init(m); return 0; }
    if (strcmp(name, "return_value") == 0) { Module* m = return_value_module(); module_init(m); return 0; }
    if (strcmp(name, "return_values") == 0) { Module* m = return_values_module(); module_init(m); return 0; }
    if (strcmp(name, "dependency") == 0) { Module* m = dependency_module(); module_init(m); return 0; }
    if (strcmp(name, "dependencies") == 0) { Module* m = dependencies_module(); module_init(m); return 0; }
    if (strcmp(name, "invariant") == 0) { Module* m = invariant_module(); module_init(m); return 0; }
    if (strcmp(name, "invariants") == 0) { Module* m = invariants_module(); module_init(m); return 0; }
    if (strcmp(name, "contract") == 0) { Module* m = contract_module(); module_init(m); return 0; }
    if (strcmp(name, "contracts") == 0) { Module* m = contracts_module(); module_init(m); return 0; }
    if (strcmp(name, "source_file") == 0) { Module* m = source_file_module(); module_init(m); return 0; }
    if (strcmp(name, "source_files") == 0) { Module* m = source_files_module(); module_init(m); return 0; }
    if (strcmp(name, "header_file") == 0) { Module* m = header_file_module(); module_init(m); return 0; }
    if (strcmp(name, "header_files") == 0) { Module* m = header_files_module(); module_init(m); return 0; }
    if (strcmp(name, "include") == 0) { Module* m = include_module(); module_init(m); return 0; }
    if (strcmp(name, "includes") == 0) { Module* m = includes_module(); module_init(m); return 0; }
    if (strcmp(name, "macro_definition") == 0) { Module* m = macro_definition_module(); module_init(m); return 0; }
    if (strcmp(name, "macro_definitions") == 0) { Module* m = macro_definitions_module(); module_init(m); return 0; }
    if (strcmp(name, "translation_unit") == 0) { Module* m = translation_unit_module(); module_init(m); return 0; }
    if (strcmp(name, "translation_units") == 0) { Module* m = translation_units_module(); module_init(m); return 0; }
    if (strcmp(name, "namespace") == 0) { Module* m = namespace_module(); module_init(m); return 0; }
    if (strcmp(name, "namespaces") == 0) { Module* m = namespaces_module(); module_init(m); return 0; }
    if (strcmp(name, "mutation") == 0) { Module* m = mutation_module(); module_init(m); return 0; }
    if (strcmp(name, "mutations") == 0) { Module* m = mutations_module(); module_init(m); return 0; }
    if (strcmp(name, "patch") == 0) { Module* m = patch_module(); module_init(m); return 0; }
    if (strcmp(name, "patches") == 0) { Module* m = patches_module(); module_init(m); return 0; }
    if (strcmp(name, "review") == 0) { Module* m = review_module(); module_init(m); return 0; }
    if (strcmp(name, "reviews") == 0) { Module* m = reviews_module(); module_init(m); return 0; }
    if (strcmp(name, "track") == 0) { Module* m = track_module(); module_init(m); return 0; }
    if (strcmp(name, "tracking") == 0) { Module* m = tracking_module(); module_init(m); return 0; }
    if (strcmp(name, "scan") == 0) { Module* m = scan_module(); module_init(m); return 0; }
    if (strcmp(name, "scanning") == 0) { Module* m = scanning_module(); module_init(m); return 0; }
    if (strcmp(name, "event") == 0) { Module* m = event_module(); module_init(m); return 0; }
    if (strcmp(name, "event_log") == 0) { Module* m = event_log_module(); module_init(m); return 0; }
    if (strcmp(name, "event_bus") == 0) { Module* m = event_bus_module(); module_init(m); return 0; }
    if (strcmp(name, "evaluator") == 0) { Module* m = evaluator_module(); module_init(m); return 0; }
    if (strcmp(name, "scheduler") == 0) { Module* m = scheduler_module(); module_init(m); return 0; }
    if (strcmp(name, "resource_budget") == 0) { Module* m = resource_budget_module(); module_init(m); return 0; }
    if (strcmp(name, "world_model") == 0) { Module* m = world_model_module(); module_init(m); return 0; }
    if (strcmp(name, "episodic_memory") == 0) { Module* m = episodic_memory_module(); module_init(m); return 0; }
    if (strcmp(name, "semantic_memory") == 0) { Module* m = semantic_memory_module(); module_init(m); return 0; }
    if (strcmp(name, "self_improvement_proposal") == 0) { Module* m = self_improvement_proposal_module(); module_init(m); return 0; }
    if (strcmp(name, "experiments") == 0) { Module* m = experiments_module(); module_init(m); return 0; }
    if (strcmp(name, "audit") == 0) { Module* m = audit_module(); module_init(m); return 0; }
    if (strcmp(name, "ipc") == 0) { Module* m = ipc_module(); module_init(m); return 0; }
    if (strcmp(name, "ports") == 0) { Module* m = ports_module(); module_init(m); return 0; }
    if (strcmp(name, "pipe") == 0) { Module* m = pipes_module(); module_init(m); return 0; }
    if (strcmp(name, "pipes") == 0) { Module* m = pipes_connection_module(); module_init(m); return 0; }
    if (strcmp(name, "pipeline") == 0) { Module* m = pipeline_module(); module_init(m); return 0; }
    if (strcmp(name, "pipelines") == 0) { Module* m = pipelines_module(); module_init(m); return 0; }
    if (strcmp(name, "message") == 0) { Module* m = message_module(); module_init(m); return 0; }
    if (strcmp(name, "messages") == 0) { Module* m = messages_module(); module_init(m); return 0; }
    if (strcmp(name, "messaging") == 0) { Module* m = messaging_module(); module_init(m); return 0; }
    if (strcmp(name, "messenger") == 0) { Module* m = messenger_module(); module_init(m); return 0; }
    if (strcmp(name, "networks") == 0) { Module* m = networks_module(); module_init(m); return 0; }
    if (strcmp(name, "internet") == 0) { Module* m = internet_get_module(); module_init(m); return 0; }
    if (strcmp(name, "http") == 0) { Module* m = http_module(); module_init(m); return 0; }
    if (strcmp(name, "https") == 0) { Module* m = https_module(); module_init(m); return 0; }
    if (strcmp(name, "ip") == 0) { Module* m = ip_module(); module_init(m); return 0; }
    if (strcmp(name, "ipv4") == 0) { Module* m = ipv4_module(); module_init(m); return 0; }
    if (strcmp(name, "ipv6") == 0) { Module* m = ipv6_module(); module_init(m); return 0; }
    if (strcmp(name, "tcp") == 0) { Module* m = tcp_module(); module_init(m); return 0; }
    if (strcmp(name, "socket") == 0) { Module* m = socket_module(); module_init(m); return 0; }
    if (strcmp(name, "sockets") == 0) { Module* m = sockets_module(); module_init(m); return 0; }
    if (strcmp(name, "i2p") == 0) { Module* m = i2p_module(); module_init(m); return 0; }
    if (strcmp(name, "p2p") == 0) { Module* m = p2p_module(); module_init(m); return 0; }
    if (strcmp(name, "morals") == 0) { Module* m = morals_module(); module_init(m); return 0; }
    if (strcmp(name, "ethics") == 0) { Module* m = ethics_module(); module_init(m); return 0; }
    if (strcmp(name, "danger") == 0) { Module* m = danger_module(); module_init(m); return 0; }
    if (strcmp(name, "safety") == 0) { Module* m = safety_module(); module_init(m); return 0; }
    if (strcmp(name, "restrict") == 0) { Module* m = restrict_module(); module_init(m); return 0; }
    if (strcmp(name, "restriction") == 0) { Module* m = restriction_module(); module_init(m); return 0; }
    if (strcmp(name, "restrictions") == 0) { Module* m = restrictions_module(); module_init(m); return 0; }
    if (strcmp(name, "alert") == 0) { Module* m = alert_module(); module_init(m); return 0; }
    if (strcmp(name, "alertness") == 0) { Module* m = alertness_module(); module_init(m); return 0; }
    if (strcmp(name, "warning") == 0) { Module* m = warning_module(); module_init(m); return 0; }
    if (strcmp(name, "warnings") == 0) { Module* m = warnings_module(); module_init(m); return 0; }
    if (strcmp(name, "macro") == 0) { Module* m = macro_module(); module_init(m); return 0; }
    if (strcmp(name, "macros") == 0) { Module* m = macros_module(); module_init(m); return 0; }
    if (strcmp(name, "logging") == 0) { Module* m = logging_module(); module_init(m); return 0; }
    if (strcmp(name, "compile") == 0) { Module* m = compile_module(); module_init(m); return 0; }
    if (strcmp(name, "compiler") == 0) { Module* m = compiler_module(); module_init(m); return 0; }
    if (strcmp(name, "compiling") == 0) { Module* m = compiling_module(); module_init(m); return 0; }
    if (strcmp(name, "dispatch") == 0) { Module* m = dispatch_module(); module_init(m); return 0; }
    if (strcmp(name, "send") == 0) { Module* m = send_module(); module_init(m); return 0; }
    if (strcmp(name, "receive") == 0) { Module* m = receive_module(); module_init(m); return 0; }
    if (strcmp(name, "calendar") == 0) { Module* m = calendar_module(); module_init(m); return 0; }
    if (strcmp(name, "error") == 0) { Module* m = error_module(); module_init(m); return 0; }
    if (strcmp(name, "errors") == 0) { Module* m = errors_module(); module_init(m); return 0; }
    if (strcmp(name, "agent") == 0) { Module* m = agent_module(); module_init(m); return 0; }
    if (strcmp(name, "agents") == 0) { Module* m = agents_module(); module_init(m); return 0; }
    if (strcmp(name, "log") == 0) { Module* m = log_module(); module_init(m); return 0; }
    if (strcmp(name, "logs") == 0) { Module* m = logs_module(); module_init(m); return 0; }
    if (strcmp(name, "token") == 0) { Module* m = token_module(); module_init(m); return 0; }
    if (strcmp(name, "tokens") == 0) { Module* m = tokens_module(); module_init(m); return 0; }
    if (strcmp(name, "test") == 0) { Module* m = test_module(); module_init(m); return 0; }
    if (strcmp(name, "container") == 0) { Module* m = container_module(); module_init(m); return 0; }
    if (strcmp(name, "containers") == 0) { Module* m = containers_module(); module_init(m); return 0; }
    if (strcmp(name, "construct") == 0) { Module* m = construct_module(); module_init(m); return 0; }
    if (strcmp(name, "x_macro") == 0) { Module* m = x_macro_module(); module_init(m); return 0; }
    if (strcmp(name, "x_macros") == 0) { Module* m = x_macros_module(); module_init(m); return 0; }
    if (strcmp(name, "values") == 0) { Module* m = values_module(); module_init(m); return 0; }
    if (strcmp(name, "value") == 0) { Module* m = value_module(); module_init(m); return 0; }
    if (strcmp(name, "bitfield") == 0) { Module* m = bitfield_module(); module_init(m); return 0; }
    if (strcmp(name, "jump") == 0) { Module* m = jump_module(); module_init(m); return 0; }
    if (strcmp(name, "void_pointer") == 0) { Module* m = void_pointer_module(); module_init(m); return 0; }
    if (strcmp(name, "case_range") == 0) { Module* m = case_range_module(); module_init(m); return 0; }
    if (strcmp(name, "complex_numbers") == 0) { Module* m = complex_numbers_module(); module_init(m); return 0; }
    if (strcmp(name, "unused") == 0) { Module* m = unused_module(); module_init(m); return 0; }
    if (strcmp(name, "flex_array") == 0) { Module* m = flex_array_module(); module_init(m); return 0; }
    if (strcmp(name, "token_paste") == 0) { Module* m = token_paste_module(); module_init(m); return 0; }
    if (strcmp(name, "deprecated") == 0) { Module* m = deprecated_module(); module_init(m); return 0; }
    if (strcmp(name, "must_check") == 0) { Module* m = must_check_module(); module_init(m); return 0; }
    if (strcmp(name, "path_hint") == 0) { Module* m = path_hint_module(); module_init(m); return 0; }
    if (strcmp(name, "branch") == 0) { Module* m = branch_module(); module_init(m); return 0; }
    if (strcmp(name, "noreturn") == 0) { Module* m = noreturn_module(); module_init(m); return 0; }
    if (strcmp(name, "alignment") == 0) { Module* m = alignment_module(); module_init(m); return 0; }
    if (strcmp(name, "pack") == 0) { Module* m = pack_module(); module_init(m); return 0; }
    if (strcmp(name, "offset") == 0) { Module* m = offset_module(); module_init(m); return 0; }
    if (strcmp(name, "scope") == 0) { Module* m = scope_module(); module_init(m); return 0; }
    if (strcmp(name, "format") == 0) { Module* m = format_module(); module_init(m); return 0; }
    if (strcmp(name, "weak") == 0) { Module* m = weak_module(); module_init(m); return 0; }
    if (strcmp(name, "api") == 0) { Module* m = api_module(); module_init(m); return 0; }
    if (strcmp(name, "config") == 0) { Module* m = config_module(); module_init(m); return 0; }
    if (strcmp(name, "reactor") == 0) { Module* m = reactor_module(); module_init(m); return 0; }
    if (strcmp(name, "clock") == 0) { Module* m = clock_module(); module_init(m); return 0; }
    if (strcmp(name, "timer") == 0) { Module* m = timer_module(); module_init(m); return 0; }
    if (strcmp(name, "neuron") == 0) { Module* m = neuron_module(); module_init(m); return 0; }
    if (strcmp(name, "synapse") == 0) { Module* m = synapse_module(); module_init(m); return 0; }
    if (strcmp(name, "metacognition") == 0) { Module* m = metacognition_module(); module_init(m); return 0; }
    if (strcmp(name, "calibration") == 0) { Module* m = calibration_module(); module_init(m); return 0; }
    if (strcmp(name, "accumulators") == 0) { Module* m = accumulators_module(); module_init(m); return 0; }
    if (strcmp(name, "code_generation") == 0) { Module* m = code_generation_module(); module_init(m); return 0; }
    if (strcmp(name, "router") == 0) { Module* m = router_module(); module_init(m); return 0; }
    if (strcmp(name, "capabilities") == 0) { Module* m = capabilities_module(); module_init(m); return 0; }
    if (strcmp(name, "registry") == 0) { Module* m = registry_module(); module_init(m); return 0; }
    if (strcmp(name, "tests") == 0) { Module* m = tests_module(); module_init(m); return 0; }
    if (strcmp(name, "events") == 0) { Module* m = events_module(); module_init(m); return 0; }
    return -1;
}

int module_registry_init_all(void) {
    int failures = 0;
    int count = kernel_module_count();
    for (int i = 0; i < count; i++) {
        const char* mname = kernel_module_name(i);
        if (!mname) {
            AGI_REPORT(AGI_ERR_STATE, "module_registry_init_all: registered module has no name");
            failures++;
            continue;
        }
        if (module_registry_init_by_name(mname) != 0) {
            fprintf(stderr, "[AGI-ERROR] module_registry_init_all: no initializer for module '%s' (%s:%d)\n",
                    mname, __FILE__, __LINE__);
            failures++;
        }
    }
    return failures;
}

