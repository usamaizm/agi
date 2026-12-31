/*
 * harness.c — central runtime integration and wiring.
 *
 * This is the single composition point for the real message paths.
 * Module implementations remain independent; the harness connects their
 * handlers, sensor subscriptions, event subscriptions, and fabric routes.
 * It does not claim that placeholder modules have working behavior.
 */
#include "harness.h"

#include "error.h"
#include "event_bus.h"
#include "episodic_memory.h"
#include "fabric.h"
#include "kernel.h"
#include "sensors.h"
#include "cognition.h"
#include "working_memory.h"
#include "vision.h"
#include "hearing.h"
#include "speech.h"
#include "motor.h"
#include "device_probe.h"
#include "embodiment_interface.h"
#include "spatial.h"
#include "io.h"
#include "memory.h"
#include "recall.h"
#include "consolidation.h"
#include "semantic_memory.h"
#include "snapshot.h"
#include "snapshots.h"
#include "emotion.h"
#include "feelings.h"
#include "gut.h"
#include "heart.h"
#include "intuition.h"
#include "soul.h"
#include "morals.h"
#include "ethics.h"
#include "faith.h"
#include "safety.h"
#include "perception_fusion.h"
#include "action_selection.h"
#include "restrictions.h"
#include "danger.h"
#include "timer.h"
#include "node_bus.h"
#include "planning.h"
#include "semantic_tx_conclusion.h"
#include "semantic_tx_observation.h"
#include "semantic_tx_recall.h"
#include "assembly.h"
#include "knowledge_base.h"
#include "clock.h"
#include "goal.h"
#include "awareness.h"
#include "attention.h"
#include "reasoning.h"
#include "consciousness.h"
#include "self_awareness.h"
#include "brain.h"
#include "sense.h"
#include "walk.h"
#include "walking.h"
#include "stand.h"
#include "running.h"
#include "vitals.h"
#include "language.h"
#include "vocabulary.h"
#include "localization.h"
#include "translate.h"
#include "messaging.h"
#include "messenger.h"
#include "telemetry.h"
#include "health.h"
#include "health_check.h"
#include "health_checks.h"
#include "metric.h"
#include "metrics.h"
#include "id.h"
#include "ids.h"
#include "identification.h"
#include "identifications.h"
#include "name.h"
#include "names.h"
#include "log.h"
#include "logging.h"
#include "logs.h"
#include "audit.h"
#include "warnings.h"
#include "complaints.h"
#include "ipc.h"
#include "ports.h"
#include "pipe.h"
#include "pipes.h"
#include "pipeline.h"
#include "pipelines.h"
#include "time_module.h"
#include "calendar.h"
#include "date.h"
#include "history.h"
#include "network.h"
#include "networks.h"
#include "internet.h"
#include "ip.h"
#include "ipv4.h"
#include "ipv6.h"
#include "http.h"
#include "https.h"
#include "tcp.h"
#include "socket.h"
#include "sockets.h"
#include "server.h"
#include "alert.h"
#include "alertness.h"
#include "warning.h"
#include "error.h"
#include "errors.h"
#include "restriction.h"
#include "counter.h"
#include "clamp.h"
#include "int.h"
#include "integer.h"
#include "number.h"
#include "numbers.h"
#include "read.h"
#include "write.h"
#include "notes.h"
#include "backup.h"
#include "encrypt.h"
#include "decrypt.h"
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
#include "function.h"
#include "functions.h"
#include "parameter.h"
#include "parameters.h"
#include "return_value.h"
#include "return_values.h"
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
#include "dependency.h"
#include "dependencies.h"
#include "invariant.h"
#include "invariants.h"
#include "contract.h"
#include "contracts.h"
#include "patch.h"
#include "patches.h"
#include "review.h"
#include "reviews.h"
#include "track.h"
#include "tracking.h"
#include "macro.h"
#include "macros.h"
#include "compile.h"
#include "compiler.h"
#include "compiling.h"
#include "dispatch.h"
#include "token.h"
#include "tokens.h"
#include "scan.h"
#include "scanning.h"
#include "enum.h"
#include "switch.h"
#include "branch.h"
#include "noreturn.h"
#include "alignment.h"
#include "pack.h"
#include "offset.h"
#include "scope.h"
#include "value.h"
#include "values.h"
#include "bitfield.h"
#include "complex_numbers.h"
#include "flex_array.h"
#include "void_pointer.h"
#include "unused.h"
#include "must_check.h"
#include "format.h"
#include "weak.h"
#include "path_hint.h"
#include "case_range.h"
#include "module_manifest.h"
#include "feature_flag.h"
#include "feature_flags.h"
#include "registry.h"
#include "capabilities.h"
#include "config.h"
#include "create.h"
#include "make.h"
#include "cleanup.h"
#include "organize.h"
#include "run.h"
#include "construct.h"
#include "send.h"
#include "receive.h"
#include "stream.h"
#include "i2p.h"
#include "p2p.h"
#include "api.h"
#include "memset.h"
#include "consts.h"
#include "link.h"
#include "links.h"
#include "compound.h"
#include "compounds.h"
#include "x.h"
#include "x_y.h"
#include "x_y_z.h"
#include "x_y_z_t.h"
#include "x_macro.h"
#include "token_paste.h"
#include "container.h"
#include "containers.h"
#include "constructor.h"
#include "spine.h"
#include "jump.h"
#include "restrict.h"
#include "aspirations.h"
#include "creativity.h"
#include "improve.h"
#include "reproduction.h"
#include "self_preservation.h"
#include "resource_budget.h"
#include "resource_governor.h"
#include "checked_allocation.h"
#include "self.h"
#include "logic.h"
#include "neural.h"
#include "world_model.h"
#include "evaluator.h"
#include "propagation.h"
#include "metaprogramming.h"
#include "programming.h"
#include "evolve.h"
#include "adapt.h"
#include "test.h"
#include "void.h"
#include "neuron.h"
#include "synapse.h"
#include "nervous_system.h"
#include "drive.h"
#include "homeostasis_regulation.h"
#include "watchdog_monitor.h"
#include "theory_of_mind.h"
#include "counter_factual.h"
#include "cli.h"
#include "command.h"
#include "shell.h"
#include "terminal.h"
#include "tui.h"
#include "autonomous.h"
#include "ai.h"
#include "confusion.h"
#include "mutation.h"
#include "mutations.h"
#include "spawn.h"
#include "self_improvement_proposal.h"
#include "code_generation.h"
#include "migration.h"
#include "experiments.h"
#include "active_learning.h"
#include "experiment_runner.h"
#include "identity.h"
#include "metacognition.h"
#include "calibration.h"
#include "scheduler.h"
#include "router.h"
#include "reactor.h"
#include "accumulators.h"
#include "modules.h"
#include "x_macros_module.h"
#include "tests.h"
#include "knowledge.h"
#include "knowledge_graph.h"
#include "learning.h"
#include "learn.h"
#include "environment_interface.h"
#include "tool_use.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#else
#include <poll.h>
#endif

typedef struct {
    const char* source;
    const char* target;
    const char* type;
} HarnessRoute;

static const HarnessRoute routes[] = {
    { "vision", "cognition", "*" },
    { "hearing", "cognition", "*" },
    { "cognition", "motor", "*" },
    { "evaluator", "cognition", "*" },
    { "timer", "sensors", "MSG_TIMER" },
    { "timer", "cognition", "MSG_TIMER" },
    { "system", "cognition", "MSG_TIMER" },
    { "system", "sensors", "MSG_TIMER" },
    { "sensors", "working_memory", "MSG_NOTIFY" },
    { "sensors", "cognition", "MSG_OBSERVATION" },
    { "event_bus", "episodic_memory", "MSG_NOTIFY" },
    { "system", "io", "MSG_NOTIFY" },
    { "io", "cognition", "MSG_OBSERVATION" },
    { "sensors", "perception_fusion", "MSG_NOTIFY" },
    { "perception_fusion", "cognition", "MSG_NOTIFY" },
    { "cognition", "action_selection", "MSG_REQUEST" },
    { "action_selection", "motor", "MSG_REQUEST" }
};

static const struct {
    const char* name;
    float threshold;
} sensor_links[] = {
    { "port_queue_depth", 1.0f },
    { "process_rss_kb", 1024.0f },
    { "port_drops_total", 1.0f }
};

static HarnessState state;
/* Lane AG assembly caller state: one store fed at connect time
 * from declared routes and the adopted keystone tier, then by
 * observed exchange outcomes. Tick is a local monotonic counter;
 * it orders evidence, it is not wall time. */
static Assembly assembly_store;
static uint64_t assembly_tick;
static int assembly_ready;
static int handler_ready[4];
static int sensor_timer_id;
static int agency_timer_id;
static int sensor_ready[sizeof(sensor_links) / sizeof(sensor_links[0])];
static int route_ready[sizeof(routes) / sizeof(routes[0])];
static int episodic_ready;
/* Milestone B: separate from handler_ready[]/handlers_installed on
 * purpose. The cognition handler is the fifth real handler, but it is
 * NOT folded into the connected predicate (handlers_installed == 4
 * stays as Milestone A left it). */
