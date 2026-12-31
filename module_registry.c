/*
 * module_registry.c — module lookup, init, and cleanup chains.
 *
 * The lookup/init/cleanup chains are generated from x_macros.h
 * (build_support/gen_registry_chains.py); never hand-edit
 * module_registry_chains.inc. The registry maps port names to
 * module state and run callbacks. See AGENTS.md, "Adding a module".
 */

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


#include "ai.h"
#include "brain.h"
#include "neural.h"
#include "nervous_system.h"
#include "cognition.h"
#include "reasoning.h"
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
#include "migration.h"
#include "recall.h"
#include "improve.h"
#include "consolidation.h"


#include "emotion.h"
#include "heart.h"
#include "soul.h"
#include "feelings.h"
#include "faith.h"
#include "gut.h"
#include "intuition.h"


#include "goal.h"
#include "drive.h"
#include "homeostasis_regulation.h"
#include "watchdog_monitor.h"
#include "aspirations.h"


#include "io.h"
#include "vision.h"
#include "hearing.h"
#include "speech.h"
#include "network.h"
#include "motor.h"
#include "sense.h"
#include "sensors.h"
#include "perception_fusion.h"
#include "spatial.h"
#include "device_probe.h"
#include "embodiment_interface.h"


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


#include "event_bus.h"
#include "evaluator.h"
#include "scheduler.h"
#include "resource_budget.h"
#include "resource_governor.h"
#include "checked_allocation.h"
#include "world_model.h"
#include "episodic_memory.h"
#include "semantic_memory.h"
#include "self_improvement_proposal.h"
#include "experiments.h"
#include "active_learning.h"
#include "experiment_runner.h"
#include "audit.h"


#include "ipc.h"
#include "ports.h"
#include "pipes.h"
#include "pipe.h"
#include "pipeline.h"
#include "pipelines.h"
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
#include "action_selection.h"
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
#include "environment_interface.h"
#include "tool_use.h"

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

/*
 * Explicitly reject messages for modules without a real handler.
 * Returning success here used to discard messages while telling the
 * scheduler that the module had processed them correctly.
 */
static int dummy_handler(const Message* msg) {
    (void)msg;
    return -1;
}

#include "module_registry_chains.inc"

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

int module_registry_cleanup_all(void) {
    int cleaned = 0;
    int count = kernel_module_count();
    /* Reverse registration order: teardown opposite of setup. */
    for (int i = count - 1; i >= 0; i--) {
        const char* mname = kernel_module_name(i);
        if (!mname) continue;
        if (module_registry_cleanup_by_name(mname) == 0) {
            cleaned++;
        }
    }
    return cleaned;
}
