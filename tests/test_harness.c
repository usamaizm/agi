#include "harness.h"
#include "node_bus.h"

#include "cognition.h"
#include "goal.h"
#include "episodic_memory.h"
#include "fabric.h"
#include "timer.h"
#include "event_bus.h"
#include "kernel.h"
#include "router.h"
#include "scheduler.h"
#include "reactor.h"
#include "accumulators.h"
#include "device_probe.h"
#include "embodiment_interface.h"
#include "environment_interface.h"
#include "tool_use.h"
#include "homeostasis_regulation.h"
#include "watchdog_monitor.h"
#include "modules.h"
#include "x_macros_module.h"
#include "tests.h"
#include "knowledge.h"
#include "knowledge_graph.h"
#include "learning.h"
#include "learn.h"
#include "sensors.h"
#include "working_memory.h"
#include "vision.h"
#include "hearing.h"
#include "speech.h"
#include "motor.h"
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
#include "clock.h"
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

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

static float harness_probe_value = 0.0f;

static float harness_probe_read(void* ctx) {
    (void)ctx;
    return harness_probe_value;
}

int main(void) {
    assert(kernel_init() == 0);

    KernelModule sensors_mod = {0};
    sensors_mod.run_autonomous = sensors_run;
    assert(kernel_register_module("sensors", &sensors_mod) >= 0);
    kernel_set_module_state("sensors", sensors_module_state());

    KernelModule wm_mod = {0};
    assert(kernel_register_module("working_memory", &wm_mod) >= 0);
    kernel_set_module_state("working_memory", working_memory_module_state());

    KernelModule bus_mod = {0};
    assert(kernel_register_module("event_bus", &bus_mod) >= 0);
    kernel_set_module_state("event_bus", event_bus_module_state());

    KernelModule episodic_mod = {0};
    assert(kernel_register_module("episodic_memory", &episodic_mod) >= 0);
    kernel_set_module_state("episodic_memory", episodic_memory_module_state());

    KernelModule cognition_mod = {0};
    cognition_mod.run_autonomous = cognition_run;
    assert(kernel_register_module("cognition", &cognition_mod) >= 0);
    kernel_set_module_state("cognition", cognition_module_state());

    KernelModule goal_mod = {0};
    assert(kernel_register_module("goal", &goal_mod) >= 0);
    goal_init(goal_module_state());

    /* Dummy-handler tranche 1 periphery modules. */
    const char* periphery[] = {"vision", "hearing", "speech",
                               "motor", "spatial", "io"};
    for (unsigned int i = 0; i < sizeof(periphery) / sizeof(periphery[0]); i++) {
        KernelModule periphery_mod = {0};
        assert(kernel_register_module(periphery[i], &periphery_mod) >= 0);
    }
    vision_init(vision_module_state());
    hearing_init(hearing_module_state());
    speech_init(speech_module_state());
    motor_init(motor_module_state());
    spatial_init(spatial_module_state());
    io_init(io_module_state());

    /* Dummy-handler tranche 2 memory-cluster modules. */
    const char* memory_cluster[] = {"memory", "recall", "consolidation",
                                    "semantic_memory", "snapshot",
                                    "snapshots"};
    for (unsigned int i = 0;
         i < sizeof(memory_cluster) / sizeof(memory_cluster[0]); i++) {
        KernelModule memory_mod = {0};
        assert(kernel_register_module(memory_cluster[i], &memory_mod) >= 0);
    }
    memory_init(memory_module_state());
    recall_init(recall_module_state());
    consolidation_init(consolidation_module_state());
    semantic_memory_init(semantic_memory_module_state());
    snapshot_init(snapshot_module_state());
    snapshots_init(snapshots_module_state());

    /* Dummy-handler tranche 3 affect-cluster modules. */
    const char* affect_cluster[] = {"emotion", "feelings", "gut",
                                    "heart", "intuition", "soul"};
    for (unsigned int i = 0;
         i < sizeof(affect_cluster) / sizeof(affect_cluster[0]); i++) {
        KernelModule affect_mod = {0};
        assert(kernel_register_module(affect_cluster[i], &affect_mod) >= 0);
    }
    emotion_init(emotion_module_state());
    feelings_init(feelings_module_state());
    gut_init(gut_module_state());
    heart_init(heart_module_state());
    intuition_init(intuition_module_state());
    soul_init(soul_module_state());

    /* Dummy-handler tranche 4 values-cluster modules. */
    const char* values_cluster[] = {"morals", "ethics", "faith",
                                    "safety", "restrictions",
                                    "danger"};
    for (unsigned int i = 0;
         i < sizeof(values_cluster) / sizeof(values_cluster[0]); i++) {
        KernelModule values_mod = {0};
        assert(kernel_register_module(values_cluster[i],
                                      &values_mod) >= 0);
    }
    morals_init(morals_module_state());
    ethics_init(ethics_module_state());
    faith_init(faith_module_state());
    safety_init(safety_module_state());
    restrictions_init(restrictions_module_state());
    danger_init(danger_module_state());

    /* Dummy-handler tranche 5 mind-cluster modules. */
    const char* mind_cluster[] = {"awareness", "attention",
                                  "reasoning", "consciousness",
                                  "self_awareness", "brain"};
    for (unsigned int i = 0;
         i < sizeof(mind_cluster) / sizeof(mind_cluster[0]); i++) {
        KernelModule mind_mod = {0};
        assert(kernel_register_module(mind_cluster[i],
                                      &mind_mod) >= 0);
    }
    awareness_init(awareness_module_state());
    attention_init(attention_module_state());
    reasoning_init(reasoning_module_state());
    consciousness_init(consciousness_module_state());
    self_awareness_init(self_awareness_module_state());
    brain_init(brain_module_state());
    /* Dummy-handler tranche 6 body-cluster modules. */
    const char* body_cluster[] = {"sense", "walk", "walking",
                                  "stand", "running", "vitals"};
    for (unsigned int i = 0;
         i < sizeof(body_cluster) / sizeof(body_cluster[0]); i++) {
        KernelModule body_mod = {0};
        assert(kernel_register_module(body_cluster[i], &body_mod) >= 0);
    }
    sense_init(sense_module_state());
    walk_init(walk_module_state());
    walking_init(walking_module_state());
    stand_init(stand_module_state());
    running_init(running_module_state());
    vitals_init(vitals_module_state());
    /* Dummy-handler tranche 7 language-cluster modules. */
    const char* language_cluster[] = {"language", "vocabulary",
                                      "localization", "translate",
                                      "messaging", "messenger"};
    for (unsigned int i = 0;
         i < sizeof(language_cluster) / sizeof(language_cluster[0]);
         i++) {
        KernelModule language_mod = {0};
        assert(kernel_register_module(language_cluster[i],
                                      &language_mod) >= 0);
    }
    /* language_init loads the semantic web; the handler needs only
     * tokenizer state, which is zero-initialized. */
    vocabulary_init(vocabulary_module_state());
    localization_init(localization_module_state());
    translate_init(translate_module_state());
    messaging_init(messaging_module_state());
    messenger_init(messenger_module_state());
    /* Dummy-handler tranche 8 observability-cluster modules. */
    const char* observability_cluster[] = {"telemetry", "health",
                                           "health_check",
                                           "health_checks",
                                           "metric", "metrics"};
    for (unsigned int i = 0;
         i < sizeof(observability_cluster) /
                 sizeof(observability_cluster[0]);
         i++) {
        KernelModule observability_mod = {0};
        assert(kernel_register_module(observability_cluster[i],
                                      &observability_mod) >= 0);
    }
    telemetry_init(telemetry_module_state());
    health_init(health_module_state());
    health_check_init(health_check_module_state());
    health_checks_init(health_checks_module_state());
    metric_init(metric_module_state());
    metrics_init(metrics_module_state());
    /* Dummy-handler tranche 9 identity-cluster modules. */
    const char* identity_cluster[] = {"id", "ids",
                                      "identification",
                                      "identifications",
                                      "name", "names"};
    for (unsigned int i = 0;
         i < sizeof(identity_cluster) /
                 sizeof(identity_cluster[0]);
         i++) {
        KernelModule identity_mod = {0};
        assert(kernel_register_module(identity_cluster[i],
                                      &identity_mod) >= 0);
    }
    id_init(id_module_state());
    ids_init(ids_module_state());
    identification_init(identification_module_state());
    identifications_init(identifications_module_state());
    name_init(name_module_state());
    names_init(names_module_state());
    /* Dummy-handler tranche 10 diagnostics-cluster modules. */
    const char* diagnostics_cluster[] = {"log", "logging", "logs",
                                         "audit", "warnings",
                                         "complaints"};
    for (unsigned int i = 0;
         i < sizeof(diagnostics_cluster) /
                 sizeof(diagnostics_cluster[0]);
         i++) {
        KernelModule diagnostics_mod = {0};
        assert(kernel_register_module(diagnostics_cluster[i],
                                      &diagnostics_mod) >= 0);
    }
    log_init(log_module_state());
    logging_init(logging_module_state());
    logs_init(logs_module_state());
    audit_init(audit_module_state());
    warnings_init(warnings_module_state());
    complaints_init(complaints_module_state());
    /* Dummy-handler tranche 11 ipc-cluster modules. */
    const char* ipc_cluster[] = {"ipc", "ports", "pipe",
                                 "pipes", "pipeline", "pipelines"};
    for (unsigned int i = 0;
         i < sizeof(ipc_cluster) / sizeof(ipc_cluster[0]); i++) {
        KernelModule ipc_mod = {0};
        assert(kernel_register_module(ipc_cluster[i], &ipc_mod) >= 0);
    }
    ipc_init(ipc_module_state());
    ports_init(ports_module_state());
    pipes_init(pipes_module_state());
    pipes_connection_init(pipes_connection_state());
    pipeline_init(pipeline_module_state());
    pipelines_init(pipelines_module_state());
    /* Dummy-handler tranche 12 time-cluster modules. */
    const char* time_cluster[] = {"time", "calendar", "date",
                                  "history", "clock", "timer"};
    for (unsigned int i = 0;
         i < sizeof(time_cluster) / sizeof(time_cluster[0]); i++) {
        KernelModule time_mod = {0};
        assert(kernel_register_module(time_cluster[i], &time_mod) >= 0);
    }
    time_module_init(time_module_module_state());
    calendar_init(calendar_module_state());
    date_init(date_module_state());
    history_init(history_module_state());
    clock_init(clock_module_state());
    /* Dummy-handler tranche 13 network-cluster modules. */
    const char* network_cluster[] = {"network", "networks", "internet",
                                     "ip", "ipv4", "ipv6"};
    for (unsigned int i = 0;
         i < sizeof(network_cluster) / sizeof(network_cluster[0]); i++) {
        KernelModule network_mod = {0};
        assert(kernel_register_module(network_cluster[i], &network_mod) >= 0);
    }
    network_init(network_module_state());
    networks_init(networks_module_state());
    internet_init(internet_module_state());
    ip_init(ip_module_state());
    ipv4_init(ipv4_module_state());
    ipv6_init(ipv6_module_state());
    /* Dummy-handler tranche 14 transport-cluster modules. */
    const char* transport_cluster[] = {"http", "https", "tcp",
                                       "socket", "sockets", "server"};
    for (unsigned int i = 0;
         i < sizeof(transport_cluster) / sizeof(transport_cluster[0]); i++) {
        KernelModule transport_mod = {0};
        assert(kernel_register_module(transport_cluster[i],
                                      &transport_mod) >= 0);
    }
    http_init(http_module_state());
    https_init(https_module_state());
    tcp_init(tcp_module_state());
    socket_init(socket_module_state());
    sockets_init(sockets_module_state());
    server_init(server_module_state());
    /* Dummy-handler tranche 15 alerting-cluster modules. */
    const char* alerting_cluster[] = {"alert", "alertness", "warning",
                                      "error", "errors", "restriction"};
    for (unsigned int i = 0;
         i < sizeof(alerting_cluster) / sizeof(alerting_cluster[0]); i++) {
        KernelModule alerting_mod = {0};
        assert(kernel_register_module(alerting_cluster[i],
                                      &alerting_mod) >= 0);
    }
    alert_init(alert_module_state());
    alertness_init(alertness_module_state());
    warning_init(warning_module_state());
    error_init(error_module_state());
    errors_init(errors_module_state());
    restriction_init(restriction_module_state());
    /* Dummy-handler tranche 16 numeric-cluster modules. */
    const char* numeric_cluster[] = {"counter", "clamp", "int",
                                     "integer", "number", "numbers"};
    for (unsigned int i = 0;
         i < sizeof(numeric_cluster) / sizeof(numeric_cluster[0]); i++) {
        KernelModule numeric_mod = {0};
        assert(kernel_register_module(numeric_cluster[i],
                                      &numeric_mod) >= 0);
    }
    counter_init(counter_module_state());
    clamp_init(clamp_module_state());
    int_init(int_module_state());
    integer_init(integer_module_state());
    number_init(number_module_state());
    numbers_init(numbers_module_state());
    /* Dummy-handler tranche 17 files-cluster modules. */
    const char* files_cluster[] = {"read", "write", "notes",
                                   "backup", "encrypt", "decrypt"};
    for (unsigned int i = 0;
         i < sizeof(files_cluster) / sizeof(files_cluster[0]); i++) {
        KernelModule files_mod = {0};
        assert(kernel_register_module(files_cluster[i],
                                      &files_mod) >= 0);
    }
    read_init(read_module_state());
    write_init(write_module_state());
    notes_init(notes_module_state());
    backup_init(backup_module_state());
    encrypt_init(encrypt_module_state());
    decrypt_init(decrypt_module_state());
    /* Dummy-handler tranche 18 source-cluster modules. */
    const char* source_cluster[] = {"source_file", "source_files",
                                    "header_file", "header_files",
                                    "include", "includes"};
    for (unsigned int i = 0;
         i < sizeof(source_cluster) / sizeof(source_cluster[0]); i++) {
        KernelModule source_mod = {0};
        assert(kernel_register_module(source_cluster[i],
                                      &source_mod) >= 0);
    }
    source_file_init(source_file_module_state());
    source_files_init(source_files_module_state());
    header_file_init(header_file_module_state());
    header_files_init(header_files_module_state());
    include_init(include_module_state());
    includes_init(includes_module_state());
    /* Dummy-handler tranche 19 translation-cluster modules. */
    const char* translation_cluster[] = {"macro_definition",
                                         "macro_definitions",
                                         "translation_unit",
                                         "translation_units",
                                         "namespace", "namespaces"};
    for (unsigned int i = 0;
         i < sizeof(translation_cluster) /
                 sizeof(translation_cluster[0]);
         i++) {
        KernelModule translation_mod = {0};
        assert(kernel_register_module(translation_cluster[i],
                                      &translation_mod) >= 0);
    }
    macro_definition_init(macro_definition_module_state());
    macro_definitions_init(macro_definitions_module_state());
    translation_unit_init(translation_unit_module_state());
    translation_units_init(translation_units_module_state());
    namespace_init(namespace_module_state());
    namespaces_init(namespaces_module_state());
    /* Dummy-handler tranche 20 function-cluster modules. */
    const char* function_cluster[] = {"function", "functions",
                                      "parameter", "parameters",
                                      "return_value",
                                      "return_values"};
    for (unsigned int i = 0;
         i < sizeof(function_cluster) /
                 sizeof(function_cluster[0]);
         i++) {
        KernelModule function_mod = {0};
        assert(kernel_register_module(function_cluster[i],
                                      &function_mod) >= 0);
    }
    function_init(function_module_state());
    functions_init(functions_module_state());
    parameter_init(parameter_module_state());
    parameters_init(parameters_module_state());
    return_value_init(return_value_module_state());
    return_values_init(return_values_module_state());
    /* Dummy-handler tranche 21 variable-cluster modules. */
    const char* variable_cluster[] = {"variable", "variables",
                                      "object", "objects",
                                      "struct", "structs"};
    for (unsigned int i = 0;
         i < sizeof(variable_cluster) /
                 sizeof(variable_cluster[0]);
         i++) {
        KernelModule variable_mod = {0};
        assert(kernel_register_module(variable_cluster[i],
                                      &variable_mod) >= 0);
    }
    variable_init(variable_module_state());
    variables_init(variables_module_state());
    object_init(object_module_state());
    objects_init(objects_module_state());
    struct_init(struct_module_state());
    structs_init(structs_module_state());
    /* Dummy-handler tranche 22 type-cluster modules. */
    const char* type_cluster[] = {"symbol", "symbols",
                                  "type", "types",
                                  "field", "fields"};
    for (unsigned int i = 0;
         i < sizeof(type_cluster) /
                 sizeof(type_cluster[0]);
         i++) {
        KernelModule type_mod = {0};
        assert(kernel_register_module(type_cluster[i],
                                      &type_mod) >= 0);
    }
    symbol_init(symbol_module_state());
    symbols_init(symbols_module_state());
    type_init(type_module_state());
    types_init(types_module_state());
    field_init(field_module_state());
    fields_init(fields_module_state());
    /* Dummy-handler tranche 23 contract-cluster modules. */
    const char* contract_cluster[] = {"dependency", "dependencies",
                                      "invariant", "invariants",
                                      "contract", "contracts"};
    for (unsigned int i = 0;
         i < sizeof(contract_cluster) /
                 sizeof(contract_cluster[0]);
         i++) {
        KernelModule contract_mod = {0};
        assert(kernel_register_module(contract_cluster[i],
                                      &contract_mod) >= 0);
    }
    dependency_init(dependency_module_state());
    dependencies_init(dependencies_module_state());
    invariant_init(invariant_module_state());
    invariants_init(invariants_module_state());
    contract_init(contract_module_state());
    contracts_init(contracts_module_state());
    /* Dummy-handler tranche 24 change-cluster modules. */
    const char* change_cluster[] = {"patch", "patches",
                                    "review", "reviews",
                                    "track", "tracking"};
    for (unsigned int i = 0;
         i < sizeof(change_cluster) /
                 sizeof(change_cluster[0]);
         i++) {
        KernelModule change_mod = {0};
        assert(kernel_register_module(change_cluster[i],
                                      &change_mod) >= 0);
    }
    patch_init(patch_module_state());
    patches_init(patches_module_state());
    review_init(review_module_state());
    reviews_init(reviews_module_state());
    track_init(track_module_state());
    tracking_init(tracking_module_state());
    /* Dummy-handler tranche 25 build-cluster modules. */
    const char* build_cluster[] = {"macro", "macros",
                                   "compile", "compiler",
                                   "compiling", "dispatch"};
    for (unsigned int i = 0;
         i < sizeof(build_cluster) /
                 sizeof(build_cluster[0]);
         i++) {
        KernelModule build_mod = {0};
        assert(kernel_register_module(build_cluster[i],
                                      &build_mod) >= 0);
    }
    macro_init(macro_module_state());
    macros_init(macros_module_state());
    compile_init(compile_module_state());
    compiler_init(compiler_module_state());
    compiling_init(compiling_module_state());
    dispatch_init(dispatch_module_state());
    /* Dummy-handler tranche 26 lexical-cluster modules. */
    const char* lexical_cluster[] = {"token", "tokens",
                                     "scan", "scanning",
                                     "enum", "switch"};
    for (unsigned int i = 0;
         i < sizeof(lexical_cluster) /
                 sizeof(lexical_cluster[0]);
         i++) {
        KernelModule lexical_mod = {0};
        assert(kernel_register_module(lexical_cluster[i],
                                      &lexical_mod) >= 0);
    }
    token_init(token_module_state());
    tokens_init(tokens_module_state());
    scan_init(scan_module_state());
    scanning_init(scanning_module_state());
    enum_init(enum_module_state());
    switch_init(switch_module_state());
    /* Dummy-handler tranche 27 layout-cluster modules. */
    const char* layout_cluster[] = {"branch", "noreturn",
                                    "alignment", "pack",
                                    "offset", "scope"};
    for (unsigned int i = 0;
         i < sizeof(layout_cluster) /
                 sizeof(layout_cluster[0]);
         i++) {
        KernelModule layout_mod = {0};
        assert(kernel_register_module(layout_cluster[i],
                                      &layout_mod) >= 0);
    }
    branch_init(branch_module_state());
    noreturn_init(noreturn_module_state());
    alignment_init(alignment_module_state());
    pack_init(pack_module_state());
    offset_init(offset_module_state());
    scope_init(scope_module_state());
    /* Dummy-handler tranche 28 representation-cluster modules. */
    const char* representation_cluster[] = {"value", "values",
                                            "bitfield",
                                            "complex_numbers",
                                            "flex_array",
                                            "void_pointer"};
    for (unsigned int i = 0;
         i < sizeof(representation_cluster) /
                 sizeof(representation_cluster[0]);
         i++) {
        KernelModule representation_mod = {0};
        assert(kernel_register_module(representation_cluster[i],
                                      &representation_mod) >= 0);
    }
    value_init(value_module_state());
    values_init(values_module_state());
    bitfield_init(bitfield_module_state());
    complex_numbers_init(complex_numbers_module_state());
    flex_array_init(flex_array_module_state());
    void_pointer_init(void_pointer_module_state());
    /* Dummy-handler tranche 29 attribute-cluster modules. */
    const char* attribute_cluster[] = {"unused", "must_check",
                                       "format", "weak",
                                       "path_hint", "case_range"};
    for (unsigned int i = 0;
         i < sizeof(attribute_cluster) /
                 sizeof(attribute_cluster[0]);
         i++) {
        KernelModule attribute_mod = {0};
        assert(kernel_register_module(attribute_cluster[i],
                                      &attribute_mod) >= 0);
    }
    unused_init(unused_module_state());
    must_check_init(must_check_module_state());
    format_init(format_module_state());
    weak_init(weak_module_state());
    path_hint_init(path_hint_module_state());
    case_range_init(case_range_module_state());
    /* Dummy-handler tranche 30 registry-cluster modules. */
    const char* registry_cluster[] = {"module_manifest",
                                      "feature_flag",
                                      "feature_flags", "registry",
                                      "capabilities", "config"};
    for (unsigned int i = 0;
         i < sizeof(registry_cluster) /
                 sizeof(registry_cluster[0]);
         i++) {
        KernelModule registry_mod = {0};
        assert(kernel_register_module(registry_cluster[i],
                                      &registry_mod) >= 0);
    }
    module_manifest_init(module_manifest_module_state());
    feature_flag_init(feature_flag_module_state());
    feature_flags_init(feature_flags_module_state());
    registry_init(registry_module_state());
    capabilities_init(capabilities_module_state());
    config_init(config_module_state());
    /* Dummy-handler tranche 31 action-cluster modules. */
    const char* action_cluster[] = {"create", "make", "cleanup",
                                    "organize", "run", "construct"};
    for (unsigned int i = 0;
         i < sizeof(action_cluster) /
                 sizeof(action_cluster[0]);
         i++) {
        KernelModule action_mod = {0};
        assert(kernel_register_module(action_cluster[i],
                                      &action_mod) >= 0);
    }
    create_init(create_module_state());
    make_init(make_module_state());
    cleanup_init(cleanup_module_state());
    organize_init(organize_module_state());
    run_init(run_module_state());
    construct_init(construct_module_state());
    /* Dummy-handler tranche 32 channel-cluster modules. */
    const char* channel_cluster[] = {"send", "receive", "stream",
                                     "i2p", "p2p", "api"};
    for (unsigned int i = 0;
         i < sizeof(channel_cluster) /
                 sizeof(channel_cluster[0]);
         i++) {
        KernelModule channel_mod = {0};
        assert(kernel_register_module(channel_cluster[i],
                                      &channel_mod) >= 0);
    }
    send_init(send_module_state());
    receive_init(receive_module_state());
    stream_init(stream_module_state());
    i2p_init(i2p_module_state());
    p2p_init(p2p_module_state());
    api_init(api_module_state());
    /* Dummy-handler tranche 33 primitive-cluster modules. */
    const char* primitive_cluster[] = {"memset", "consts", "link",
                                       "links", "compound",
                                       "compounds"};
    for (unsigned int i = 0;
         i < sizeof(primitive_cluster) /
                 sizeof(primitive_cluster[0]);
         i++) {
        KernelModule primitive_mod = {0};
        assert(kernel_register_module(primitive_cluster[i],
                                      &primitive_mod) >= 0);
    }
    memset_init(memset_module_state());
    consts_init(consts_module_state());
    link_init_module(link_module_state());
    links_init(links_module_state());
    compound_init(compound_module_state());
    compounds_init(compounds_module_state());
    /* Dummy-handler tranche 34 xmacro-cluster modules. */
    const char* xmacro_cluster[] = {"x", "x_y", "x_y_z",
                                    "x_y_z_t", "x_macro",
                                    "token_paste"};
    for (unsigned int i = 0;
         i < sizeof(xmacro_cluster) /
                 sizeof(xmacro_cluster[0]);
         i++) {
        KernelModule xmacro_mod = {0};
        assert(kernel_register_module(xmacro_cluster[i],
                                      &xmacro_mod) >= 0);
    }
    x_init(x_module_state());
    x_y_init(x_y_module_state());
    x_y_z_init(x_y_z_module_state());
    x_y_z_t_init(x_y_z_t_module_state());
    x_macro_init(x_macro_module_state());
    token_paste_init(token_paste_module_state());
    /* Dummy-handler tranche 35 structure-cluster modules. */
    const char* structure_cluster[] = {"container", "containers",
                                       "constructor", "spine",
                                       "jump", "restrict"};
    for (unsigned int i = 0;
         i < sizeof(structure_cluster) /
                 sizeof(structure_cluster[0]);
         i++) {
        KernelModule structure_mod = {0};
        assert(kernel_register_module(structure_cluster[i],
                                      &structure_mod) >= 0);
    }
    container_init(container_module_state());
    containers_init(containers_module_state());
    constructor_init(constructor_module_state());
    spine_init(spine_module_state());
    jump_init(jump_module_state());
    restrict_init(restrict_module_state());
    /* Dummy-handler tranche 36 growth-cluster modules. */
    const char* growth_cluster[] = {"aspirations", "creativity",
                                    "improve", "reproduction",
                                    "self_preservation",
                                    "resource_budget"};
    for (unsigned int i = 0;
         i < sizeof(growth_cluster) /
                 sizeof(growth_cluster[0]);
         i++) {
        KernelModule growth_mod = {0};
        assert(kernel_register_module(growth_cluster[i],
                                      &growth_mod) >= 0);
    }
    aspirations_init(aspirations_module_state());
    creativity_init(creativity_module_state());
    improve_init(improve_module_state());
    reproduction_init(reproduction_module_state());
    self_preservation_init(self_preservation_module_state());
    resource_budget_init(resource_budget_module_state());
    /* Dummy-handler tranche 37 model-cluster modules. */
    const char* model_cluster[] = {"self", "logic", "neural",
                                   "world_model", "evaluator",
                                   "propagation"};
    for (unsigned int i = 0;
         i < sizeof(model_cluster) /
                 sizeof(model_cluster[0]);
         i++) {
        KernelModule model_mod = {0};
        assert(kernel_register_module(model_cluster[i],
                                      &model_mod) >= 0);
    }
    self_init(self_module_state());
    logic_init(logic_module_state());
    neural_init(neural_module_state());
    world_model_init(world_model_module_state());
    evaluator_init(evaluator_module_state());
    propagation_init(propagation_module_state());
    /* Dummy-handler tranche 38 metacode-cluster modules. */
    const char* metacode_cluster[] = {"metaprogramming",
                                      "programming", "evolve",
                                      "adapt", "test", "void"};
    for (unsigned int i = 0;
         i < sizeof(metacode_cluster) /
                 sizeof(metacode_cluster[0]);
         i++) {
        KernelModule metacode_mod = {0};
        assert(kernel_register_module(metacode_cluster[i],
                                      &metacode_mod) >= 0);
    }
    metapgm_init(metapgm_module_state());
    programming_init(programming_module_state());
    evolve_init(evolve_module_state());
    adapt_init(adapt_module_state());
    test_init(test_module_state());
    void_init(void_module_state());
    /* Dummy-handler tranche 39 substrate-cluster modules. */
    const char* substrate_cluster[] = {"neuron", "synapse",
                                       "nervous_system", "drive",
                                       "theory_of_mind",
                                       "counter_factual"};
    for (unsigned int i = 0;
         i < sizeof(substrate_cluster) /
                 sizeof(substrate_cluster[0]);
         i++) {
        KernelModule substrate_mod = {0};
        assert(kernel_register_module(substrate_cluster[i],
                                      &substrate_mod) >= 0);
    }
    neuron_init(neuron_module_state());
    synapse_init(synapse_module_state());
    nervous_system_init(nervous_system_module_state());
    drive_init(drive_module_state());
    theory_of_mind_init(theory_of_mind_module_state());
    counter_factual_init(counter_factual_module_state());
    /* Regulation modules: homeostasis_regulation/watchdog_monitor. */
    const char* regulation_cluster[] = {"homeostasis_regulation",
                                        "watchdog_monitor"};
    for (unsigned int i = 0;
         i < sizeof(regulation_cluster) /
                 sizeof(regulation_cluster[0]);
         i++) {
        KernelModule regulation_mod = {0};
        assert(kernel_register_module(regulation_cluster[i],
                                      &regulation_mod) >= 0);
    }
    homeostasis_regulation_init(homeostasis_regulation_module_state());
    watchdog_monitor_init(watchdog_monitor_module_state());
    /* Dummy-handler tranche 40 interface-cluster modules. */
    const char* interface_cluster[] = {"cli", "command",
                                       "shell", "terminal",
                                       "tui", "autonomous"};
    for (unsigned int i = 0;
         i < sizeof(interface_cluster) /
                 sizeof(interface_cluster[0]);
         i++) {
        KernelModule interface_mod = {0};
        assert(kernel_register_module(interface_cluster[i],
                                      &interface_mod) >= 0);
    }
    cli_init(cli_module_state());
    command_init(command_module_state());
    shell_init(shell_module_state());
    terminal_init(terminal_module_state());
    tui_init(tui_module_state());
    autonomous_init(autonomous_module_state());
    /* Dummy-handler tranche 41 evolution-cluster modules. */
    const char* evolution_cluster[] = {"ai", "confusion",
                                       "mutation", "mutations",
                                       "spawn",
                                       "self_improvement_proposal"};
    for (unsigned int i = 0;
         i < sizeof(evolution_cluster) /
                 sizeof(evolution_cluster[0]);
         i++) {
        KernelModule evolution_mod = {0};
        assert(kernel_register_module(evolution_cluster[i],
                                      &evolution_mod) >= 0);
    }
    /* Dummy-handler tranche 42 integrity-cluster modules. */
    const char* integrity_cluster[] = {"code_generation",
                                       "migration",
                                       "experiments",
                                       "identity",
                                       "metacognition",
                                       "calibration"};
    for (unsigned int i = 0;
         i < sizeof(integrity_cluster) /
                 sizeof(integrity_cluster[0]);
         i++) {
        KernelModule integrity_mod = {0};
        assert(kernel_register_module(integrity_cluster[i],
                                      &integrity_mod) >= 0);
    }
    /* Dummy-handler tranche 43 kernel-cluster modules
     * (ports 258-264 in registration order). */
    const char* kernel_cluster[] = {"scheduler", "router",
                                    "reactor",
                                    "accumulators",
                                    "modules", "x_macros",
                                    "tests"};
    int kernel_first_port = -1;
    for (unsigned int i = 0;
         i < sizeof(kernel_cluster) /
                 sizeof(kernel_cluster[0]);
         i++) {
        KernelModule kernel_mod = {0};
        int kernel_port = kernel_register_module(
            kernel_cluster[i], &kernel_mod);
        assert(kernel_port >= 0);
        if (kernel_first_port < 0) kernel_first_port = kernel_port;
        assert(kernel_port == kernel_first_port + (int)i);
    }
    /* Dummy-handler tranche 44 knowledge-cluster modules
     * (ports 265-268 in registration order; the final dummy
     * set, 281/281 handlers). */
    const char* knowledge_cluster[] = {"knowledge",
                                       "knowledge_graph",
                                       "learning", "learn"};
    int knowledge_first_port = -1;
    for (unsigned int i = 0;
         i < sizeof(knowledge_cluster) /
                 sizeof(knowledge_cluster[0]);
         i++) {
        KernelModule knowledge_mod = {0};
        int knowledge_port = kernel_register_module(
            knowledge_cluster[i], &knowledge_mod);
        assert(knowledge_port >= 0);
        if (knowledge_first_port < 0)
            knowledge_first_port = knowledge_port;
        assert(knowledge_port == knowledge_first_port + (int)i);
    }
    assert(knowledge_first_port == kernel_first_port + 7);
    /* Resource cluster modules (ports after knowledge). */
    const char* resource_cluster[] = {"resource_governor",
                                      "checked_allocation"};
    for (unsigned int i = 0;
         i < sizeof(resource_cluster) /
                 sizeof(resource_cluster[0]);
         i++) {
        KernelModule resource_mod = {0};
        assert(kernel_register_module(resource_cluster[i],
                                      &resource_mod) >= 0);
    }
    resource_governor_init(resource_governor_module_state());
    checked_allocation_init(checked_allocation_module_state());
    /* Active-learning cluster modules (ports 269-270 in
     * registration order). */
    const char* active_learning_cluster[] = {"active_learning",
                                             "experiment_runner"};
    int active_learning_first_port = -1;
    for (unsigned int i = 0;
         i < sizeof(active_learning_cluster) /
                 sizeof(active_learning_cluster[0]);
         i++) {
        KernelModule active_learning_mod = {0};
        int active_learning_port = kernel_register_module(
            active_learning_cluster[i], &active_learning_mod);
        assert(active_learning_port >= 0);
        if (active_learning_first_port < 0)
            active_learning_first_port = active_learning_port;
        assert(active_learning_port ==
               active_learning_first_port + (int)i);
    }
    assert(active_learning_first_port > knowledge_first_port);
    active_learning_init(active_learning_module_state());
    experiment_runner_init(experiment_runner_module_state());
    /* New necessary modules (281 registered): perception_fusion
     * and action_selection ports for handler installation. */
    {
        KernelModule pf_mod = {0}, as_mod = {0};
        assert(kernel_register_module("perception_fusion", &pf_mod) >= 0);
        assert(kernel_register_module("action_selection", &as_mod) >= 0);
        perception_fusion_init(perception_fusion_module_state());
        action_selection_init(action_selection_module_state());
    }
    {
        const char* extra_cluster[] = {"device_probe",
                                       "embodiment_interface",
                                       "environment_interface",
                                       "tool_use"};
        for (unsigned int i = 0;
             i < sizeof(extra_cluster) / sizeof(extra_cluster[0]);
             i++) {
            KernelModule extra_mod = {0};
            assert(kernel_register_module(extra_cluster[i],
                                          &extra_mod) >= 0);
        }
        device_probe_init(device_probe_module_state());
        embodiment_interface_init(embodiment_interface_module_state());
        environment_interface_init(environment_interface_module_state());
        tool_use_init(tool_use_module_state());
    }
    knowledge_init(knowledge_module_state());
    learning_init(learning_module_state());
    learn_init(learn_module_state());
    scheduler_init(scheduler_module_state());
    reactor_init(reactor_module_state());
    accumulators_init(accumulators_module_state());
    modules_init(modules_module_state());
    x_macros_init(x_macros_module_state());
    tests_init(tests_module_state());
    code_generation_init(code_generation_module_state());
    migration_init(migration_module_state());
    experiments_init(experiments_module_state());
    identity_init(identity_module_state());
    metacognition_init(metacognition_module_state());
    calibration_init(calibration_module_state());
    ai_init(ai_module_state());
    confusion_init(confusion_module_state());
    mutation_init(mutation_module_state());
    mutations_init(mutations_module_state());
    spawn_init(spawn_module_state());
    self_improvement_proposal_init(
        self_improvement_proposal_module_state());

    timer_init(timer_module_state());
    cognition_init(cognition_module_state());
    sensors_init(sensors_module_state());
    working_memory_init(working_memory_module_state());
    event_bus_init(event_bus_module_state());
    episodic_memory_init(episodic_memory_module_state());
    router_init(router_module_state());

    harness_init();
    assert(harness_connect() == 0);
    const HarnessState* wiring = harness_state();
    assert(wiring->initialized);
    assert(wiring->connected);
    assert(wiring->handlers_installed == 4);
    assert(wiring->periphery_handlers_installed == 6);
    assert(wiring->memory_handlers_installed == 6);
    assert(wiring->affect_handlers_installed == 6);
    assert(wiring->values_handlers_installed == 6);
    assert(wiring->mind_handlers_installed == 6);
    assert(wiring->body_handlers_installed == 6);
    assert(wiring->language_handlers_installed == 6);
    assert(wiring->observability_handlers_installed == 6);
    assert(wiring->identity_handlers_installed == 6);
    assert(wiring->diagnostics_handlers_installed == 6);
    assert(wiring->ipc_handlers_installed == 6);
    assert(wiring->time_handlers_installed == 6);
    assert(wiring->network_handlers_installed == 6);
    assert(wiring->transport_handlers_installed == 6);
    assert(wiring->alerting_handlers_installed == 6);
    assert(wiring->numeric_handlers_installed == 6);
    assert(wiring->files_handlers_installed == 6);
    assert(wiring->source_handlers_installed == 6);
    assert(wiring->translation_handlers_installed == 6);
    assert(wiring->function_handlers_installed == 6);
    assert(wiring->variable_handlers_installed == 6);
    assert(wiring->type_handlers_installed == 6);
    assert(wiring->contract_handlers_installed == 6);
    assert(wiring->change_handlers_installed == 6);
    assert(wiring->build_handlers_installed == 6);
    assert(wiring->lexical_handlers_installed == 6);
    assert(wiring->layout_handlers_installed == 6);
    assert(wiring->representation_handlers_installed == 6);
    assert(wiring->attribute_handlers_installed == 6);
    assert(wiring->registry_handlers_installed == 6);
    assert(wiring->action_handlers_installed == 6);
    assert(wiring->channel_handlers_installed == 6);
    assert(wiring->primitive_handlers_installed == 6);
    assert(wiring->xmacro_handlers_installed == 6);
    assert(wiring->structure_handlers_installed == 6);
    assert(wiring->growth_handlers_installed == 6);
    assert(wiring->model_handlers_installed == 6);
    assert(wiring->metacode_handlers_installed == 6);
    assert(wiring->substrate_handlers_installed == 6);
    assert(wiring->regulation_handlers_installed == 2);
    assert(wiring->interface_handlers_installed == 6);
    assert(wiring->evolution_handlers_installed == 6);
    assert(wiring->integrity_handlers_installed == 6);
    assert(wiring->kernel_handlers_installed == 7);
    assert(wiring->knowledge_handlers_installed == 4);
    assert(wiring->resource_handlers_installed == 2);
    assert(wiring->active_learning_handlers_installed == 2);
    assert(wiring->embodiment_handlers_installed == 2);
    assert(wiring->environment_handlers_installed == 2);
    assert(wiring->fusion_selection_handlers_installed == 2);
    assert(wiring->goal_handlers_installed == 1);
    /* Knowledge-base caller: populated from measured wiring.
     * Nodes: 3 infra + cognition + adopted stock excluding the
     * already-counted cognition (slice 2 adopts it too), i.e.
     * 3 + adopted when cognition is adopted. Edges: 3 wiring
     * edges + one adopts edge per adopted stock node. */
    assert(wiring->kb_populated == 1);
    assert(wiring->kb_nodes == 3 + wiring->stock_nodes_adopted);
    assert(wiring->kb_edges == 3 + wiring->stock_nodes_adopted);
    assert(wiring->kb_capabilities == 4);
    const KnowledgeBase* kb = harness_knowledge_base();
    assert(kb != NULL);
    assert(kb_map_find(kb, "node_bus") != NULL);
    assert(kb_map_find(kb, "router") != NULL);
    assert(kb_map_count_tier(kb, KB_TIER_KEYSTONE) ==
           (size_t)wiring->kb_nodes);
    assert(kb_model_capability(kb, "can_bus_adoption") != NULL);
    assert(kb_model_capability(kb, "can_bus_adoption")->level ==
           KB_CAP_VERIFIED);
    assert(kb_model_capability(kb, "knowledge_promotion")->level ==
           KB_CAP_ABSENT);
    /* dynload substrate merged (#281) but has no production
     * caller: CLAIMED, not ABSENT and not VERIFIED. */
    assert(kb_model_capability(kb, "dynamic_loading")->level ==
           KB_CAP_CLAIMED);
    assert(kb->fact_count == 0); /* no fabricated world fact */
    /* Stock slices 1-4 plus generated descriptors: the 64
     * necessary modules (32 Tier-1 keystone + 32 Tier-2
     * supporting) are adopted with generated descriptors —
     * unique stock-partition receive IDs and typed transmit
     * IDs; six partition observers declare the TX IDs (plus a
     * cross-observer ring) so announcements are observed.
     * Placeholder/unavailable interfaces adopt without
     * claiming a backend; error/errors are distinct nodes. */
    assert(wiring->stock_nodes_adopted == 64);
    assert(node_bus_adopted_count() == 64);
    assert(node_bus_count() == 65); /* 64 adopted + planning */
    {
        const char* adopted[] = {
            "router", "scheduler", "reactor", "timer", "modules",
            "x_macros", "tests", "cognition", "reasoning",
            "knowledge", "knowledge_graph", "learning", "memory",
            "episodic_memory", "semantic_memory", "working_memory",
            "consolidation", "metacognition", "goal", "evaluator",
            "calibration", "event_bus", "sensors", "vision",
            "hearing", "motor", "io", "language", "identity",
            "ethics", "morals", "safety", "accumulators", "ai",
            "attention", "autonomous", "capabilities", "clock",
            "code_generation", "counter_factual", "date", "evolve",
            "id", "identification", "ip", "link", "localization",
            "macro", "migration", "pipes", "programming",
            "registry", "self_improvement_proposal", "sense",
            "socket", "spatial", "speech", "test",
            "theory_of_mind", "vocabulary", "messaging",
            "world_model", "error", "errors"
        };
        assert(sizeof(adopted) / sizeof(adopted[0]) ==
               NODE_BUS_STOCK_DESCRIPTOR_COUNT);
        for (unsigned int i = 0;
             i < sizeof(adopted) / sizeof(adopted[0]); ++i) {
            NodeBusNodeInfo info;
            assert(node_bus_find(adopted[i], &info) == NODE_BUS_OK);
            assert(info.adopted == 1);
            /* Three semantic pairs declare a second TX ID:
             * sensors (observation), reasoning (conclusion),
             * memory (recall). */
            assert(info.tx_count ==
                   ((strcmp(adopted[i], "sensors") == 0 ||
                     strcmp(adopted[i], "reasoning") == 0 ||
                     strcmp(adopted[i], "memory") == 0)
                        ? 2u
                        : 1u));
            if (strcmp(adopted[i], "sensors") == 0) {
                assert(info.tx_ids[1] == 0x12000u);
            }
            if (strcmp(adopted[i], "reasoning") == 0) {
                assert(info.tx_ids[1] == 0x12001u);
                assert(info.rx_count == 2);
                assert(info.rx_ids[1] == 0x12002u);
            }
            if (strcmp(adopted[i], "memory") == 0) {
                assert(info.tx_ids[1] == 0x12002u);
            }
            if (strcmp(adopted[i], "world_model") == 0) {
                assert(info.rx_count == 2);
                assert(info.rx_ids[1] == 0x12000u);
            }
            assert(info.tx_ids[0] == NODE_BUS_STOCK_TX_BASE + i);
            assert(info.rx_ids[0] == NODE_BUS_STOCK_RX_BASE + i);
            assert((info.capabilities & NODE_BUS_CAP_PRODUCE) != 0);
            assert((info.capabilities & NODE_BUS_CAP_CONSUME) != 0);
            assert(info.port == kernel_get_port(adopted[i]));
            assert(node_bus_receiver_count(info.rx_ids[0]) == 1);
            /* Typed TX identity is reserved fail-closed (unique
             * producer) and observed: exactly one partition
             * observer receives each TX ID, plus the cross-observer
             * for the six observers themselves, so every
             * announcement has a receiver other than its sender. */
            {
                NodeBusNodeInfo producer;
                assert(node_bus_producer_of(info.tx_ids[0],
                                            &producer) == NODE_BUS_OK);
                assert(strcmp(producer.name, adopted[i]) == 0);
            }
            if (i == 0) {        /* router: 0-6 + cognition */
                assert(info.rx_count == 9);
                assert(node_bus_receiver_count(info.tx_ids[0]) == 2);
            } else if (i == 7) { /* cognition: 7-20 + event_bus */
                assert(info.rx_count == 16);
                assert(node_bus_receiver_count(info.tx_ids[0]) == 2);
            } else if (i == 21) { /* event_bus: 21-31 + accumulators */
                assert(info.rx_count == 13);
                assert(node_bus_receiver_count(info.tx_ids[0]) == 2);
            } else if (i == 32) { /* accumulators: 32-45 + registry */
                assert(info.rx_count == 16);
                assert(node_bus_receiver_count(info.tx_ids[0]) == 2);
            } else if (i == 51) { /* registry: 46-59 + errors */
                assert(info.rx_count == 16);
                assert(node_bus_receiver_count(info.tx_ids[0]) == 2);
            } else if (i == 63) { /* errors: 60-63 + router */
                assert(info.rx_count == 6);
                assert(node_bus_receiver_count(info.tx_ids[0]) == 2);
            } else if (strcmp(adopted[i], "world_model") == 0 ||
                       strcmp(adopted[i], "reasoning") == 0) {
                assert(info.rx_count == 2); /* + semantic RX */
                assert(node_bus_receiver_count(info.tx_ids[0]) == 1);
            } else {
                assert(info.rx_count == 1);
                assert(node_bus_receiver_count(info.tx_ids[0]) == 1);
            }
            assert(node_bus_publish(adopted[i], 0x1ffffu, "x", 2) ==
                   NODE_BUS_ERR_UNKNOWN_MESSAGE);
        }
    }
    {
        NodeBusNodeInfo err_info, errs_info;
        assert(node_bus_find("error", &err_info) == NODE_BUS_OK);
        assert(node_bus_find("errors", &errs_info) == NODE_BUS_OK);
        assert(err_info.port != errs_info.port);
        assert(err_info.rx_ids[0] == 0x1003eu &&
               err_info.tx_ids[0] == 0x1103eu);
        assert(errs_info.rx_ids[0] == 0x1003fu &&
               errs_info.tx_ids[0] == 0x1103fu);
    }
    assert(wiring->sensor_subscriptions == 3);
    assert(wiring->event_subscriptions == 1);
    assert(wiring->fabric_links == 17);
    assert(wiring->errors == 0);
    /* Lane AG assembly caller: 17 declared routes form 17 bonds;
     * the 64 adopted necessary modules are seeds and every route
     * touches a seed (perception_fusion/action_selection/system are
     * the non-seed endpoints), so all 17 reach tau=2 STABLE on
     * descriptor+seed evidence. Seed corroboration, not observed
     * exchange. */
    assert(wiring->assembly_bonds == 17);
    assert(wiring->assembly_stable_bonds == 17);
    assert(wiring->assembly_yield_per_mille == 1000);
    assert(harness_assembly_bond_authoritative("timer", "sensors") == 1);
    assert(harness_assembly_bond_authoritative("io", "cognition") == 1);
    assert(harness_assembly_bond_authoritative("system", "io") == 1);
    assert(harness_assembly_bond_authoritative("system", "sensors") == 1);
    AssemblyStats astats;
    assert(harness_assembly_stats(&astats) == 0);
    assert(astats.nodes == 67);
    assert(astats.seeds == 64);
    assert(astats.provisional == 0);
    assert(astats.stable == 17);
    /* Exchange evidence never conjures a bond. */
    assert(harness_assembly_record_exchange("io", "motor", 1) == -1);
    /* An observed successful exchange on an already-stable bond
     * is recorded without changing the stable count. */
    assert(harness_assembly_record_exchange("system", "io", 1) == 0);
    assert(harness_assembly_bond_authoritative("system", "io") == 1);
    assert(harness_state()->assembly_stable_bonds == 17);

    /* Wiring is idempotent: it must not duplicate subscriptions or routes. */
    assert(harness_connect() == 0);
    assert(harness_state()->sensor_subscriptions == 3);
    assert(harness_state()->event_subscriptions == 1);
    assert(harness_state()->fabric_links == 17);
    assert(harness_state()->goal_handlers_installed == 1);
    assert(harness_state()->kb_nodes == wiring->kb_nodes);
    assert(harness_state()->stock_nodes_adopted == 64);
    assert(node_bus_adopted_count() == 64);

    /* Supervised cognition restoration preserves slice-2 adoption
     * instead of replacing the shim with the raw stock handler. */
    assert(harness_restore_cognition_handler() == 0);
    {
        NodeBusNodeInfo info;
        assert(node_bus_find("cognition", &info) == NODE_BUS_OK);
        assert(info.adopted == 1);
        assert(info.tx_count == 1 && info.tx_ids[0] == 0x11007u);
        assert(info.rx_count == 16 && info.rx_ids[0] == 0x10007u);
    }
    assert(harness_state()->stock_nodes_adopted == 64);
    assert(node_bus_adopted_count() == 64);

    /* The newly installed goal handler receives a typed local command. */
    GoalCommandMsg goal_command = {0};
    goal_command.command = GOAL_COMMAND_CREATE;
    goal_command.id = 7001;
    goal_command.priority = 0.6f;
    strcpy(goal_command.description, "verify the task result");
    unsigned long goal_tx_before = node_bus_stats()->stock_tx_received;
    assert(kernel_send(-1, "goal", &goal_command, sizeof(goal_command),
                       MSG_REQUEST) == 0);
    assert(kernel_poll_once(0) == 0);
    assert(goal_module_state()->goal_count == 1);
    assert(goal_module_state()->goals[0].status == GOAL_PENDING);

    /* Typed TX traffic, observed end to end: the accepted goal
     * command above was announced on goal's TX ID; reactor dispatch in the
     * kernel poll (and the harness pump) delivers it and cognition's shim validates/counts
     * it. The goal handler itself saw only the original command. */
    {
        NodeBusNodeInfo goal_info, cog_info;
        unsigned long tx_before = goal_tx_before;
        assert(node_bus_find("goal", &goal_info) == NODE_BUS_OK);
        assert(goal_info.stock_tx_published >= 1);
        assert(harness_pump_once() == 0);
        assert(node_bus_find("cognition", &cog_info) == NODE_BUS_OK);
        assert(cog_info.stock_tx_received >= 1);
        assert(cog_info.stock_tx_last_sequence >= 1);
        assert(node_bus_stats()->stock_tx_received > tx_before);
        assert(node_bus_pending_count() == 0);
    }

    /* Typed TX observed in the Tier-2 partition and across the
     * observer ring: a vocabulary word (index 59, registry's
     * range) and an errors log entry (errors is itself an
     * observer; registry cross-observes it) are both announced
     * and counted by registry's shim after one pump. */
    {
        NodeBusNodeInfo reg_info;
        assert(node_bus_find("registry", &reg_info) == NODE_BUS_OK);
        unsigned long reg_before = reg_info.stock_tx_received;
        VocabWordMsg word = {0};
        strcpy(word.word, "stocktxobserved");
        word.type = WORD_TYPE_NOUN;
        assert(kernel_send(-1, "vocabulary", &word, sizeof(word),
                           MSG_NOTIFY) == 0);
        ErrorsLogMsg log_entry = {0};
        strcpy(log_entry.message, "tx64 observed");
        log_entry.code = AGI_ERR_INVALID;
        log_entry.timestamp = 111;
        assert(kernel_send(-1, "errors", &log_entry,
                           sizeof(log_entry), MSG_NOTIFY) == 0);
        assert(harness_pump_once() == 0);
        assert(node_bus_find("registry", &reg_info) == NODE_BUS_OK);
        assert(reg_info.stock_tx_received >= reg_before + 2);
        assert(node_bus_pending_count() == 0);
    }

    /* Stdin sensory adapter: a line posted through the harness is
     * delivered to the io handler and consumed via io_read exactly;
     * empty/oversize lines reject without touching pending input. */
    assert(harness_post_stdin_line("teach: sky = blue") == 0);
    assert(io_module_state()->input_ready == 1);
    const char* routed_line = io_read(io_module_state());
    assert(routed_line != NULL);
    assert(strcmp(routed_line, "teach: sky = blue") == 0);
    assert(io_module_state()->input_ready == 0);
    assert(harness_post_stdin_line("") == -1);
    assert(harness_post_stdin_line(NULL) == -1);
    char oversize[INPUT_BUFFER_SIZE + 1];
    memset(oversize, 'x', sizeof(oversize) - 1);
    oversize[sizeof(oversize) - 1] = '\0';
    assert(harness_post_stdin_line(oversize) == -1);
    assert(io_module_state()->input_ready == 0);
    assert(strcmp(io_module_state()->input, "teach: sky = blue") == 0);

    /* io -> cognition route: a typed text observation is perceived
     * exactly once through the message path (perceptions +1, one
     * drain cycle), and empty/oversize lines reject without
     * perceiving. The relation proves the exact line arrived. */
    assert(fabric_is_connected(fabric_state(), "io", "cognition",
                               MSG_OBSERVATION) == 1);
    assert(router_lookup(router_module_state(), "io", "cognition",
                         "MSG_OBSERVATION") == 1);
    {
        Cognition* text_cog = cognition_module_state();
        int perceptions_before = text_cog->perceptions;
        int cycles_before = text_cog->cycles;
        long accepted_before = cognition_text_observations_accepted();
        assert(harness_post_text_observation("ember causes heat") == 0);
        assert(text_cog->perceptions == perceptions_before + 1);
        assert(text_cog->cycles == cycles_before + 1);
        assert(cognition_text_observations_accepted() ==
               accepted_before + 1);
        assert(strcmp(text_cog->last_observation,
                      "ember causes heat") == 0);
        assert(harness_post_text_observation("") == -1);
        assert(harness_post_text_observation(NULL) == -1);
        char long_line[TEXT_OBSERVATION_TEXT_MAX + 1];
        memset(long_line, 'y', sizeof(long_line) - 1);
        long_line[sizeof(long_line) - 1] = '\0';
        assert(harness_post_text_observation(long_line) == -1);
        assert(text_cog->perceptions == perceptions_before + 1);
        assert(cognition_text_observations_accepted() ==
               accepted_before + 1);

        /* Handler boundary: forged producer, replayed seq, and
         * malformed text_len all reject with no perception. */
        TextObservation forged;
        memset(&forged, 0, sizeof(forged));
        forged.magic = OBSERVATION_MAGIC;
        forged.seq = 999;
        forged.measured_ms = clock_now_ms() + 1000;
        memcpy(forged.source, "io", sizeof("io"));
        forged.modality = OBS_TEXT;
        forged.text_len = 5;
        memcpy(forged.text, "hello", sizeof("hello"));
        Message forged_msg;
        memset(&forged_msg, 0, sizeof(forged_msg));
        forged_msg.type = MSG_OBSERVATION;
        forged_msg.size = sizeof(forged);
        memcpy(forged_msg.data, &forged, sizeof(forged));
        forged_msg.from_port = -1;
        assert(cognition_handle_message(&forged_msg) == -1);
        forged_msg.from_port = kernel_get_port("io");
        forged.seq = 1; /* replay of the harness-posted utterance */
        memcpy(forged_msg.data, &forged, sizeof(forged));
        assert(cognition_handle_message(&forged_msg) == -1);
        forged.seq = 1000;
        forged.text_len = 4; /* text[4] is not NUL */
        memcpy(forged_msg.data, &forged, sizeof(forged));
        assert(cognition_handle_message(&forged_msg) == -1);
        assert(text_cog->perceptions == perceptions_before + 1);
        assert(cognition_text_observations_accepted() ==
               accepted_before + 1);
    }

    /* Exercise the connected path: WM stores a request, publishes an event,
     * and the event-bus subscription delivers it to episodic memory. */
    assert(kernel_send(-1, "working_memory", "harness-smoke",
                       sizeof("harness-smoke"), MSG_REQUEST) == 0);
    assert(kernel_poll_once(0) == 0);

    const EventBusEvent* latest = event_bus_latest(event_bus_module_state());
    assert(latest != NULL);
    assert(latest->type == EVENT_BUS_MEMORY_STORED);
    assert(strcmp(latest->payload, "harness-smoke") == 0);

    const EpisodicMemoryEntry* episode =
        episodic_memory_latest(episodic_memory_module_state());
    assert(episode != NULL);
    assert(strcmp(episode->source, "event_bus") == 0);
    assert(strcmp(episode->event, "harness-smoke") == 0);

    /* Recall returns public episode IDs, not array positions. */
    int recalled_ids[8] = {0};
    int recalled = episodic_memory_recall_by_similarity(
        episodic_memory_module_state(), "harness-smoke", recalled_ids, 8);
    assert(recalled == 1);
    assert(recalled_ids[0] == episode->id);
    assert(episodic_memory_get(episodic_memory_module_state(),
                               recalled_ids[0]) == episode);

    /* The real MSG_TIMER handler activates sensors, whose observation reaches
     * working memory through the existing subscription and message path. */
    assert(sensor_register("harness_probe", 200, harness_probe_read, NULL) == AGI_OK);
    int probe_id = sensor_id_by_name("harness_probe");
    int wm_port = kernel_get_port("working_memory");
    assert(probe_id > 0 && wm_port >= 0);
    assert(sensor_subscribe(probe_id, wm_port, 0.1f) == AGI_OK);
    harness_probe_value = 0.75f;
    int wm_before = wm_count(working_memory_module_state());
    uint32_t timer_payload = SENSORS_TIMER_MAGIC;
    Message malformed_timer = {0};
    uint32_t bad_magic = 0;
    malformed_timer.type = MSG_TIMER;
    malformed_timer.size = sizeof(bad_magic);
    memcpy(malformed_timer.data, &bad_magic, sizeof(bad_magic));
    assert(sensors_handle_message(&malformed_timer) == -1);
    assert(kernel_send(-1, "sensors", &timer_payload,
                       sizeof(timer_payload), MSG_TIMER) == 0);
    assert(kernel_poll_once(0) == 0);
    assert(wm_count(working_memory_module_state()) > wm_before);

    /* A supervised sensors re-init resets subscriptions; the restart hook's
     * restoration path must reinstall the handler and all WM subscriptions. */
    sensors_init(sensors_module_state());
    assert(harness_restore_sensor_handler() == 0);
    assert(harness_state()->sensor_subscriptions == 3);
    assert(harness_state()->handlers_installed == 4);
    /* Slice-3 adoption survives the supervised restart: the shim
     * is reinstalled with the generated descriptor (RX/TX
     * preserved), not silently replaced by the raw handler. */
    {
        NodeBusNodeInfo info;
        assert(node_bus_find("sensors", &info) == NODE_BUS_OK);
        assert(info.adopted == 1);
        assert(info.rx_count == 1 && info.rx_ids[0] == 0x10016u);
        assert(info.tx_count == 2 && info.tx_ids[0] == 0x11016u &&
               info.tx_ids[1] == 0x12000u);
    }
    assert(harness_state()->stock_nodes_adopted == 64);
    assert(node_bus_adopted_count() == 64);

    /* The fabric topology is inspectable and used by the same bus/port path. */
    assert(fabric_is_connected(fabric_state(), "sensors", "working_memory",
                               MSG_NOTIFY) == 1);
    assert(fabric_is_connected(fabric_state(), "timer", "sensors",
                               MSG_TIMER) == 1);
    assert(fabric_is_connected(fabric_state(), "timer", "cognition",
                               MSG_TIMER) == 1);
    assert(fabric_is_connected(fabric_state(), "system", "cognition",
                               MSG_TIMER) == 1);
    assert(router_lookup(router_module_state(), "timer", "sensors",
                         "MSG_TIMER") == 1);
    assert(router_lookup(router_module_state(), "timer", "cognition",
                         "MSG_TIMER") == 1);
    assert(router_lookup(router_module_state(), "system", "cognition",
                         "MSG_TIMER") == 1);
    assert(fabric_is_connected(fabric_state(), "system", "sensors",
                               MSG_TIMER) == 1);
    assert(router_lookup(router_module_state(), "system", "sensors",
                         "MSG_TIMER") == 1);
    assert(fabric_is_connected(fabric_state(), "sensors", "cognition",
                               MSG_OBSERVATION) == 1);
    assert(router_lookup(router_module_state(), "sensors", "cognition",
                         "MSG_OBSERVATION") == 1);
    assert(fabric_is_connected(fabric_state(), "event_bus", "episodic_memory",
                               MSG_NOTIFY) == 1);

    /* Production driver: with periodic sensors armed, waiting for
     * input must keep the nervous system live. No input arrives on
     * the pipe during the first wait, yet sensor observations must
     * reach cognition through the real timer -> sensors -> cognition
     * message path and change cognition state. */
    assert(harness_cognition_observations_ready() == 1);
#ifdef _WIN32
    assert(_putenv_s("AGI_SENSOR_INTERVAL_MS", "20") == 0);
#else
    assert(setenv("AGI_SENSOR_INTERVAL_MS", "20", 1) == 0);
#endif
    assert(harness_start_periodic_sensors() == 0);

    int pipe_fds[2];
#ifdef _WIN32
    assert(_pipe(pipe_fds, 64, 0) == 0);
#else
    assert(pipe(pipe_fds) == 0);
#endif
    Cognition* cog = cognition_module_state();
    int perceptions_before = cog->perceptions;
    int cycles_before = cog->cycles;
    assert(harness_wait_for_input(pipe_fds[0], 500) == 0);
    assert(cog->perceptions > perceptions_before);
    assert(cog->cycles > cycles_before);

    /* Input readiness still wins promptly once a byte arrives. */
#ifdef _WIN32
    assert(_write(pipe_fds[1], "x", 1) == 1);
#else
    assert(write(pipe_fds[1], "x", 1) == 1);
#endif
    assert(harness_wait_for_input(pipe_fds[0], 5000) == 1);
    assert(harness_wait_for_input(-1, 0) == -1);

    harness_stop_periodic_sensors();
#ifdef _WIN32
    _close(pipe_fds[0]);
    _close(pipe_fds[1]);
#else
    close(pipe_fds[0]);
    close(pipe_fds[1]);
#endif

    kernel_shutdown();
    puts("test_harness: OK");
    return 0;
}
