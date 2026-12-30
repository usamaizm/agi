/*
 * init.c — startup wiring.
 *
 * Registers/initializes all modules, installs the real message
 * handlers (working_memory, event_bus, episodic_memory), subscribes
 * working_memory to the built-in sensors, and seeds the router
 * table. Incomplete registry registration is fatal; individual module-init
 * and optional harness-wiring failures are reported so unaffected direct-call
 * paths can remain available. See docs/PROTOCOLS.md.
 */
#include "init.h"
#include "harness.h"
#include "module.h"
#include "context.h"
#include "kernel.h"
#include "module_registry.h"
#include "module_server.h"
#include "scanner.h"
#include "semantic_web.h"
#include "ecc.h"
#include "inference.h"
#include "interconnect.h"
#include "planning.h"
#include "meta.h"
#include "reactor.h"
#include "calibration.h"
#include <inttypes.h>
#include <stdio.h>
#include <time.h>
#include <string.h>

static InitState init_state = {0};

static int init_restart_module(const char* name) {
    int result = module_registry_init_by_name(name);
    if (name && strcmp(name, "sensors") == 0) {
        if (result != 0 || harness_restore_sensor_handler() != 0) {
            /* Fail closed: do not leave a periodic timer targeting a module
             * whose initialization, handler, or WM subscriptions failed. */
            harness_stop_periodic_sensors();
            return -1;
        }
    }
    if (name && strcmp(name, "cognition") == 0) {
        if (result != 0 || harness_restore_cognition_handler() != 0) {
            /* Typed delivery stops, but the Milestone A sensor timer
             * keeps running: a cognition failure must never block it. */
            return -1;
        }
    }
    return result;
}


static int init_phase_bootstrap(void) {
    printf("[Init] Phase: Bootstrap\n");
    return 0;
}

static int init_phase_memory(void) {
    printf("[Init] Phase: Memory\n");
    context_init();
    return 0;
}

static int init_phase_modules(void) {
    printf("[Init] Phase: Modules\n");
    if (kernel_init() != 0) {
        fprintf(stderr, "[Init] Kernel initialization failed.\n");
        return -1;
    }
    /* The logical UCIe software fabric and local-bus fallback share the
     * existing bounded in-process message queues; neither claims PHY support. */
    AGI_REPORT(interconnect_register_ucie_software_provider(), "init: registering UCIe software fabric");
    AGI_REPORT(interconnect_register_local_bus_provider(), "init: registering local bus fallback");
    if (module_server_register_all() != 0) {
        fprintf(stderr, "[Init] Module registry initialization incomplete.\n");
        kernel_shutdown();
        return -1;
    }
    scanner_init();
    scanner_scan_all();
    printf("[Scanner] Scanned %d functions across %d files.\n",
           scanner_get()->total_functions, scanner_get_map()->file_count);

    AGI_REPORT(semantic_web_init(), "init: loading semantic web");
    ecc_init();
    int init_failures = module_registry_init_all();
    reactor_set_restart_hook(init_restart_module);
    if (init_failures > 0) {
        fprintf(stderr, "[Init] %d registered module(s) could not be initialized (see above); continuing.\n",
                init_failures);
    }
    inference_init();
    planning_init();
    meta_init();

    /* Central composition point for the implemented runtime paths. */
    harness_init();
    if (harness_connect() != 0) {
        AGI_REPORT(AGI_ERR_STATE, "init: runtime harness wiring incomplete");
    }

    /* Milestone D: the calibration ledger is the one scored-outcome
     * record that must survive restarts. Configure its path once
     * per process and load any existing ledger. A missing file on
     * the first run is expected and silent; a present-but-unloadable
     * file is a warning, not a startup failure. The REPL `load`
     * command does NOT re-run calibration_load: the loader appends
     * without clearing, so a second load would duplicate records.
     * This is deliberately not a state_manager store entry: the
     * ledger is an append-only file, not a snapshot. */
    calibration_set_persist_path("calibration.dat");
    {
        FILE *probe = fopen("calibration.dat", "r");
        if (probe) {
            fclose(probe);
            if (calibration_load() != AGI_OK) {
                fprintf(stderr, "[Init] warning: calibration.dat present but unloadable; starting with an empty ledger.\n");
            }
        }
    }
    return 0;
}

static int init_phase_network(void) {
    printf("[Init] Phase: Network\n");
    return 0;
}

static int init_done(void) {
    printf("[Init] Phase: Ready\n");
    return 0;
}

void init_reset(void) {
    memset(&init_state, 0, sizeof(InitState));
    init_state.current_phase = INIT_PHASE_BOOTSTRAP;
    init_state.start_time = time(NULL);
}

int init_add_step(const char* name, int (*init_fn)(void), int phase) {
    if (init_state.step_count >= MAX_INIT_STEPS) return -1;
    if (!name || !init_fn) return -1;

    InitStep* step = &init_state.steps[init_state.step_count++];
    step->name = name;
    step->init_fn = init_fn;
    step->phase = phase;
    step->completed = false;

    return 0;
}

const char* init_get_phase_name(int phase) {
    switch (phase) {
        case INIT_PHASE_BOOTSTRAP: return "Bootstrap";
        case INIT_PHASE_MEMORY: return "Memory";
        case INIT_PHASE_MODULES: return "Modules";
        case INIT_PHASE_NETWORK: return "Network";
        case INIT_PHASE_READY: return "Ready";
        default: return "Unknown";
    }
}

int init_get_phase(void) {
    return init_state.current_phase;
}

bool init_is_ready(void) {
    return init_state.initialized && !init_state.failed;
}

InitState* init_get_state(void) {
    return &init_state;
}

int init_run(void) {
    if (init_state.initialized) {
        return 0;
    }

    init_reset();

    init_add_step("bootstrap", init_phase_bootstrap, INIT_PHASE_BOOTSTRAP);
    init_add_step("memory", init_phase_memory, INIT_PHASE_MEMORY);
    init_add_step("modules", init_phase_modules, INIT_PHASE_MODULES);
    init_add_step("network", init_phase_network, INIT_PHASE_NETWORK);
    init_add_step("ready", init_done, INIT_PHASE_READY);

    printf("=========================================\n");
    printf("         AGI Initialization\n");
    printf("=========================================\n");

    for (int i = 0; i < init_state.step_count; i++) {
        InitStep* step = &init_state.steps[i];

        long start = clock();
        int result = step->init_fn();
        long end = clock();

        step->duration_ms = (end - start) * 1000 / CLOCKS_PER_SEC;
        step->completed = (result == 0);

        if (result != 0) {
            init_state.failed = true;
            init_state.last_error = result;
            printf("[Init] FAILED at step: %s\n", step->name);
            return -1;
        }

        printf("[Init] Completed: %s (%ldms)\n", step->name, step->duration_ms);
        init_state.current_phase = step->phase + 1;
    }

    const double elapsed_seconds = difftime(time(NULL), init_state.start_time);
    init_state.total_duration_ms = elapsed_seconds > 0.0
                                       ? (uint64_t)(elapsed_seconds * 1000.0)
                                       : 0;
    init_state.initialized = true;

    printf("[Init] Total time: %" PRIu64 "ms\n", init_state.total_duration_ms);
    printf("[Init] Initialization complete.\n");

    return 0;
}