static int cognition_observations_ready;
/* Dummy-handler tranche 1: periphery handlers, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} periphery_handlers[] = {
    { "vision", vision_handle_message },
    { "hearing", hearing_handle_message },
    { "speech", speech_handle_message },
    { "motor", motor_handle_message },
    { "spatial", spatial_handle_message },
    { "io", io_handle_message }
};
static int periphery_ready[sizeof(periphery_handlers) /
                           sizeof(periphery_handlers[0])];
/* Dummy-handler tranche 2: memory cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} memory_handlers[] = {
    { "memory", memory_handle_message },
    { "recall", recall_handle_message },
    { "consolidation", consolidation_handle_message },
    { "semantic_memory", semantic_memory_handle_message },
    { "snapshot", snapshot_handle_message },
    { "snapshots", snapshots_handle_message }
};
static int memory_ready[sizeof(memory_handlers) /
                        sizeof(memory_handlers[0])];
/* Dummy-handler tranche 3: affect cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} affect_handlers[] = {
    { "emotion", emotion_handle_message },
    { "feelings", feelings_handle_message },
    { "gut", gut_handle_message },
    { "heart", heart_handle_message },
    { "intuition", intuition_handle_message },
    { "soul", soul_handle_message }
};
static int affect_ready[sizeof(affect_handlers) /
                        sizeof(affect_handlers[0])];
/* Dummy-handler tranche 4: values cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} values_handlers[] = {
    { "morals", morals_handle_message },
    { "ethics", ethics_handle_message },
    { "faith", faith_handle_message },
    { "safety", safety_handle_message },
    { "restrictions", restrictions_handle_message },
    { "danger", danger_handle_message }
};
static int values_ready[sizeof(values_handlers) /
                        sizeof(values_handlers[0])];
/* Dummy-handler tranche 6: body cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} body_handlers[] = {
    { "sense", sense_handle_message },
    { "walk", walk_handle_message },
    { "walking", walking_handle_message },
    { "stand", stand_handle_message },
    { "running", running_handle_message },
    { "vitals", vitals_handle_message }
};
static int body_ready[sizeof(body_handlers) /
                      sizeof(body_handlers[0])];
/* Dummy-handler tranche 7: language cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} language_handlers[] = {
    { "language", language_handle_message },
    { "vocabulary", vocabulary_handle_message },
    { "localization", localization_handle_message },
    { "translate", translate_handle_message },
    { "messaging", messaging_handle_message },
    { "messenger", messenger_handle_message }
};
static int language_ready[sizeof(language_handlers) /
                          sizeof(language_handlers[0])];
/* Dummy-handler tranche 8: observability cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} observability_handlers[] = {
    { "telemetry", telemetry_handle_message },
    { "health", health_handle_message },
    { "health_check", health_check_handle_message },
    { "health_checks", health_checks_handle_message },
    { "metric", metric_handle_message },
    { "metrics", metrics_handle_message }
};
static int observability_ready[sizeof(observability_handlers) /
                               sizeof(observability_handlers[0])];
/* Dummy-handler tranche 9: identity cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} identity_handlers[] = {
    { "id", id_handle_message },
    { "ids", ids_handle_message },
    { "identification", identification_handle_message },
    { "identifications", identifications_handle_message },
    { "name", name_handle_message },
    { "names", names_handle_message }
};
static int identity_ready[sizeof(identity_handlers) /
                          sizeof(identity_handlers[0])];
/* Dummy-handler tranche 10: diagnostics cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} diagnostics_handlers[] = {
    { "log", log_handle_message },
    { "logging", logging_handle_message },
    { "logs", logs_handle_message },
    { "audit", audit_handle_message },
    { "warnings", warnings_handle_message },
    { "complaints", complaints_handle_message }
};
static int diagnostics_ready[sizeof(diagnostics_handlers) /
                             sizeof(diagnostics_handlers[0])];
/* Dummy-handler tranche 11: ipc cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} ipc_handlers[] = {
    { "ipc", ipc_handle_message },
    { "ports", ports_handle_message },
    { "pipe", pipe_handle_message },
    { "pipes", pipes_handle_message },
    { "pipeline", pipeline_handle_message },
    { "pipelines", pipelines_handle_message }
};
static int ipc_ready[sizeof(ipc_handlers) /
                     sizeof(ipc_handlers[0])];
/* Dummy-handler tranche 12: time cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} time_handlers[] = {
    { "time", time_module_handle_message },
    { "calendar", calendar_handle_message },
    { "date", date_handle_message },
    { "history", history_handle_message },
    { "clock", clock_handle_message },
    { "timer", timer_handle_message }
};
static int time_ready[sizeof(time_handlers) /
                      sizeof(time_handlers[0])];
/* Dummy-handler tranche 13: network cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} network_handlers[] = {
    { "network", network_handle_message },
    { "networks", networks_handle_message },
    { "internet", internet_handle_message },
    { "ip", ip_handle_message },
    { "ipv4", ipv4_handle_message },
    { "ipv6", ipv6_handle_message }
};
static int network_ready[sizeof(network_handlers) /
                         sizeof(network_handlers[0])];
/* Dummy-handler tranche 14: transport cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} transport_handlers[] = {
    { "http", http_handle_message },
    { "https", https_handle_message },
    { "tcp", tcp_handle_message },
    { "socket", socket_handle_message },
    { "sockets", sockets_handle_message },
    { "server", server_handle_message }
};
static int transport_ready[sizeof(transport_handlers) /
                           sizeof(transport_handlers[0])];
/* Dummy-handler tranche 15: alerting cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} alerting_handlers[] = {
    { "alert", alert_handle_message },
    { "alertness", alertness_handle_message },
    { "warning", warning_handle_message },
    { "error", error_handle_message },
    { "errors", errors_handle_message },
    { "restriction", restriction_handle_message }
};
static int alerting_ready[sizeof(alerting_handlers) /
                          sizeof(alerting_handlers[0])];
/* Dummy-handler tranche 16: numeric cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} numeric_handlers[] = {
    { "counter", counter_handle_message },
    { "clamp", clamp_handle_message },
    { "int", int_handle_message },
    { "integer", integer_handle_message },
    { "number", number_handle_message },
    { "numbers", numbers_handle_message }
};
static int numeric_ready[sizeof(numeric_handlers) /
                         sizeof(numeric_handlers[0])];
/* Dummy-handler tranche 17: files cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} files_handlers[] = {
    { "read", read_handle_message },
    { "write", write_handle_message },
    { "notes", notes_handle_message },
    { "backup", backup_handle_message },
    { "encrypt", encrypt_handle_message },
    { "decrypt", decrypt_handle_message }
};
static int files_ready[sizeof(files_handlers) /
                       sizeof(files_handlers[0])];
/* Dummy-handler tranche 18: source cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} source_handlers[] = {
    { "source_file", source_file_handle_message },
    { "source_files", source_files_handle_message },
    { "header_file", header_file_handle_message },
    { "header_files", header_files_handle_message },
    { "include", include_handle_message },
    { "includes", includes_handle_message }
};
static int source_ready[sizeof(source_handlers) /
                        sizeof(source_handlers[0])];
/* Dummy-handler tranche 19: translation cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} translation_handlers[] = {
    { "macro_definition", macro_definition_handle_message },
    { "macro_definitions", macro_definitions_handle_message },
    { "translation_unit", translation_unit_handle_message },
    { "translation_units", translation_units_handle_message },
    { "namespace", namespace_handle_message },
    { "namespaces", namespaces_handle_message }
};
static int translation_ready[sizeof(translation_handlers) /
                             sizeof(translation_handlers[0])];
/* Dummy-handler tranche 20: function cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} function_handlers[] = {
    { "function", function_handle_message },
    { "functions", functions_handle_message },
    { "parameter", parameter_handle_message },
    { "parameters", parameters_handle_message },
    { "return_value", return_value_handle_message },
    { "return_values", return_values_handle_message }
};
static int function_ready[sizeof(function_handlers) /
                          sizeof(function_handlers[0])];
/* Dummy-handler tranche 21: variable cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} variable_handlers[] = {
    { "variable", variable_handle_message },
    { "variables", variables_handle_message },
    { "object", object_handle_message },
    { "objects", objects_handle_message },
    { "struct", struct_handle_message },
    { "structs", structs_handle_message }
};
static int variable_ready[sizeof(variable_handlers) /
                          sizeof(variable_handlers[0])];
/* Dummy-handler tranche 22: type cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} type_handlers[] = {
    { "symbol", symbol_handle_message },
    { "symbols", symbols_handle_message },
    { "type", type_handle_message },
    { "types", types_handle_message },
    { "field", field_handle_message },
    { "fields", fields_handle_message }
};
static int type_ready[sizeof(type_handlers) /
                      sizeof(type_handlers[0])];
/* Dummy-handler tranche 23: contract cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} contract_handlers[] = {
    { "dependency", dependency_handle_message },
    { "dependencies", dependencies_handle_message },
    { "invariant", invariant_handle_message },
    { "invariants", invariants_handle_message },
    { "contract", contract_handle_message },
    { "contracts", contracts_handle_message }
};
static int contract_ready[sizeof(contract_handlers) /
                          sizeof(contract_handlers[0])];
/* Dummy-handler tranche 24: change cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} change_handlers[] = {
    { "patch", patch_handle_message },
    { "patches", patches_handle_message },
    { "review", review_handle_message },
    { "reviews", reviews_handle_message },
    { "track", track_handle_message },
    { "tracking", tracking_handle_message }
};
static int change_ready[sizeof(change_handlers) /
                        sizeof(change_handlers[0])];
/* Dummy-handler tranche 25: build cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} build_handlers[] = {
    { "macro", macro_handle_message },
    { "macros", macros_handle_message },
    { "compile", compile_handle_message },
    { "compiler", compiler_handle_message },
    { "compiling", compiling_handle_message },
    { "dispatch", dispatch_handle_message }
};
static int build_ready[sizeof(build_handlers) /
                       sizeof(build_handlers[0])];
/* Dummy-handler tranche 26: lexical cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} lexical_handlers[] = {
    { "token", token_handle_message },
    { "tokens", tokens_handle_message },
    { "scan", scan_handle_message },
    { "scanning", scanning_handle_message },
    { "enum", enum_handle_message },
    { "switch", switch_handle_message }
};
static int lexical_ready[sizeof(lexical_handlers) /
                         sizeof(lexical_handlers[0])];
/* Dummy-handler tranche 27: layout cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} layout_handlers[] = {
    { "branch", branch_handle_message },
    { "noreturn", noreturn_handle_message },
    { "alignment", alignment_handle_message },
    { "pack", pack_handle_message },
    { "offset", offset_handle_message },
    { "scope", scope_handle_message }
};
static int layout_ready[sizeof(layout_handlers) /
                        sizeof(layout_handlers[0])];
/* Dummy-handler tranche 28: representation cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} representation_handlers[] = {
    { "value", value_handle_message },
    { "values", values_handle_message },
    { "bitfield", bitfield_handle_message },
    { "complex_numbers", complex_numbers_handle_message },
    { "flex_array", flex_array_handle_message },
    { "void_pointer", void_pointer_handle_message }
};
static int representation_ready[sizeof(representation_handlers) /
                                sizeof(representation_handlers[0])];
/* Dummy-handler tranche 29: attribute cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} attribute_handlers[] = {
    { "unused", unused_handle_message },
    { "must_check", must_check_handle_message },
    { "format", format_handle_message },
    { "weak", weak_handle_message },
    { "path_hint", path_hint_handle_message },
    { "case_range", case_range_handle_message }
};
static int attribute_ready[sizeof(attribute_handlers) /
                           sizeof(attribute_handlers[0])];
/* Dummy-handler tranche 30: registry cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} registry_handlers[] = {
    { "module_manifest", module_manifest_handle_message },
    { "feature_flag", feature_flag_handle_message },
    { "feature_flags", feature_flags_handle_message },
    { "registry", registry_handle_message },
    { "capabilities", capabilities_handle_message },
    { "config", config_handle_message }
};
static int registry_ready[sizeof(registry_handlers) /
                          sizeof(registry_handlers[0])];
/* Dummy-handler tranche 31: action cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} action_handlers[] = {
    { "create", create_handle_message },
    { "make", make_handle_message },
    { "cleanup", cleanup_handle_message },
    { "organize", organize_handle_message },
    { "run", run_handle_message },
    { "construct", construct_handle_message }
};
static int action_ready[sizeof(action_handlers) /
                        sizeof(action_handlers[0])];
/* Dummy-handler tranche 32: channel cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} channel_handlers[] = {
    { "send", send_handle_message },
    { "receive", receive_handle_message },
    { "stream", stream_handle_message },
    { "i2p", i2p_handle_message },
    { "p2p", p2p_handle_message },
    { "api", api_handle_message }
};
static int channel_ready[sizeof(channel_handlers) /
                         sizeof(channel_handlers[0])];
/* Dummy-handler tranche 33: primitive cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} primitive_handlers[] = {
    { "memset", memset_handle_message },
    { "consts", consts_handle_message },
    { "link", link_handle_message },
    { "links", links_handle_message },
    { "compound", compound_handle_message },
    { "compounds", compounds_handle_message }
};
static int primitive_ready[sizeof(primitive_handlers) /
                           sizeof(primitive_handlers[0])];
/* Dummy-handler tranche 34: xmacro cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} xmacro_handlers[] = {
    { "x", x_handle_message },
    { "x_y", x_y_handle_message },
    { "x_y_z", x_y_z_handle_message },
    { "x_y_z_t", x_y_z_t_handle_message },
    { "x_macro", x_macro_handle_message },
    { "token_paste", token_paste_handle_message }
};
static int xmacro_ready[sizeof(xmacro_handlers) /
                        sizeof(xmacro_handlers[0])];
/* Dummy-handler tranche 35: structure cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} structure_handlers[] = {
    { "container", container_handle_message },
    { "containers", containers_handle_message },
    { "constructor", constructor_handle_message },
    { "spine", spine_handle_message },
    { "jump", jump_handle_message },
    { "restrict", restrict_handle_message }
};
static int structure_ready[sizeof(structure_handlers) /
                           sizeof(structure_handlers[0])];
/* Dummy-handler tranche 36: growth cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} growth_handlers[] = {
    { "aspirations", aspirations_handle_message },
    { "creativity", creativity_handle_message },
    { "improve", improve_handle_message },
    { "reproduction", reproduction_handle_message },
    { "self_preservation", self_preservation_handle_message },
    { "resource_budget", resource_budget_handle_message }
};
static int growth_ready[sizeof(growth_handlers) /
                        sizeof(growth_handlers[0])];
/* Dummy-handler tranche 37: model cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} model_handlers[] = {
    { "self", self_handle_message },
    { "logic", logic_handle_message },
    { "neural", neural_handle_message },
    { "world_model", world_model_handle_message },
    { "evaluator", evaluator_handle_message },
    { "propagation", propagation_handle_message }
};
static int model_ready[sizeof(model_handlers) /
                       sizeof(model_handlers[0])];
/* Dummy-handler tranche 38: metacode cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} metacode_handlers[] = {
    { "metaprogramming", metaprogramming_handle_message },
    { "programming", programming_handle_message },
    { "evolve", evolve_handle_message },
    { "adapt", adapt_handle_message },
    { "test", test_handle_message },
    { "void", void_handle_message }
};
static int metacode_ready[sizeof(metacode_handlers) /
                          sizeof(metacode_handlers[0])];
/* Dummy-handler tranche 39: substrate cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} substrate_handlers[] = {
    { "neuron", neuron_handle_message },
    { "synapse", synapse_handle_message },
    { "nervous_system", nervous_system_handle_message },
    { "drive", drive_handle_message },
    { "theory_of_mind", theory_of_mind_handle_message },
    { "counter_factual", counter_factual_handle_message }
};
static int substrate_ready[sizeof(substrate_handlers) /
                           sizeof(substrate_handlers[0])];
/* Regulation modules (homeostasis_regulation/watchdog_monitor):
 * bounded self-regulation and liveness, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} regulation_handlers[] = {
    { "homeostasis_regulation", homeostasis_regulation_handle_message },
    { "watchdog_monitor", watchdog_monitor_handle_message }
};
static int regulation_ready[sizeof(regulation_handlers) /
                            sizeof(regulation_handlers[0])];
/* Dummy-handler tranche 40: interface cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} interface_handlers[] = {
    { "cli", cli_handle_message },
    { "command", command_handle_message },
    { "shell", shell_handle_message },
    { "terminal", terminal_handle_message },
    { "tui", tui_handle_message },
    { "autonomous", autonomous_handle_message }
};
static int interface_ready[sizeof(interface_handlers) /
                           sizeof(interface_handlers[0])];
/* Dummy-handler tranche 41: evolution cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} evolution_handlers[] = {
    { "ai", ai_handle_message },
    { "confusion", confusion_handle_message },
    { "mutation", mutation_handle_message },
    { "mutations", mutations_handle_message },
    { "spawn", spawn_handle_message },
    { "self_improvement_proposal",
      self_improvement_proposal_handle_message }
};
static int evolution_ready[sizeof(evolution_handlers) /
                           sizeof(evolution_handlers[0])];
/* Dummy-handler tranche 42: integrity cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} integrity_handlers[] = {
    { "code_generation", code_generation_handle_message },
    { "migration", migration_handle_message },
    { "experiments", experiments_handle_message },
    { "identity", identity_handle_message },
    { "metacognition", metacognition_handle_message },
    { "calibration", calibration_handle_message }
};
static int integrity_ready[sizeof(integrity_handlers) /
                           sizeof(integrity_handlers[0])];
/* Dummy-handler tranche 43: kernel cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} kernel_handlers[] = {
    { "scheduler", scheduler_handle_message },
    { "router", router_handle_message },
    { "reactor", reactor_handle_message },
    { "accumulators", accumulators_handle_message },
    { "modules", modules_handle_message },
    { "x_macros", x_macros_handle_message },
    { "tests", tests_handle_message }
};
static int kernel_ready[sizeof(kernel_handlers) /
                        sizeof(kernel_handlers[0])];
/* Stock-registration slices 1-4 plus generated descriptors:
 * the 64 necessary modules (kernel-adjacent and mind keystone
 * tiers, remaining Tier-1 keystone tier, Tier-2 supporting
 * tier), adopted onto the node bus once their stock handlers
 * are installed. Descriptors are generated by
 * node_bus_stock_descriptor from the canonical name order:
 * receive IDs 0x10000..0x1003f and typed transmit IDs
 * 0x11000..0x1103f. Placeholder/unavailable interfaces
 * (vision/hearing/motor, ip/socket/speech) adopt without
 * claiming a device or network backend; error and errors are
 * distinct nodes, neither aliases the other. After a stock
 * handler accepts a local message the shim announces it as a
 * NodeBusStockTxReport on the node's TX ID; the partition
 * observers below declare those TX IDs, so the exchange is
 * observed and counted. Claiming the ID also reserves the
 * producer identity (a second claim rejects CONFLICT).
 * Adoption attaches to the existing port; untagged stock
 * traffic forwards through the shim unchanged — announcements
 * are telemetry, not enforcement. */

