/*
 * init.c — startup wiring.
 *
 * Registers/initializes all modules, installs the real message
 * handlers (working_memory, event_bus, episodic_memory), subscribes
 * working_memory to the built-in sensors, and seeds the router
 * table. Failures here are reported (AGI_REPORT), not fatal:
 * direct-call paths still work. See docs/PROTOCOLS.md.
 */
#include "init.h"
#include "module.h"
#include "context.h"
#include "port.h"
#include "kernel.h"
#include "module_registry.h"
#include "scanner.h"
#include "semantic_web.h"
#include "ecc.h"
#include "inference.h"
#include "planning.h"
#include "meta.h"
#include "reactor.h"
#include "sensors.h"
#include "working_memory.h"
#include "router.h"
#include "event_bus.h"
#include "episodic_memory.h"
#include <stdio.h>
#include <time.h>
#include <string.h>

static InitState init_state = {0};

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
    if (module_registry_register_all() != 0) {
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
    reactor_set_restart_hook(module_registry_init_by_name);
    if (init_failures > 0) {
        fprintf(stderr, "[Init] %d registered module(s) could not be initialized (see above); continuing.\n",
                init_failures);
    }
    inference_init();
    planning_init();
    meta_init();

    /* First real message path (issue #12): working_memory receives
     * sensor readings over the port fabric instead of the registry's
     * dummy_handler. Subscriptions are additive — a failure here is
     * reported, not fatal, because direct-call paths still work. */
    if (kernel_set_module_handler("working_memory", working_memory_handle_message) != 0) {
        AGI_REPORT(AGI_ERR_STATE, "init: could not install working_memory message handler");
    } else {
        int wm_port = kernel_get_port("working_memory");
        struct { const char* sensor; float threshold; } subs[] = {
            { "port_queue_depth", 1.0f },
            { "process_rss_kb", 1024.0f },
            { "port_drops_total", 1.0f },   /* any new drop is news */
        };
        for (size_t i = 0; i < sizeof(subs) / sizeof(subs[0]); i++) {
            int sid = sensor_id_by_name(subs[i].sensor);
            if (sid < 0 || sensor_subscribe(sid, wm_port, subs[i].threshold) != AGI_OK) {
                AGI_REPORT(AGI_ERR_STATE, "init: sensor subscription for working_memory failed");
            }
        }
    }

    /* Event-bus bridge (docs/PROTOCOLS.md): fabric traffic into
     * the bus becomes typed events; bus publishes notify fabric
     * subscribers. working_memory already publishes MEMORY_STORED
     * on every chunk store. */
    if (kernel_set_module_handler("event_bus", event_bus_handle_message) != 0) {
        AGI_REPORT(AGI_ERR_STATE, "init: could not install event_bus message handler");
    }

    /* Working-memory events now have one real downstream consumer. */
    if (kernel_set_module_handler("episodic_memory", episodic_memory_handle_message) != 0) {
        AGI_REPORT(AGI_ERR_STATE, "init: could not install episodic_memory message handler");
    } else {
        int episodic_port = kernel_get_port("episodic_memory");
        if (episodic_port < 0 ||
            event_bus_subscribe(event_bus_module_state(), episodic_port) != 0) {
            AGI_REPORT(AGI_ERR_STATE, "init: could not subscribe episodic_memory to event_bus");
        }
    }

    /* Seed the routing table (issue #12, NERVOUS_SYSTEM.md §4.6):
     * the four declared nervous-system channels plus the first real
     * path. Undeclared sends are still delivered and counted, so
     * this table can grow toward truth without breaking traffic. */
    RouterState* router = router_module_state();
    router_allow(router, "vision", "cognition", "*", 1, 0);
    router_allow(router, "hearing", "cognition", "*", 1, 0);
    router_allow(router, "cognition", "motor", "*", 1, 0);
    router_allow(router, "evaluator", "cognition", "*", 1, 0);
    router_allow(router, "sensors", "working_memory", "MSG_NOTIFY", 1, 0);
    router_allow(router, "event_bus", "episodic_memory", "MSG_NOTIFY", 1, 0);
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

    init_state.total_duration_ms = (time(NULL) - init_state.start_time) * 1000;
    init_state.initialized = true;

    printf("[Init] Total time: %ldms\n", init_state.total_duration_ms);
    printf("[Init] Initialization complete.\n");

    return 0;
}