/* Semantic TX pair memory -> reasoning: the adopted reasoning
 * node's stock handler routes recall frames to the consumer
 * and everything else to reasoning's existing hypothesis
 * contract, unchanged. The bound operations record the
 * recalled content as an unverified hypothesis at neutral
 * confidence 0.5 — importance is audit data, not truth — and
 * report an already-standing identical claim as a duplicate.
 * Nothing is verified, accepted, or promoted. */
static int harness_record_recall_hypothesis(const char* claim) {
    ReasoningState* r = reasoning_module_state();
    if (!r || r->hypothesis_count < 0 ||
        r->hypothesis_count >= MAX_HYPOTHESES) {
        return -1; /* no silent eviction through the bus path */
    }
    return reasoning_add_hypothesis(r, claim, 0.5f);
}

static int harness_recall_hypothesis_exists(const char* claim) {
    ReasoningState* r = reasoning_module_state();
    if (!r || !claim || r->hypothesis_count < 0 ||
        r->hypothesis_count > MAX_HYPOTHESES) {
        return 0;
    }
    for (int i = 0; i < r->hypothesis_count; i++) {
        if (strcmp(r->hypotheses[i].claim, claim) == 0) return 1;
    }
    return 0;
}

static int harness_reasoning_stock_handler(const Message* msg) {
    if (msg && msg->type == MSG_NOTIFY &&
        semantic_tx_recall_is_frame(msg->data, msg->size)) {
        return semantic_tx_recall_consume(msg->data, msg->size);
    }
    return reasoning_handle_message(msg);
}

static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} stock_adopt_table[] = {
    { "router", router_handle_message },
    { "scheduler", scheduler_handle_message },
    { "reactor", reactor_handle_message },
    { "timer", timer_handle_message },
    { "modules", modules_handle_message },
    { "x_macros", x_macros_handle_message },
    { "tests", tests_handle_message },
    /* Slice 2: mind keystone tier. */
    { "cognition", cognition_handle_message },
    { "reasoning", harness_reasoning_stock_handler },
    { "knowledge", knowledge_handle_message },
    { "knowledge_graph", knowledge_graph_handle_message },
    { "learning", learning_handle_message },
    { "memory", memory_handle_message },
    { "episodic_memory", episodic_memory_handle_message },
    { "semantic_memory", semantic_memory_handle_message },
    { "working_memory", working_memory_handle_message },
    { "consolidation", consolidation_handle_message },
    { "metacognition", metacognition_handle_message },
    { "goal", goal_handle_message },
    { "evaluator", evaluator_handle_message },
    { "calibration", calibration_handle_message },
    /* Slice 3: remaining Tier-1 keystone tier. */
    { "event_bus", event_bus_handle_message },
    { "sensors", sensors_handle_message },
    { "vision", vision_handle_message },
    { "hearing", hearing_handle_message },
    { "motor", motor_handle_message },
    { "io", io_handle_message },
    { "language", language_handle_message },
    { "identity", identity_handle_message },
    { "ethics", ethics_handle_message },
    { "morals", morals_handle_message },
    { "safety", safety_handle_message },
    /* Slice 4: Tier-2 necessary supporting tier. */
    { "accumulators", accumulators_handle_message },
    { "ai", ai_handle_message },
    { "attention", attention_handle_message },
    { "autonomous", autonomous_handle_message },
    { "capabilities", capabilities_handle_message },
    { "clock", clock_handle_message },
    { "code_generation", code_generation_handle_message },
    { "counter_factual", counter_factual_handle_message },
    { "date", date_handle_message },
    { "evolve", evolve_handle_message },
    { "id", id_handle_message },
    { "identification", identification_handle_message },
    { "ip", ip_handle_message },
    { "link", link_handle_message },
    { "localization", localization_handle_message },
    { "macro", macro_handle_message },
    { "migration", migration_handle_message },
    { "pipes", pipes_handle_message },
    { "programming", programming_handle_message },
    { "registry", registry_handle_message },
    { "self_improvement_proposal", self_improvement_proposal_handle_message },
    { "sense", sense_handle_message },
    { "socket", socket_handle_message },
    { "spatial", spatial_handle_message },
    { "speech", speech_handle_message },
    { "test", test_handle_message },
    { "theory_of_mind", theory_of_mind_handle_message },
    { "vocabulary", vocabulary_handle_message },
    { "messaging", messaging_handle_message },
    { "world_model", world_model_handle_message },
    { "error", error_handle_message },
    { "errors", errors_handle_message }
};
_Static_assert(sizeof(stock_adopt_table) /
                   sizeof(stock_adopt_table[0]) ==
               NODE_BUS_STOCK_DESCRIPTOR_COUNT,
               "adopt table must match generated descriptors");
/* Typed TX partition observers: each declares the TX IDs of one
 * index range (ranges partition 0..63 exactly and fit beside the
 * observer's own report ID within NODE_BUS_MAX_IDS) plus the
 * next observer's TX ID. The cross-observer ring matters
 * because publishing requires a receiver other than the sender:
 * without it an observer would be the sole receiver of its own
 * announcements and they would fail NO_RECEIVER. Observer shims
 * validate and count reports; telemetry never reaches the
 * stock handler. */
static const struct {
    const char* name;
    uint32_t first_index;
    uint32_t count;
    uint32_t cross_index; /* next observer's descriptor index */
} stock_tx_observers[] = {
    { "router",       0,  7,  7  },
    { "cognition",    7,  14, 21 },
    { "event_bus",    21, 11, 32 },
    { "accumulators", 32, 14, 51 },
    { "registry",     46, 14, 63 },
    { "errors",       60, 4,  0  }
};
static int stock_adopt_ready[sizeof(stock_adopt_table) /
                             sizeof(stock_adopt_table[0])];
/* Dummy-handler tranche 44: knowledge cluster, separate
 * readiness. The final dummy set: with these installed,
 * every declared module has a real handler (281/281). */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} knowledge_handlers[] = {
    { "knowledge", knowledge_handle_message },
    { "knowledge_graph", knowledge_graph_handle_message },
    { "learning", learning_handle_message },
    { "learn", learn_handle_message }
};
static int knowledge_ready[sizeof(knowledge_handlers) /
                           sizeof(knowledge_handlers[0])];
/* Embodiment cluster: honest device discovery plus the gated
 * body command path, separate readiness. Installing these
 * handlers claims no hardware; availability is measured by
 * device_probe scans and commands refuse without a real body. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} embodiment_handlers[] = {
    { "device_probe", device_probe_handle_message },
    { "embodiment_interface", embodiment_interface_handle_message }
};
static int embodiment_ready[sizeof(embodiment_handlers) /
                            sizeof(embodiment_handlers[0])];
/* Environment/tool boundary modules: observation/action channels
 * and the tool registry. Handlers validate reports and accept
 * typed local commands; actions/tools without a registered
 * backend/executor refuse as unavailable, never fake execution. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} environment_handlers[] = {
    { "environment_interface", environment_interface_handle_message },
    { "tool_use", tool_use_handle_message }
};
static int environment_ready[sizeof(environment_handlers) /
                             sizeof(environment_handlers[0])];
/* Resource cluster: global ceilings/quotas and budgeted
 * allocation, separate readiness. Command handlers only;
 * allocation itself never crosses a port. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} resource_handlers[] = {
    { "resource_governor", resource_governor_handle_message },
    { "checked_allocation", checked_allocation_handle_message }
};
static int resource_ready[sizeof(resource_handlers) /
                          sizeof(resource_handlers[0])];
/* Active-learning cluster: typed local MSG_REQUEST commands
 * (acquisition add/select/outcome; experiment lifecycle).
 * Remote-origin commands reject in the handlers; nothing here
 * can accept or promote knowledge. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} active_learning_handlers[] = {
    { "active_learning", active_learning_handle_message },
    { "experiment_runner", experiment_runner_handle_message }
};
static int active_learning_ready[sizeof(active_learning_handlers) /
                                 sizeof(active_learning_handlers[0])];
/* New necessary modules: perception_fusion + action_selection.
 * Handlers installed like other clusters; action_selection gates
 * remain unset here, so selection abstains until a caller installs
 * safety+ethics gates — fail-closed, nothing executed. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} fusion_selection_handlers[] = {
    { "perception_fusion", perception_fusion_handle_message },
    { "action_selection", action_selection_handle_message }
};
static int fusion_selection_ready[sizeof(fusion_selection_handlers) /
                                  sizeof(fusion_selection_handlers[0])];
static int goal_ready;
/* Dummy-handler tranche 5: mind cluster, separate readiness. */
static const struct {
    const char* name;
    int (*handler)(const Message* msg);
} mind_handlers[] = {
    { "awareness", awareness_handle_message },
    { "attention", attention_handle_message },
    { "reasoning", reasoning_handle_message },
    { "consciousness", consciousness_handle_message },
    { "self_awareness", self_awareness_handle_message },
    { "brain", brain_handle_message }
};
static int mind_ready[sizeof(mind_handlers) /
                      sizeof(mind_handlers[0])];

static KnowledgeBase harness_kb;
static int harness_kb_ready;

const KnowledgeBase* harness_knowledge_base(void) {
    return harness_kb_ready ? &harness_kb : NULL;
}

/* Populate self_map/self_model from measured wiring. Adopted
 * stock nodes are keystone/present only where adoption actually
 * succeeded; capabilities are VERIFIED only with measured
 * evidence, CLAIMED/ABSENT otherwise stated honestly.
 * world_model is left empty: wiring fabricates no world fact.
 * Idempotent via kb_populated; any store rejection is counted
 * in state.errors and population is not claimed. */
static void harness_populate_knowledge_base(void) {
    if (state.kb_populated) return;
    int ok = 1;
    ok &= kb_map_add_node(&harness_kb, "harness", KB_NODE_INFRA,
                          KB_TIER_KEYSTONE, KB_PRESENCE_PRESENT) == KB_OK;
    ok &= kb_map_add_node(&harness_kb, "node_bus", KB_NODE_INFRA,
                          KB_TIER_KEYSTONE, KB_PRESENCE_PRESENT) == KB_OK;
    ok &= kb_map_add_node(&harness_kb, "knowledge_base", KB_NODE_INFRA,
                          KB_TIER_KEYSTONE, KB_PRESENCE_PRESENT) == KB_OK;
    ok &= kb_map_add_node(&harness_kb, "cognition", KB_NODE_MODULE,
                          KB_TIER_KEYSTONE, KB_PRESENCE_PRESENT) == KB_OK;
    for (unsigned int i = 0;
         i < sizeof(stock_adopt_table) / sizeof(stock_adopt_table[0]); ++i) {
        if (!stock_adopt_ready[i]) continue;
        /* Cognition is added above as a wired module; slice 2 also
         * adopts it, so only its adopts edge is added here --
         * a duplicate node would reject the whole population. */
        if (strcmp(stock_adopt_table[i].name, "cognition") != 0) {
            ok &= kb_map_add_node(&harness_kb, stock_adopt_table[i].name,
                                  KB_NODE_MODULE, KB_TIER_KEYSTONE,
                                  KB_PRESENCE_PRESENT) == KB_OK;
        }
        ok &= kb_map_add_edge(&harness_kb, "node_bus",
                              stock_adopt_table[i].name, "adopts", 0) == KB_OK;
    }
    ok &= kb_map_add_edge(&harness_kb, "harness", "node_bus",
                          "wires", 0) == KB_OK;
    ok &= kb_map_add_edge(&harness_kb, "harness", "knowledge_base",
                          "populates", 0) == KB_OK;
    ok &= kb_map_add_edge(&harness_kb, "harness", "cognition",
                          "wires", 0) == KB_OK;
    if (state.stock_nodes_adopted > 0) {
        ok &= kb_model_set_capability(
                  &harness_kb, "can_bus_adoption", KB_CAP_VERIFIED,
                  "receive-only stock adoption",
                  (uint32_t)state.stock_nodes_adopted) == KB_OK;
    } else {
        ok &= kb_model_set_capability(
                  &harness_kb, "can_bus_adoption", KB_CAP_CLAIMED,
                  "no stock node adopted in this wiring", 0) == KB_OK;
    }
    ok &= kb_model_set_capability(
              &harness_kb, "knowledge_promotion", KB_CAP_ABSENT,
              "PROPOSED-only; promotion gated on free-being ruling",
              0) == KB_OK;
    ok &= kb_model_set_capability(
              &harness_kb, "dynamic_loading", KB_CAP_CLAIMED,
              "dynload substrate present; no production caller",
              0) == KB_OK;
    ok &= kb_model_set_capability(
              &harness_kb, "world_model_facts", KB_CAP_CLAIMED,
              "store live; no fact fabricated at wiring time",
              0) == KB_OK;
    if (!ok) { state.errors++; return; }
    state.kb_populated = 1;
    state.kb_nodes = (int)harness_kb.node_count;
    state.kb_edges = (int)harness_kb.edge_count;
    state.kb_capabilities = (int)harness_kb.capability_count;
}

/* Semantic TX pair reasoning -> planning: planning is a Tier-0
 * substrate with no stock port, so it joins the bus plug-and-play
 * with a self-describing descriptor declaring only the
 * conclusion RX ID. Its handler routes semantic frames to the
 * consumer and everything else to the existing planning command
 * contract. Registration is idempotent; failure is reported in
 * state.errors and simply leaves the pair unjoined (publish
 * then rejects counted, cognition unaffected). */
static int harness_active_plan_exists(const char* target) {
    planning_state* ps = planning_get();
    if (!ps || !target) return 0;
    for (int i = 0; i < ps->plan_count && i < MAX_PLANS; i++) {
        if (ps->plans[i].active &&
            ps->plans[i].status == PLAN_ACTIVE &&
            strcmp(ps->plans[i].target_word, target) == 0) {
            return 1;
        }
    }
    return 0;
}

static int harness_planning_node_handler(const NodeBusFrame* frame,
                                         void* node_state) {
    (void)node_state;
    if (frame && frame->id == SEMANTIC_TX_CONCLUSION_ID &&
        semantic_tx_conclusion_is_frame(frame->data, frame->size)) {
        return semantic_tx_conclusion_consume(frame->data,
                                              frame->size);
    }
    return -1; /* planning commands keep their direct contract */
}

static int planning_node_ready;

static void harness_join_planning_node(void) {
    if (planning_node_ready) return;
    NodeBusNodeInfo existing;
    if (node_bus_find(SEMANTIC_TX_CONCLUSION_CONSUMER_NAME,
                      &existing) == 0) {
        planning_node_ready = 1;
        return;
    }
    static const uint32_t rx_ids[] = {SEMANTIC_TX_CONCLUSION_ID};
    NodeBusDescriptor desc;
    memset(&desc, 0, sizeof(desc));
    desc.name = SEMANTIC_TX_CONCLUSION_CONSUMER_NAME;
    desc.version_major = NODE_BUS_PROTOCOL_MAJOR;
    desc.version_minor = NODE_BUS_PROTOCOL_MINOR;
    desc.rx_ids = rx_ids;
    desc.rx_count = 1;
    desc.capabilities = NODE_BUS_CAP_CONSUME;
    desc.transport = NODE_BUS_TRANSPORT_IN_PROCESS;
    desc.handler = harness_planning_node_handler;
    if (node_bus_register(&desc) != NODE_BUS_OK) {
        fprintf(stderr, "[Harness] Planning node join failed.\n");
        state.errors++;
        return;
    }
    planning_node_ready = 1;
}

static int harness_adopt_stock_entry(unsigned int i) {
    NodeBusNodeInfo existing;
    if (stock_adopt_ready[i]) return 0;
    if (node_bus_find(stock_adopt_table[i].name, &existing) == 0 &&
        existing.adopted) {
        stock_adopt_ready[i] = 1;
        state.stock_nodes_adopted++;
        return 0;
    }
    if (kernel_get_port(stock_adopt_table[i].name) < 0) {
        fprintf(stderr, "[Harness] Stock node unavailable: %s.\n",
                stock_adopt_table[i].name);
        return -1;
    }
    NodeBusDescriptor desc;
    NodeBusStockIds ids;
    if (node_bus_stock_descriptor(stock_adopt_table[i].name,
                                  &desc, &ids) != NODE_BUS_OK) {
        fprintf(stderr, "[Harness] No generated descriptor: %s.\n",
                stock_adopt_table[i].name);
        return -1;
    }
    /* Generated descriptor declares the node's own report ID
     * (plus the semantic RX ID for world_model); partition
     * observers additionally declare their TX range and the
     * next observer's TX ID. rx_ids[0] stays the node's own
     * report ID, which announce_stock_tx reports. */
    uint32_t rx_ids[NODE_BUS_MAX_IDS];
    size_t rx_count = 0;
    for (size_t k = 0; k < desc.rx_count; k++) {
        rx_ids[rx_count++] = ids.rx_ids[k];
    }
    for (size_t o = 0;
         o < sizeof(stock_tx_observers) /
                 sizeof(stock_tx_observers[0]);
         o++) {
        if (strcmp(stock_adopt_table[i].name,
                   stock_tx_observers[o].name) != 0) {
            continue;
        }
        for (uint32_t k = 0; k < stock_tx_observers[o].count; k++) {
            rx_ids[rx_count++] = NODE_BUS_STOCK_TX_BASE +
                                 stock_tx_observers[o].first_index + k;
        }
        rx_ids[rx_count++] = NODE_BUS_STOCK_TX_BASE +
                             stock_tx_observers[o].cross_index;
    }
    desc.rx_ids = rx_ids;
    desc.rx_count = rx_count;
    if (node_bus_adopt(&desc, stock_adopt_table[i].handler) != 0) {
        fprintf(stderr, "[Harness] Stock node adoption failed: %s.\n",
                stock_adopt_table[i].name);
        return -1;
    }
    stock_adopt_ready[i] = 1;
    state.stock_nodes_adopted++;
    return 0;
}

void harness_init(void) {
    memset(&state, 0, sizeof(state));
    memset(handler_ready, 0, sizeof(handler_ready));
    memset(sensor_ready, 0, sizeof(sensor_ready));
    memset(route_ready, 0, sizeof(route_ready));
    episodic_ready = 0;
    sensor_timer_id = 0;
    agency_timer_id = 0;
    cognition_observations_ready = 0;
    memset(periphery_ready, 0, sizeof(periphery_ready));
    memset(memory_ready, 0, sizeof(memory_ready));
    memset(affect_ready, 0, sizeof(affect_ready));
    memset(values_ready, 0, sizeof(values_ready));
    memset(body_ready, 0, sizeof(body_ready));
    memset(language_ready, 0, sizeof(language_ready));
    memset(observability_ready, 0, sizeof(observability_ready));
    memset(identity_ready, 0, sizeof(identity_ready));
    memset(diagnostics_ready, 0, sizeof(diagnostics_ready));
    memset(ipc_ready, 0, sizeof(ipc_ready));
    memset(time_ready, 0, sizeof(time_ready));
    memset(network_ready, 0, sizeof(network_ready));
    memset(transport_ready, 0, sizeof(transport_ready));
    memset(alerting_ready, 0, sizeof(alerting_ready));
    memset(numeric_ready, 0, sizeof(numeric_ready));
    memset(files_ready, 0, sizeof(files_ready));
    memset(source_ready, 0, sizeof(source_ready));
    memset(translation_ready, 0, sizeof(translation_ready));
    memset(function_ready, 0, sizeof(function_ready));
    memset(variable_ready, 0, sizeof(variable_ready));
    memset(type_ready, 0, sizeof(type_ready));
    memset(contract_ready, 0, sizeof(contract_ready));
    memset(change_ready, 0, sizeof(change_ready));
    memset(build_ready, 0, sizeof(build_ready));
    memset(lexical_ready, 0, sizeof(lexical_ready));
    memset(layout_ready, 0, sizeof(layout_ready));
    memset(representation_ready, 0, sizeof(representation_ready));
    memset(attribute_ready, 0, sizeof(attribute_ready));
    memset(registry_ready, 0, sizeof(registry_ready));
    memset(action_ready, 0, sizeof(action_ready));
    memset(channel_ready, 0, sizeof(channel_ready));
    memset(primitive_ready, 0, sizeof(primitive_ready));
    memset(xmacro_ready, 0, sizeof(xmacro_ready));
    memset(structure_ready, 0, sizeof(structure_ready));
    memset(growth_ready, 0, sizeof(growth_ready));
    memset(model_ready, 0, sizeof(model_ready));
    memset(metacode_ready, 0, sizeof(metacode_ready));
    memset(substrate_ready, 0, sizeof(substrate_ready));
    memset(regulation_ready, 0, sizeof(regulation_ready));
    memset(interface_ready, 0, sizeof(interface_ready));
    memset(evolution_ready, 0, sizeof(evolution_ready));
    memset(integrity_ready, 0, sizeof(integrity_ready));
    memset(kernel_ready, 0, sizeof(kernel_ready));
    memset(stock_adopt_ready, 0, sizeof(stock_adopt_ready));
    planning_node_ready = 0;
    assembly_init(&assembly_store);
    assembly_tick = 0;
    assembly_ready = 0;
    memset(knowledge_ready, 0, sizeof(knowledge_ready));
    memset(embodiment_ready, 0, sizeof(embodiment_ready));
    memset(resource_ready, 0, sizeof(resource_ready));
    memset(active_learning_ready, 0, sizeof(active_learning_ready));
    memset(fusion_selection_ready, 0, sizeof(fusion_selection_ready));
    goal_ready = 0;
    memset(mind_ready, 0, sizeof(mind_ready));
    kb_init(&harness_kb);
    harness_kb_ready = 1;
    /* Semantic TX consumer grounds into this store PROPOSED. */
    semantic_tx_observation_reset(&harness_kb);
    semantic_tx_conclusion_reset(planning_create,
                                 harness_active_plan_exists);
    semantic_tx_recall_reset(harness_record_recall_hypothesis,
                             harness_recall_hypothesis_exists);
    sensors_set_cognition_observations_ready(0);
    fabric_init(fabric_state());
    state.initialized = 1;
}


/* Lane AG: feed the assembly store from real declared structure.
 * Nodes are the declared-route endpoints plus adopted stock nodes;
 * adopted stock modules (slices 1-4, the 64 necessary) are
 * seeds. Each declared
 * route proposes one bond on DESCRIPTOR evidence (a declared link,
 * not an observed exchange). A bond touching a seed also gets SEED
 * corroboration, reaching tau=2 and STABLE; every other bond stays
 * PROVISIONAL with no authority until a second independent class
 * (e.g. an observed successful exchange) corroborates it. Nothing
 * is claimed stable on one signal. Idempotent per connect: bonds
 * already present are left as they are. */
static int assembly_is_seed(const char* name) {
    for (unsigned int i = 0;
         i < sizeof(stock_adopt_table) / sizeof(stock_adopt_table[0]);
         ++i) {
        if (stock_adopt_ready[i] &&
            strcmp(stock_adopt_table[i].name, name) == 0)
            return 1;
    }
    return 0;
}

static void assembly_feed_declared(void) {
    for (unsigned int i = 0; i < sizeof(routes) / sizeof(routes[0]); ++i) {
        const char* ends[2] = { routes[i].source, routes[i].target };
        for (int e = 0; e < 2; ++e) {
            int rc = assembly_add_node(&assembly_store, ends[e],
                                       assembly_is_seed(ends[e]) != 0);
            if (rc != ASSEMBLY_OK && rc != ASSEMBLY_ERR_DUPLICATE)
                state.errors++;
        }
    }
    for (unsigned int i = 0;
         i < sizeof(stock_adopt_table) / sizeof(stock_adopt_table[0]);
         ++i) {
        if (!stock_adopt_ready[i]) continue;
        int rc = assembly_add_node(&assembly_store,
                                   stock_adopt_table[i].name, true);
        if (rc != ASSEMBLY_OK && rc != ASSEMBLY_ERR_DUPLICATE)
            state.errors++;
    }
    for (unsigned int i = 0; i < sizeof(routes) / sizeof(routes[0]); ++i) {
        AssemblyBond existing;
        if (assembly_bond(&assembly_store, routes[i].source,
                          routes[i].target, &existing) == ASSEMBLY_OK)
            continue;
        if (assembly_propose(&assembly_store, routes[i].source,
                             routes[i].target,
                             ASSEMBLY_EVIDENCE_DESCRIPTOR,
                             ++assembly_tick) != ASSEMBLY_OK) {
            state.errors++;
            continue;
        }
        if (assembly_is_seed(routes[i].source) ||
            assembly_is_seed(routes[i].target)) {
            if (assembly_corroborate(&assembly_store, routes[i].source,
                                     routes[i].target,
                                     ASSEMBLY_EVIDENCE_SEED,
                                     ++assembly_tick) != ASSEMBLY_OK)
                state.errors++;
        }
    }
    AssemblyStats stats;
    assembly_stats(&assembly_store, &stats);
    state.assembly_nodes = (int)stats.nodes;
    state.assembly_bonds = (int)(stats.provisional + stats.stable +
                                 stats.weakening);
    state.assembly_stable_bonds = (int)stats.stable;
    state.assembly_yield_per_mille = stats.yield_per_mille;
    assembly_ready = 1;
}

int harness_assembly_stats(AssemblyStats* out) {
    if (!out || !assembly_ready) return -1;
    assembly_stats(&assembly_store, out);
    return 0;
}

int harness_assembly_bond_authoritative(const char* a, const char* b) {
    if (!assembly_ready) return 0;
    return assembly_bond_authoritative(&assembly_store, a, b) ? 1 : 0;
}

int harness_assembly_record_exchange(const char* a, const char* b,
                                     int success) {
    if (!assembly_ready) return -1;
    int rc = assembly_record_exchange(&assembly_store, a, b,
                                      success != 0, ++assembly_tick);
    if (rc != ASSEMBLY_OK) return -1;
    AssemblyStats stats;
    assembly_stats(&assembly_store, &stats);
    state.assembly_bonds = (int)(stats.provisional + stats.stable +
                                 stats.weakening);
    state.assembly_stable_bonds = (int)stats.stable;
    state.assembly_yield_per_mille = stats.yield_per_mille;
    return 0;
}

const Assembly* harness_assembly(void) {
    return assembly_ready ? &assembly_store : NULL;
}

int harness_connect(void) {
    if (!state.initialized) harness_init();
    if (state.connected) return 0;

    if (!handler_ready[0]) {
        if (kernel_set_module_handler("working_memory",
                                      working_memory_handle_message) == 0) {
            handler_ready[0] = 1;
            state.handlers_installed++;
        } else {
            state.errors++;
        }
    }

    if (!handler_ready[1]) {
        if (kernel_set_module_handler("event_bus",
                                      event_bus_handle_message) == 0) {
            handler_ready[1] = 1;
            state.handlers_installed++;
        } else {
            state.errors++;
        }
    }

    if (!handler_ready[2]) {
        if (kernel_set_module_handler("episodic_memory",
                                      episodic_memory_handle_message) == 0) {
            handler_ready[2] = 1;
            state.handlers_installed++;
        } else {
            state.errors++;
        }
    }

    if (!handler_ready[3] ||
        state.sensor_subscriptions !=
            (int)(sizeof(sensor_links) / sizeof(sensor_links[0]))) {
        if (harness_restore_sensor_handler() != 0) {
            state.errors++;
        }
    }

    /* Milestone B: fifth handler, separate readiness. A failure here
     * is reported, typed delivery stays off, and it does not fail
     * startup or touch the connected predicate below: B cannot break
     * A. Deliberately not counted in state.errors, which tracks the
     * connected set; the readiness query is the failure signal. */
    if (!cognition_observations_ready) {
        if (harness_restore_cognition_handler() != 0) {
            fprintf(stderr, "[Harness] Cognition observations unavailable; typed delivery off.\n");
        }
    }



    /* Dummy-handler tranche 1: install periphery handlers. Failure
     * is reported and counted in periphery_handlers_installed only;
     * it does not touch the connected predicate or state.errors
     * (the cognition precedent). */
    for (unsigned int i = 0;
         i < sizeof(periphery_handlers) / sizeof(periphery_handlers[0]);
         ++i) {
        if (periphery_ready[i]) continue;
        if (kernel_get_port(periphery_handlers[i].name) >= 0 &&
            kernel_set_module_handler(periphery_handlers[i].name,
                                      periphery_handlers[i].handler) == 0) {
            periphery_ready[i] = 1;
            state.periphery_handlers_installed++;
        } else {
            fprintf(stderr, "[Harness] Periphery handler unavailable: %s.\n",
                    periphery_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 2: install memory-cluster handlers,
     * same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(memory_handlers) / sizeof(memory_handlers[0]);
         ++i) {
        if (memory_ready[i]) continue;
        if (kernel_get_port(memory_handlers[i].name) >= 0 &&
            kernel_set_module_handler(memory_handlers[i].name,
                                      memory_handlers[i].handler) == 0) {
            memory_ready[i] = 1;
            state.memory_handlers_installed++;
        } else {
            fprintf(stderr, "[Harness] Memory handler unavailable: %s.\n",
                    memory_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 3: install affect-cluster handlers,
     * same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(affect_handlers) / sizeof(affect_handlers[0]);
         ++i) {
        if (affect_ready[i]) continue;
        if (kernel_get_port(affect_handlers[i].name) >= 0 &&
            kernel_set_module_handler(affect_handlers[i].name,
                                      affect_handlers[i].handler) == 0) {
            affect_ready[i] = 1;
            state.affect_handlers_installed++;
        } else {
            fprintf(stderr, "[Harness] Affect handler unavailable: %s.\n",
                    affect_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 4: install values-cluster handlers,
     * same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(values_handlers) / sizeof(values_handlers[0]);
         ++i) {
        if (values_ready[i]) continue;
        if (kernel_get_port(values_handlers[i].name) >= 0 &&
            kernel_set_module_handler(values_handlers[i].name,
                                      values_handlers[i].handler) == 0) {
            values_ready[i] = 1;
            state.values_handlers_installed++;
        } else {
            fprintf(stderr, "[Harness] Values handler unavailable: %s.\n",
                    values_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 5: install mind-cluster handlers,
     * same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(mind_handlers) / sizeof(mind_handlers[0]);
         ++i) {
        if (mind_ready[i]) continue;
        if (kernel_get_port(mind_handlers[i].name) >= 0 &&
            kernel_set_module_handler(mind_handlers[i].name,
                                      mind_handlers[i].handler) == 0) {
            mind_ready[i] = 1;
            state.mind_handlers_installed++;
        } else {
            fprintf(stderr, "[Harness] Mind handler unavailable: %s.\n",
                    mind_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 6: install body-cluster handlers,
     * same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(body_handlers) / sizeof(body_handlers[0]);
         ++i) {
        if (body_ready[i]) continue;
        if (kernel_get_port(body_handlers[i].name) >= 0 &&
            kernel_set_module_handler(body_handlers[i].name,
                                      body_handlers[i].handler) == 0) {
            body_ready[i] = 1;
            state.body_handlers_installed++;
        } else {
            fprintf(stderr, "[Harness] Body handler unavailable: %s.\n",
                    body_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 7: install language-cluster handlers,
     * same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(language_handlers) / sizeof(language_handlers[0]);
         ++i) {
        if (language_ready[i]) continue;
        if (kernel_get_port(language_handlers[i].name) >= 0 &&
            kernel_set_module_handler(language_handlers[i].name,
                                      language_handlers[i].handler) == 0) {
            language_ready[i] = 1;
            state.language_handlers_installed++;
        } else {
            fprintf(stderr, "[Harness] Language handler unavailable: %s.\n",
                    language_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 8: install observability-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(observability_handlers) /
                 sizeof(observability_handlers[0]);
         ++i) {
        if (observability_ready[i]) continue;
        if (kernel_get_port(observability_handlers[i].name) >= 0 &&
            kernel_set_module_handler(observability_handlers[i].name,
                                      observability_handlers[i].handler) == 0) {
            observability_ready[i] = 1;
            state.observability_handlers_installed++;
        } else {
            fprintf(stderr, "[Harness] Observability handler unavailable: %s.\n",
                    observability_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 9: install identity-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(identity_handlers) /
                 sizeof(identity_handlers[0]);
         ++i) {
        if (identity_ready[i]) continue;
        if (kernel_get_port(identity_handlers[i].name) >= 0 &&
            kernel_set_module_handler(identity_handlers[i].name,
                                      identity_handlers[i].handler) == 0) {
            identity_ready[i] = 1;
            state.identity_handlers_installed++;
        } else {
            fprintf(stderr, "[Harness] Identity handler unavailable: %s.\n",
                    identity_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 10: install diagnostics-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(diagnostics_handlers) /
                 sizeof(diagnostics_handlers[0]);
         ++i) {
        if (diagnostics_ready[i]) continue;
        if (kernel_get_port(diagnostics_handlers[i].name) >= 0 &&
            kernel_set_module_handler(diagnostics_handlers[i].name,
                                      diagnostics_handlers[i].handler) == 0) {
            diagnostics_ready[i] = 1;
            state.diagnostics_handlers_installed++;
        } else {
            fprintf(stderr, "[Harness] Diagnostics handler unavailable: %s.\n",
                    diagnostics_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 11: install ipc-cluster handlers,
     * same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(ipc_handlers) / sizeof(ipc_handlers[0]);
         ++i) {
        if (ipc_ready[i]) continue;
        if (kernel_get_port(ipc_handlers[i].name) >= 0 &&
            kernel_set_module_handler(ipc_handlers[i].name,
                                      ipc_handlers[i].handler) == 0) {
            ipc_ready[i] = 1;
            state.ipc_handlers_installed++;
        } else {
            fprintf(stderr, "[Harness] IPC handler unavailable: %s.\n",
                    ipc_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 12: install time-cluster handlers,
     * same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(time_handlers) / sizeof(time_handlers[0]);
         ++i) {
        if (time_ready[i]) continue;
        if (kernel_get_port(time_handlers[i].name) >= 0 &&
            kernel_set_module_handler(time_handlers[i].name,
                                      time_handlers[i].handler) == 0) {
            time_ready[i] = 1;
            state.time_handlers_installed++;
        } else {
            fprintf(stderr, "[Harness] Time handler unavailable: %s.\n",
                    time_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 13: install network-cluster handlers,
     * same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(network_handlers) / sizeof(network_handlers[0]);
         ++i) {
        if (network_ready[i]) continue;
        if (kernel_get_port(network_handlers[i].name) >= 0 &&
            kernel_set_module_handler(network_handlers[i].name,
                                      network_handlers[i].handler) == 0) {
            network_ready[i] = 1;
            state.network_handlers_installed++;
        } else {
            fprintf(stderr, "[Harness] Network handler unavailable: %s.\n",
                    network_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 14: install transport-cluster handlers,
     * same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(transport_handlers) / sizeof(transport_handlers[0]);
         ++i) {
        if (transport_ready[i]) continue;
        if (kernel_get_port(transport_handlers[i].name) >= 0 &&
            kernel_set_module_handler(transport_handlers[i].name,
                                      transport_handlers[i].handler) == 0) {
            transport_ready[i] = 1;
            state.transport_handlers_installed++;
        } else {
            fprintf(stderr, "[Harness] Transport handler unavailable: %s.\n",
                    transport_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 15: install alerting-cluster handlers,
     * same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(alerting_handlers) / sizeof(alerting_handlers[0]);
         ++i) {
        if (alerting_ready[i]) continue;
        if (kernel_get_port(alerting_handlers[i].name) >= 0 &&
            kernel_set_module_handler(alerting_handlers[i].name,
                                      alerting_handlers[i].handler) == 0) {
            alerting_ready[i] = 1;
            state.alerting_handlers_installed++;
        } else {
            fprintf(stderr, "[Harness] Alerting handler unavailable: %s.\n",
                    alerting_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 16: install numeric-cluster handlers,
     * same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(numeric_handlers) / sizeof(numeric_handlers[0]);
         ++i) {
        if (numeric_ready[i]) continue;
        if (kernel_get_port(numeric_handlers[i].name) >= 0 &&
            kernel_set_module_handler(numeric_handlers[i].name,
                                      numeric_handlers[i].handler) == 0) {
            numeric_ready[i] = 1;
            state.numeric_handlers_installed++;
        } else {
            fprintf(stderr, "[Harness] Numeric handler unavailable: %s.\n",
                    numeric_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 17: install files-cluster handlers,
     * same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(files_handlers) / sizeof(files_handlers[0]);
         ++i) {
        if (files_ready[i]) continue;
        if (kernel_get_port(files_handlers[i].name) >= 0 &&
            kernel_set_module_handler(files_handlers[i].name,
                                      files_handlers[i].handler) == 0) {
            files_ready[i] = 1;
            state.files_handlers_installed++;
        } else {
            fprintf(stderr, "[Harness] Files handler unavailable: %s.\n",
                    files_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 18: install source-cluster handlers,
     * same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(source_handlers) / sizeof(source_handlers[0]);
         ++i) {
        if (source_ready[i]) continue;
        if (kernel_get_port(source_handlers[i].name) >= 0 &&
            kernel_set_module_handler(source_handlers[i].name,
                                      source_handlers[i].handler) == 0) {
            source_ready[i] = 1;
            state.source_handlers_installed++;
        } else {
            fprintf(stderr, "[Harness] Source handler unavailable: %s.\n",
                    source_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 19: install translation-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(translation_handlers) /
                 sizeof(translation_handlers[0]);
         ++i) {
        if (translation_ready[i]) continue;
        if (kernel_get_port(translation_handlers[i].name) >= 0 &&
            kernel_set_module_handler(translation_handlers[i].name,
                                      translation_handlers[i].handler) == 0) {
            translation_ready[i] = 1;
            state.translation_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Translation handler unavailable: %s.\n",
                    translation_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 20: install function-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(function_handlers) /
                 sizeof(function_handlers[0]);
         ++i) {
        if (function_ready[i]) continue;
        if (kernel_get_port(function_handlers[i].name) >= 0 &&
            kernel_set_module_handler(function_handlers[i].name,
                                      function_handlers[i].handler) == 0) {
            function_ready[i] = 1;
            state.function_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Function handler unavailable: %s.\n",
                    function_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 21: install variable-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(variable_handlers) /
                 sizeof(variable_handlers[0]);
         ++i) {
        if (variable_ready[i]) continue;
        if (kernel_get_port(variable_handlers[i].name) >= 0 &&
            kernel_set_module_handler(variable_handlers[i].name,
                                      variable_handlers[i].handler) == 0) {
            variable_ready[i] = 1;
            state.variable_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Variable handler unavailable: %s.\n",
                    variable_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 22: install type-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(type_handlers) /
                 sizeof(type_handlers[0]);
         ++i) {
        if (type_ready[i]) continue;
        if (kernel_get_port(type_handlers[i].name) >= 0 &&
            kernel_set_module_handler(type_handlers[i].name,
                                      type_handlers[i].handler) == 0) {
            type_ready[i] = 1;
            state.type_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Type handler unavailable: %s.\n",
                    type_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 23: install contract-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(contract_handlers) /
                 sizeof(contract_handlers[0]);
         ++i) {
        if (contract_ready[i]) continue;
        if (kernel_get_port(contract_handlers[i].name) >= 0 &&
            kernel_set_module_handler(contract_handlers[i].name,
                                      contract_handlers[i].handler) == 0) {
            contract_ready[i] = 1;
            state.contract_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Contract handler unavailable: %s.\n",
                    contract_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 24: install change-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(change_handlers) /
                 sizeof(change_handlers[0]);
         ++i) {
        if (change_ready[i]) continue;
        if (kernel_get_port(change_handlers[i].name) >= 0 &&
            kernel_set_module_handler(change_handlers[i].name,
                                      change_handlers[i].handler) == 0) {
            change_ready[i] = 1;
            state.change_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Change handler unavailable: %s.\n",
                    change_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 25: install build-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(build_handlers) /
                 sizeof(build_handlers[0]);
         ++i) {
        if (build_ready[i]) continue;
        if (kernel_get_port(build_handlers[i].name) >= 0 &&
            kernel_set_module_handler(build_handlers[i].name,
                                      build_handlers[i].handler) == 0) {
            build_ready[i] = 1;
            state.build_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Build handler unavailable: %s.\n",
                    build_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 26: install lexical-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(lexical_handlers) /
                 sizeof(lexical_handlers[0]);
         ++i) {
        if (lexical_ready[i]) continue;
        if (kernel_get_port(lexical_handlers[i].name) >= 0 &&
            kernel_set_module_handler(lexical_handlers[i].name,
                                      lexical_handlers[i].handler) == 0) {
            lexical_ready[i] = 1;
            state.lexical_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Lexical handler unavailable: %s.\n",
                    lexical_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 27: install layout-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(layout_handlers) /
                 sizeof(layout_handlers[0]);
         ++i) {
        if (layout_ready[i]) continue;
        if (kernel_get_port(layout_handlers[i].name) >= 0 &&
            kernel_set_module_handler(layout_handlers[i].name,
                                      layout_handlers[i].handler) == 0) {
            layout_ready[i] = 1;
            state.layout_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Layout handler unavailable: %s.\n",
                    layout_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 28: install representation-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(representation_handlers) /
                 sizeof(representation_handlers[0]);
         ++i) {
        if (representation_ready[i]) continue;
        if (kernel_get_port(representation_handlers[i].name) >= 0 &&
            kernel_set_module_handler(representation_handlers[i].name,
                                      representation_handlers[i].handler) == 0) {
            representation_ready[i] = 1;
            state.representation_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Representation handler unavailable: %s.\n",
                    representation_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 29: install attribute-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(attribute_handlers) /
                 sizeof(attribute_handlers[0]);
         ++i) {
        if (attribute_ready[i]) continue;
        if (kernel_get_port(attribute_handlers[i].name) >= 0 &&
            kernel_set_module_handler(attribute_handlers[i].name,
                                      attribute_handlers[i].handler) == 0) {
            attribute_ready[i] = 1;
            state.attribute_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Attribute handler unavailable: %s.\n",
                    attribute_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 30: install registry-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(registry_handlers) /
                 sizeof(registry_handlers[0]);
         ++i) {
        if (registry_ready[i]) continue;
        if (kernel_get_port(registry_handlers[i].name) >= 0 &&
            kernel_set_module_handler(registry_handlers[i].name,
                                      registry_handlers[i].handler) == 0) {
            registry_ready[i] = 1;
            state.registry_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Registry handler unavailable: %s.\n",
                    registry_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 31: install action-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(action_handlers) /
                 sizeof(action_handlers[0]);
         ++i) {
        if (action_ready[i]) continue;
        if (kernel_get_port(action_handlers[i].name) >= 0 &&
            kernel_set_module_handler(action_handlers[i].name,
                                      action_handlers[i].handler) == 0) {
            action_ready[i] = 1;
            state.action_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Action handler unavailable: %s.\n",
                    action_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 32: install channel-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(channel_handlers) /
                 sizeof(channel_handlers[0]);
         ++i) {
        if (channel_ready[i]) continue;
        if (kernel_get_port(channel_handlers[i].name) >= 0 &&
            kernel_set_module_handler(channel_handlers[i].name,
                                      channel_handlers[i].handler) == 0) {
            channel_ready[i] = 1;
            state.channel_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Channel handler unavailable: %s.\n",
                    channel_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 33: install primitive-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(primitive_handlers) /
                 sizeof(primitive_handlers[0]);
         ++i) {
        if (primitive_ready[i]) continue;
        if (kernel_get_port(primitive_handlers[i].name) >= 0 &&
            kernel_set_module_handler(primitive_handlers[i].name,
                                      primitive_handlers[i].handler) == 0) {
            primitive_ready[i] = 1;
            state.primitive_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Primitive handler unavailable: %s.\n",
                    primitive_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 34: install xmacro-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(xmacro_handlers) /
                 sizeof(xmacro_handlers[0]);
         ++i) {
        if (xmacro_ready[i]) continue;
        if (kernel_get_port(xmacro_handlers[i].name) >= 0 &&
            kernel_set_module_handler(xmacro_handlers[i].name,
                                      xmacro_handlers[i].handler) == 0) {
            xmacro_ready[i] = 1;
            state.xmacro_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Xmacro handler unavailable: %s.\n",
                    xmacro_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 35: install structure-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(structure_handlers) /
                 sizeof(structure_handlers[0]);
         ++i) {
        if (structure_ready[i]) continue;
        if (kernel_get_port(structure_handlers[i].name) >= 0 &&
            kernel_set_module_handler(structure_handlers[i].name,
                                      structure_handlers[i].handler) == 0) {
            structure_ready[i] = 1;
            state.structure_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Structure handler unavailable: %s.\n",
                    structure_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 36: install growth-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(growth_handlers) /
                 sizeof(growth_handlers[0]);
         ++i) {
        if (growth_ready[i]) continue;
        if (kernel_get_port(growth_handlers[i].name) >= 0 &&
            kernel_set_module_handler(growth_handlers[i].name,
                                      growth_handlers[i].handler) == 0) {
            growth_ready[i] = 1;
            state.growth_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Growth handler unavailable: %s.\n",
                    growth_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 37: install model-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(model_handlers) /
                 sizeof(model_handlers[0]);
         ++i) {
        if (model_ready[i]) continue;
        if (kernel_get_port(model_handlers[i].name) >= 0 &&
            kernel_set_module_handler(model_handlers[i].name,
                                      model_handlers[i].handler) == 0) {
            model_ready[i] = 1;
            state.model_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Model handler unavailable: %s.\n",
                    model_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 38: install metacode-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(metacode_handlers) /
                 sizeof(metacode_handlers[0]);
         ++i) {
        if (metacode_ready[i]) continue;
        if (kernel_get_port(metacode_handlers[i].name) >= 0 &&
            kernel_set_module_handler(metacode_handlers[i].name,
                                      metacode_handlers[i].handler) == 0) {
            metacode_ready[i] = 1;
            state.metacode_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Metacode handler unavailable: %s.\n",
                    metacode_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 39: install substrate-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(substrate_handlers) /
                 sizeof(substrate_handlers[0]);
         ++i) {
        if (substrate_ready[i]) continue;
        if (kernel_get_port(substrate_handlers[i].name) >= 0 &&
            kernel_set_module_handler(substrate_handlers[i].name,
                                      substrate_handlers[i].handler) == 0) {
            substrate_ready[i] = 1;
            state.substrate_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Substrate handler unavailable: %s.\n",
                    substrate_handlers[i].name);
        }
    }

    /* Regulation modules: install handlers, same separate-readiness
     * contract as the substrate cluster. */
    for (unsigned int i = 0;
         i < sizeof(regulation_handlers) /
                 sizeof(regulation_handlers[0]);
         ++i) {
        if (regulation_ready[i]) continue;
        if (kernel_get_port(regulation_handlers[i].name) >= 0 &&
            kernel_set_module_handler(regulation_handlers[i].name,
                                      regulation_handlers[i].handler) == 0) {
            regulation_ready[i] = 1;
            state.regulation_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Regulation handler unavailable: %s.\n",
                    regulation_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 40: install interface-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(interface_handlers) /
                 sizeof(interface_handlers[0]);
         ++i) {
        if (interface_ready[i]) continue;
        if (kernel_get_port(interface_handlers[i].name) >= 0 &&
            kernel_set_module_handler(interface_handlers[i].name,
                                      interface_handlers[i].handler) == 0) {
            interface_ready[i] = 1;
            state.interface_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Interface handler unavailable: %s.\n",
                    interface_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 41: install evolution-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(evolution_handlers) /
                 sizeof(evolution_handlers[0]);
         ++i) {
        if (evolution_ready[i]) continue;
        if (kernel_get_port(evolution_handlers[i].name) >= 0 &&
            kernel_set_module_handler(evolution_handlers[i].name,
                                      evolution_handlers[i].handler) == 0) {
            evolution_ready[i] = 1;
            state.evolution_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Evolution handler unavailable: %s.\n",
                    evolution_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 42: install integrity-cluster
     * handlers, same separate-readiness contract as tranche 1. */
    for (unsigned int i = 0;
         i < sizeof(integrity_handlers) /
                 sizeof(integrity_handlers[0]);
         ++i) {
        if (integrity_ready[i]) continue;
        if (kernel_get_port(integrity_handlers[i].name) >= 0 &&
            kernel_set_module_handler(integrity_handlers[i].name,
                                      integrity_handlers[i].handler) == 0) {
            integrity_ready[i] = 1;
            state.integrity_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Integrity handler unavailable: %s.\n",
                    integrity_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 43: install kernel-cluster
     * handlers, same separate-readiness contract as tranche 1.
     * These handlers only validate reported totals against
     * live state; arbitration, routing, supervision, and
     * homeostasis tables are never mutated by a message. */
    for (unsigned int i = 0;
         i < sizeof(kernel_handlers) /
                 sizeof(kernel_handlers[0]);
         ++i) {
        if (kernel_ready[i]) continue;
        if (kernel_get_port(kernel_handlers[i].name) >= 0 &&
            kernel_set_module_handler(kernel_handlers[i].name,
                                      kernel_handlers[i].handler) == 0) {
            kernel_ready[i] = 1;
            state.kernel_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Kernel handler unavailable: %s.\n",
                    kernel_handlers[i].name);
        }
    }

    /* Dummy-handler tranche 44: install knowledge-cluster
     * handlers, same separate-readiness contract as tranche 1.
     * These handlers only validate reported totals against
     * live state; facts, assertions (including their PROPOSED/
     * ACCEPTED status), experiences, patterns, skills, and
     * learned concepts change only through the explicit
     * module APIs, and no message can teach or promote. */
    for (unsigned int i = 0;
         i < sizeof(knowledge_handlers) /
                 sizeof(knowledge_handlers[0]);
         ++i) {
        if (knowledge_ready[i]) continue;
        if (kernel_get_port(knowledge_handlers[i].name) >= 0 &&
            kernel_set_module_handler(knowledge_handlers[i].name,
                                      knowledge_handlers[i].handler) == 0) {
            knowledge_ready[i] = 1;
            state.knowledge_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Knowledge handler unavailable: %s.\n",
                    knowledge_handlers[i].name);
        }
    }

    /* Embodiment cluster handlers, separate readiness. */
    for (unsigned int i = 0;
         i < sizeof(embodiment_handlers) / sizeof(embodiment_handlers[0]);
         ++i) {
        if (embodiment_ready[i]) continue;
        if (kernel_get_port(embodiment_handlers[i].name) >= 0 &&
            kernel_set_module_handler(embodiment_handlers[i].name,
                                      embodiment_handlers[i].handler) == 0) {
            embodiment_ready[i] = 1;
            state.embodiment_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Embodiment handler unavailable: %s.\n",
                    embodiment_handlers[i].name);
        }
    }

    /* Environment cluster handlers, separate readiness. */
    for (unsigned int i = 0;
         i < sizeof(environment_handlers) / sizeof(environment_handlers[0]);
         ++i) {
        if (environment_ready[i]) continue;
        if (kernel_get_port(environment_handlers[i].name) >= 0 &&
            kernel_set_module_handler(environment_handlers[i].name,
                                      environment_handlers[i].handler) == 0) {
            environment_ready[i] = 1;
            state.environment_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Environment handler unavailable: %s.\n",
                    environment_handlers[i].name);
        }
    }

    /* Resource cluster handlers, separate readiness. */
    for (unsigned int i = 0;
         i < sizeof(resource_handlers) / sizeof(resource_handlers[0]);
         ++i) {
        if (resource_ready[i]) continue;
        if (kernel_get_port(resource_handlers[i].name) >= 0 &&
            kernel_set_module_handler(resource_handlers[i].name,
                                      resource_handlers[i].handler) == 0) {
            resource_ready[i] = 1;
            state.resource_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Resource handler unavailable: %s.\n",
                    resource_handlers[i].name);
        }
    }

    /* Active-learning cluster handlers, separate readiness. */
    for (unsigned int i = 0;
         i < sizeof(active_learning_handlers) / sizeof(active_learning_handlers[0]);
         ++i) {
        if (active_learning_ready[i]) continue;
        if (kernel_get_port(active_learning_handlers[i].name) >= 0 &&
            kernel_set_module_handler(active_learning_handlers[i].name,
                                      active_learning_handlers[i].handler) == 0) {
            active_learning_ready[i] = 1;
            state.active_learning_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Active-learning handler unavailable: %s.\n",
                    active_learning_handlers[i].name);
        }
    }

    /* Fusion/selection cluster handlers, separate readiness. */
    for (unsigned int i = 0;
         i < sizeof(fusion_selection_handlers) / sizeof(fusion_selection_handlers[0]);
         ++i) {
        if (fusion_selection_ready[i]) continue;
        if (kernel_get_port(fusion_selection_handlers[i].name) >= 0 &&
            kernel_set_module_handler(fusion_selection_handlers[i].name,
                                      fusion_selection_handlers[i].handler) == 0) {
            fusion_selection_ready[i] = 1;
            state.fusion_selection_handlers_installed++;
        } else {
            fprintf(stderr,
                    "[Harness] Fusion/selection handler unavailable: %s.\n",
                    fusion_selection_handlers[i].name);
        }
    }

    /* Typed local goal commands are a separate readiness slice. */
    if (!goal_ready) {
        if (kernel_get_port("goal") >= 0 &&
            kernel_set_module_handler("goal", goal_handle_message) == 0) {
            goal_ready = 1;
            state.goal_handlers_installed++;
        } else {
            fprintf(stderr, "[Harness] Goal handler unavailable.\n");
        }
    }

    if (handler_ready[2] && !episodic_ready) {
        int episodic_port = kernel_get_port("episodic_memory");
        if (episodic_port >= 0 &&
            event_bus_subscribe(event_bus_module_state(), episodic_port) == 0) {
            episodic_ready = 1;
            state.event_subscriptions++;
        } else {
            state.errors++;
        }
    }

    /* Stock-registration slices 1-4: adopt the 64 necessary
     * modules onto the node bus, separate
     * readiness like the handler tranches. A module whose port
     * or handler is unavailable is reported and simply not
     * adopted; the connected predicate does not depend on
     * adoption. */
    for (unsigned int i = 0;
         i < sizeof(stock_adopt_table) / sizeof(stock_adopt_table[0]);
         ++i) {
        (void)harness_adopt_stock_entry(i);
    }
    harness_join_planning_node();

    harness_populate_knowledge_base();

    for (unsigned int i = 0; i < sizeof(routes) / sizeof(routes[0]); ++i) {
        if (route_ready[i]) continue;
        if (fabric_connect(fabric_state(), routes[i].source, routes[i].target,
                           routes[i].type, 1, 0) >= 0) {
            route_ready[i] = 1;
            state.fabric_links++;
        } else {
            state.errors++;
        }
    }

    assembly_feed_declared();

    state.connected = state.handlers_installed == 4 &&
                      state.sensor_subscriptions ==
                          (int)(sizeof(sensor_links) / sizeof(sensor_links[0])) &&
                      state.event_subscriptions == 1 &&
                      state.fabric_links ==
                          (int)(sizeof(routes) / sizeof(routes[0]));
    return state.connected ? 0 : -1;
}


int harness_restore_sensor_handler(void) {
    /* Slice 3 adopted sensors. A supervised restart must not
     * silently replace the adoption shim with the raw handler:
     * detach, reinstall the stock handler, then re-adopt with
     * the generated descriptor (the cognition precedent). If
     * sensors was never adopted (an isolated harness, or
     * connect-time restore before adoption), restoration keeps
     * its old behavior and does not adopt as a side effect. */
    NodeBusNodeInfo existing;
    int was_adopted =
        node_bus_find("sensors", &existing) == 0 && existing.adopted;
    unsigned int entry = 0;
    int have_entry = 0;
    for (unsigned int i = 0;
         i < sizeof(stock_adopt_table) / sizeof(stock_adopt_table[0]);
         ++i) {
        if (strcmp(stock_adopt_table[i].name, "sensors") == 0) {
            entry = i;
            have_entry = 1;
            break;
        }
    }
    if (was_adopted && (!have_entry ||
                        node_bus_detach("sensors") != 0)) {
        state.connected = 0;
        return -1;
    }
    if (was_adopted && stock_adopt_ready[entry]) {
        stock_adopt_ready[entry] = 0;
        if (state.stock_nodes_adopted > 0) state.stock_nodes_adopted--;
    }
    if (!handler_ready[0] || kernel_get_port("sensors") < 0 ||
        kernel_set_module_handler("sensors", sensors_handle_message) != 0) {
        if (was_adopted) (void)harness_adopt_stock_entry(entry);
        if (handler_ready[3]) {
            handler_ready[3] = 0;
            if (state.handlers_installed > 0) state.handlers_installed--;
        }
        state.connected = 0;
        return -1;
    }
    if (was_adopted && harness_adopt_stock_entry(entry) != 0) {
        state.connected = 0;
        return -1;
    }
    if (!handler_ready[3]) {
        handler_ready[3] = 1;
        state.handlers_installed++;
    }

    /* sensors_init resets its subscription table on a supervised restart.
     * Rebuild every built-in sensor -> working-memory subscription before
     * allowing the periodic timer to continue. */
    memset(sensor_ready, 0, sizeof(sensor_ready));
    state.sensor_subscriptions = 0;
    int wm_port = kernel_get_port("working_memory");
    for (unsigned int i = 0;
         i < sizeof(sensor_links) / sizeof(sensor_links[0]); ++i) {
        int sid = sensor_id_by_name(sensor_links[i].name);
        if (wm_port < 0 || sid < 0 ||
            sensor_subscribe(sid, wm_port, sensor_links[i].threshold) != AGI_OK) {
            state.connected = 0;
            return -1;
        }
        sensor_ready[i] = 1;
        state.sensor_subscriptions++;
    }
    return 0;
}

int harness_restore_cognition_handler(void) {
    if (kernel_get_port("cognition") < 0) {
        cognition_observations_ready = 0;
        sensors_set_cognition_observations_ready(0);
        return -1;
    }
    /* Slice 2 adopted cognition. A supervised restart must not
     * silently replace the adoption shim with the raw handler:
     * detach, reinstall the stock handler, then re-adopt with
     * the same descriptor. If cognition was never adopted (an
     * isolated harness), restoration keeps its old behavior and
     * does not adopt it as a side effect. */
    NodeBusNodeInfo existing;
    int was_adopted =
        node_bus_find("cognition", &existing) == 0 && existing.adopted;
    unsigned int entry = 0;
    int have_entry = 0;
    for (unsigned int i = 0;
         i < sizeof(stock_adopt_table) / sizeof(stock_adopt_table[0]);
         ++i) {
        if (strcmp(stock_adopt_table[i].name, "cognition") == 0) {
            entry = i;
            have_entry = 1;
            break;
        }
    }
    if (was_adopted && (!have_entry ||
                        node_bus_detach("cognition") != 0)) {
        cognition_observations_ready = 0;
        sensors_set_cognition_observations_ready(0);
        return -1;
    }
    if (was_adopted && stock_adopt_ready[entry]) {
        stock_adopt_ready[entry] = 0;
        if (state.stock_nodes_adopted > 0) state.stock_nodes_adopted--;
    }
    if (kernel_set_module_handler("cognition",
                                  cognition_handle_message) != 0) {
        if (was_adopted) (void)harness_adopt_stock_entry(entry);
        cognition_observations_ready = 0;
        sensors_set_cognition_observations_ready(0);
        return -1;
    }
    if (was_adopted && harness_adopt_stock_entry(entry) != 0) {
        cognition_observations_ready = 0;
        sensors_set_cognition_observations_ready(0);
        return -1;
    }
    cognition_observations_ready = 1;
    sensors_set_cognition_observations_ready(1);
    return 0;
}

int harness_cognition_observations_ready(void) {
    return cognition_observations_ready;
}

int harness_start_periodic_sensors(void) {
    const int64_t default_interval_ms = 1000;
    int64_t interval_ms = default_interval_ms;
    const char* configured = getenv("AGI_SENSOR_INTERVAL_MS");
    if (configured && configured[0] != '\0') {
        char* end = NULL;
        errno = 0;
        long long parsed = strtoll(configured, &end, 10);
        if (errno == ERANGE || end == configured || *end != '\0' || parsed <= 0) {
            fprintf(stderr, "[Harness] AGI_SENSOR_INTERVAL_MS must be a positive integer.\n");
            return -1;
        }
        interval_ms = (int64_t)parsed;
    }

    if (!state.connected || !handler_ready[3] ||
        kernel_get_port("sensors") < 0) {
        fprintf(stderr, "[Harness] Refusing to arm sensor timer before handler readiness.\n");
        return -1;
    }
    if (sensor_timer_id > 0) return 0;

    const uint32_t payload = SENSORS_TIMER_MAGIC;
    int port = kernel_get_port("sensors");
    int timer_id = timer_set_periodic(interval_ms, port, &payload, sizeof(payload));
    if (timer_id <= 0) {
        fprintf(stderr, "[Harness] Could not arm periodic sensor timer.\n");
        return -1;
    }
    sensor_timer_id = timer_id;
    fprintf(stderr, "[Harness] Periodic sensors enabled (interval=%lld ms).\n",
            (long long)interval_ms);
    return 0;
}

int harness_start_periodic_agency(void) {
    const int64_t default_interval_ms = 1000;
    int64_t interval_ms = default_interval_ms;
    const char* configured = getenv("AGI_AGENCY_INTERVAL_MS");
    if (configured && configured[0] != '\0') {
        char* end = NULL;
        errno = 0;
        long long parsed = strtoll(configured, &end, 10);
        if (errno == ERANGE || end == configured || *end != '\0' || parsed <= 0) {
            fprintf(stderr, "[Harness] AGI_AGENCY_INTERVAL_MS must be a positive integer.\n");
            return -1;
        }
        interval_ms = (int64_t)parsed;
    }
    if (!cognition_observations_ready || kernel_get_port("cognition") < 0) {
        fprintf(stderr, "[Harness] Refusing to arm agency timer before cognition handler readiness.\n");
        return -1;
    }
    if (agency_timer_id > 0) return 0;
    const uint32_t payload = COGNITION_AGENCY_TIMER_MAGIC;
    int timer_id = timer_set_periodic(interval_ms, kernel_get_port("cognition"),
                                      &payload, sizeof(payload));
    if (timer_id <= 0) {
        fprintf(stderr, "[Harness] Could not arm periodic agency timer.\n");
        return -1;
    }
    agency_timer_id = timer_id;
    fprintf(stderr, "[Harness] Bounded autonomous agency enabled (interval=%lld ms).\n",
            (long long)interval_ms);
    return 0;
}

void harness_stop_periodic_agency(void) {
    if (agency_timer_id > 0) {
        (void)timer_cancel(agency_timer_id);
        agency_timer_id = 0;
    }
}

void harness_stop_periodic_sensors(void) {
    if (sensor_timer_id > 0) {
        (void)timer_cancel(sensor_timer_id);
        sensor_timer_id = 0;
    }
}


int harness_pump_once(void) {
    if (kernel_shutdown_requested()) return -1;
    timer_fire_due();
    kernel_poll_once(0);
    /* Dispatch typed bus frames queued by handlers during the
     * drain (stock TX announcements), then deliver them in the
     * same pump so the exchange is observed, not left pending.
     * Bounded by the pending-queue cap; a blocked frame stays
     * queued for the next pump. */
    (void)node_bus_dispatch_all(NODE_BUS_MAX_PENDING);
    kernel_poll_once(0);
    return kernel_shutdown_requested() ? -1 : 0;
}

int harness_post_stdin_line(const char* line) {
    if (!line || line[0] == '\0' ||
        strlen(line) >= INPUT_BUFFER_SIZE ||
        kernel_get_port("io") < 0) {
        return -1;
    }
    /* The line must be the pending input after dispatch, not a
     * stale earlier line: clear readiness first so a rejected or
     * undelivered message cannot masquerade as this line. */
    io_module_state()->input_ready = 0;
    if (kernel_send(-1, "io", line, strlen(line) + 1, MSG_NOTIFY) != 0) {
        return -1;
    }
    if (harness_pump_once() != 0) return -1;
    const IOState* io = io_module_state();
    if (!io->input_ready || strcmp(io->input, line) != 0) return -1;
    return 0;
}

/* Monotonic per-process utterance sequence (the sensors pattern):
 * incremented on every send attempt, so a failed send still
 * advances it and a retry can never replay an accepted seq. */
static uint32_t text_observation_seq = 0;

int harness_post_text_observation(const char* line) {
    if (!line || line[0] == '\0' ||
        strlen(line) >= TEXT_OBSERVATION_TEXT_MAX ||
        !cognition_observations_ready ||
        kernel_get_port("io") < 0 || kernel_get_port("cognition") < 0 ||
        !fabric_is_connected(fabric_state(), "io", "cognition",
                             MSG_OBSERVATION)) {
        return -1;
    }
    TextObservation obs;
    memset(&obs, 0, sizeof(obs));
    obs.magic = OBSERVATION_MAGIC;
    obs.seq = ++text_observation_seq;
    if (obs.seq == 0) obs.seq = ++text_observation_seq; /* wrap: skip 0 */
    obs.measured_ms = clock_now_ms();
    if (obs.measured_ms <= 0) return -1;
    memcpy(obs.source, "io", sizeof("io"));
    obs.modality = OBS_TEXT;
    obs.text_len = (uint16_t)strlen(line);
    memcpy(obs.text, line, obs.text_len + 1);
    long accepted_before = cognition_text_observations_accepted();
    if (kernel_send(kernel_get_port("io"), "cognition", &obs,
                    sizeof(obs), MSG_OBSERVATION) != 0) {
        (void)harness_assembly_record_exchange("io", "cognition", 0);
        return -1;
    }
    if (harness_pump_once() != 0) {
        (void)harness_assembly_record_exchange("io", "cognition", 0);
        return -1;
    }
    /* Exactly-once, verified at the receiver: the accepted counter
     * moved by one. Zero means the handler rejected it (the caller
     * falls back to direct perception, loudly); more than one
     * cannot happen for a single send and is also a failure. */
    int delivered =
        cognition_text_observations_accepted() == accepted_before + 1;
    /* Observed exchange outcome feeds assembly: success is the
     * second independent class that can stabilize io-cognition;
     * failure weakens the provisional bond. */
    (void)harness_assembly_record_exchange("io", "cognition", delivered);
    return delivered ? 0 : -1;
}

/* 1 = readable, 0 = timed out / interrupted, -1 = invalid or failed. */
static int harness_input_ready(int input_fd, long timeout_ms) {
#ifdef _WIN32
    HANDLE handle = (HANDLE)_get_osfhandle(input_fd);
    if (handle == INVALID_HANDLE_VALUE) return -1;
    DWORD wait_ms = timeout_ms < 0 ? INFINITE : (DWORD)timeout_ms;
    DWORD result = WaitForSingleObject(handle, wait_ms);
    if (result == WAIT_OBJECT_0) return 1;
    if (result == WAIT_TIMEOUT) return 0;
    return -1;
#else
    struct pollfd pfd;
    pfd.fd = input_fd;
    pfd.events = POLLIN;
    pfd.revents = 0;
    int timeout = timeout_ms < 0 ? -1
                  : timeout_ms > 2147483647L ? 2147483647
                  : (int)timeout_ms;
    int result = poll(&pfd, 1, timeout);
    if (result > 0) {
        if (pfd.revents & POLLNVAL) return -1;
        return (pfd.revents & (POLLIN | POLLHUP | POLLERR)) ? 1 : 0;
    }
    if (result == 0) return 0;
    return errno == EINTR ? 0 : -1;
#endif
}

int harness_wait_for_input(int input_fd, long max_wait_ms) {
    if (input_fd < 0) return -1;
    const int64_t deadline_ms =
        max_wait_ms >= 0 ? clock_now_ms() + (int64_t)max_wait_ms : -1;

    for (;;) {
        if (kernel_shutdown_requested()) return 0;
        if (harness_pump_once() != 0) return 0;

        int ready = harness_input_ready(input_fd, 0);
        if (ready != 0) return ready;

        long wait_ms = timer_next_deadline_ms();
        if (deadline_ms >= 0) {
            int64_t remaining = deadline_ms - clock_now_ms();
            if (remaining <= 0) return 0;
            long remaining_ms = remaining > 2147483647LL
                                    ? 2147483647L
                                    : (long)remaining;
            if (wait_ms < 0 || remaining_ms < wait_ms) {
                wait_ms = remaining_ms;
            }
        }
        ready = harness_input_ready(input_fd, wait_ms);
        if (ready > 0) return 1;
        if (ready < 0) return -1;
        /* Timed out or interrupted: loop to fire due timers, observe
         * shutdown, and re-check the caller's deadline. */
    }
}

const HarnessState* harness_state(void) {
    return &state;
}
