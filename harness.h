#ifndef HARNESS_H
#define HARNESS_H

#include "assembly.h"

/*
 * harness.h — central runtime integration and wiring layer.
 *
 * Connects the implemented sensor → working-memory → event-bus →
 * episodic-memory path and declares the current fabric topology.
 * It composes existing services; it owns no transport, queue, or module state.
 * See docs/PROTOCOLS.md for the behavior and its current limits.
 */

#include "knowledge_base.h"

typedef struct {
    int initialized;
    int connected;
    int handlers_installed;
    int sensor_subscriptions;
    int fabric_links;
    int event_subscriptions;
    /* Dummy-handler tranche 1 (vision/hearing/speech/motor/spatial/io).
     * Separate from handlers_installed on purpose, like cognition:
     * the Milestone A connected predicate (handlers_installed == 4)
     * is unchanged, and a periphery failure degrades loudly without
     * blocking the sensor path. */
    int periphery_handlers_installed;
    /* Dummy-handler tranche 2 (memory/recall/consolidation/
     * semantic_memory/snapshot/snapshots). Separate readiness for
     * the same reason as periphery above. */
    int memory_handlers_installed;
    /* Dummy-handler tranche 3 (emotion/feelings/gut/heart/
     * intuition/soul). Separate readiness for the same reason as
     * periphery above. */
    int affect_handlers_installed;
    /* Dummy-handler tranche 4 (morals/ethics/faith/safety/
     * restrictions/danger). Separate readiness for the same reason
     * as periphery above. */
    int values_handlers_installed;
    /* Dummy-handler tranche 5 (awareness/attention/reasoning/
     * consciousness/self_awareness/brain). Separate readiness for
     * the same reason as periphery above. */
    int mind_handlers_installed;
    /* Dummy-handler tranche 6 (sense/walk/walking/stand/running/
     * vitals). Separate readiness for the same reason as periphery
     * above. */
    int body_handlers_installed;
    /* Dummy-handler tranche 7 (language/vocabulary/localization/
     * translate/messaging/messenger). Separate readiness for the
     * same reason as periphery above. */
    int language_handlers_installed;
    /* Dummy-handler tranche 8 (telemetry/health/health_check/
     * health_checks/metric/metrics). Separate readiness for the
     * same reason as periphery above. */
    int observability_handlers_installed;
    /* Dummy-handler tranche 9 (id/ids/identification/
     * identifications/name/names). Separate readiness for the
     * same reason as periphery above. */
    int identity_handlers_installed;
    /* Dummy-handler tranche 10 (log/logging/logs/audit/warnings/
     * complaints). Separate readiness for the same reason as
     * periphery above. */
    int diagnostics_handlers_installed;
    /* Dummy-handler tranche 11 (ipc/ports/pipe/pipes/pipeline/
     * pipelines). Separate readiness for the same reason as
     * periphery above. */
    int ipc_handlers_installed;
    /* Dummy-handler tranche 12 (time/calendar/date/history/clock/
     * timer). Separate readiness for the same reason as periphery
     * above. */
    int time_handlers_installed;
    /* Dummy-handler tranche 13 (network/networks/internet/ip/
     * ipv4/ipv6). Separate readiness for the same reason as
     * periphery above. */
    int network_handlers_installed;
    /* Dummy-handler tranche 14 (http/https/tcp/socket/sockets/
     * server). Separate readiness for the same reason as periphery
     * above. */
    int transport_handlers_installed;
    /* Dummy-handler tranche 15 (alert/alertness/warning/error/
     * errors/restriction). Separate readiness for the same
     * reason as periphery above. */
    int alerting_handlers_installed;
    /* Dummy-handler tranche 16 (counter/clamp/int/integer/
     * number/numbers). Separate readiness for the same
     * reason as periphery above. */
    int numeric_handlers_installed;
    /* Dummy-handler tranche 17 (read/write/notes/backup/
     * encrypt/decrypt). Separate readiness for the same
     * reason as periphery above. */
    int files_handlers_installed;
    /* Dummy-handler tranche 18 (source_file/source_files/
     * header_file/header_files/include/includes). Separate
     * readiness for the same reason as periphery above. */
    int source_handlers_installed;
    /* Dummy-handler tranche 19 (macro_definition/
     * macro_definitions/translation_unit/translation_units/
     * namespace/namespaces). Separate readiness for the
     * same reason as periphery above. */
    int translation_handlers_installed;
    /* Dummy-handler tranche 20 (function/functions/parameter/
     * parameters/return_value/return_values). Separate
     * readiness for the same reason as periphery above. */
    int function_handlers_installed;
    /* Dummy-handler tranche 21 (variable/variables/object/
     * objects/struct/structs). Separate readiness for the
     * same reason as periphery above. */
    int variable_handlers_installed;
    /* Dummy-handler tranche 22 (symbol/symbols/type/types/
     * field/fields). Separate readiness for the same reason
     * as periphery above. */
    int type_handlers_installed;
    /* Dummy-handler tranche 23 (dependency/dependencies/
     * invariant/invariants/contract/contracts). Separate
     * readiness for the same reason as periphery above. */
    int contract_handlers_installed;
    /* Dummy-handler tranche 24 (patch/patches/review/
     * reviews/track/tracking). Separate readiness for the
     * same reason as periphery above. */
    int change_handlers_installed;
    /* Dummy-handler tranche 25 (macro/macros/compile/
     * compiler/compiling/dispatch). Separate readiness for
     * the same reason as periphery above. */
    int build_handlers_installed;
    /* Dummy-handler tranche 26 (token/tokens/scan/scanning/
     * enum/switch). Separate readiness for the same reason
     * as periphery above. */
    int lexical_handlers_installed;
    /* Dummy-handler tranche 27 (branch/noreturn/alignment/
     * pack/offset/scope). Separate readiness for the
     * same reason as periphery above. */
    int layout_handlers_installed;
    /* Dummy-handler tranche 28 (value/values/bitfield/
     * complex_numbers/flex_array/void_pointer). Separate
     * readiness for the same reason as periphery above. */
    int representation_handlers_installed;
    /* Dummy-handler tranche 29 (unused/must_check/format/
     * weak/path_hint/case_range). Separate readiness for
     * the same reason as periphery above. */
    int attribute_handlers_installed;
    /* Dummy-handler tranche 30 (module_manifest/feature_flag/
     * feature_flags/registry/capabilities/config). Separate
     * readiness for the same reason as periphery above. */
    int registry_handlers_installed;
    /* Dummy-handler tranche 31 (create/make/cleanup/organize/
     * run/construct). Separate readiness for the same reason
     * as periphery above. */
    int action_handlers_installed;
    /* Dummy-handler tranche 32 (send/receive/stream/i2p/
     * p2p/api). Separate readiness for the same reason
     * as periphery above. */
    int channel_handlers_installed;
    /* Dummy-handler tranche 33 (memset/consts/link/links/
     * compound/compounds). Separate readiness for the same
     * reason as periphery above. */
    int primitive_handlers_installed;
    /* Dummy-handler tranche 34 (x/x_y/x_y_z/x_y_z_t/
     * x_macro/token_paste). Separate readiness for the
     * same reason as periphery above. */
    int xmacro_handlers_installed;
    /* Dummy-handler tranche 35 (container/containers/
     * constructor/spine/jump/restrict). Separate readiness
     * for the same reason as periphery above. */
    int structure_handlers_installed;
    /* Dummy-handler tranche 36 (aspirations/creativity/
     * improve/reproduction/self_preservation/
     * resource_budget). Separate readiness for the same
     * reason as periphery above. */
    int growth_handlers_installed;
    /* Dummy-handler tranche 37 (self/logic/neural/
     * world_model/evaluator/propagation). Separate
     * readiness for the same reason as periphery above. */
    int model_handlers_installed;
    /* Dummy-handler tranche 38 (metaprogramming/programming/
     * evolve/adapt/test/void). Separate readiness for the
     * same reason as periphery above. */
    int metacode_handlers_installed;
    /* Dummy-handler tranche 39 (neuron/synapse/
     * nervous_system/drive/theory_of_mind/counter_factual).
     * Separate readiness for the same reason as periphery
     * above. */
    int substrate_handlers_installed;
    /* Regulation modules (homeostasis_regulation/watchdog_monitor).
     * Separate readiness for the same reason as periphery above. */
    int regulation_handlers_installed;
    /* Dummy-handler tranche 40 (cli/command/shell/terminal/
     * tui/autonomous). Separate readiness for the same
     * reason as periphery above. */
    int interface_handlers_installed;
    /* Dummy-handler tranche 41 (ai/confusion/mutation/
     * mutations/spawn/self_improvement_proposal). Separate
     * readiness for the same reason as periphery above. */
    int evolution_handlers_installed;
    /* Dummy-handler tranche 42 (code_generation/migration/
     * experiments/identity/metacognition/calibration).
     * Separate readiness for the same reason as periphery
     * above. */
    int integrity_handlers_installed;
    /* Dummy-handler tranche 43 (scheduler/router/reactor/
     * accumulators/modules/x_macros/tests). Separate
     * readiness for the same reason as periphery above. */
    int kernel_handlers_installed;
    /* Dummy-handler tranche 44 (knowledge/knowledge_graph/
     * learning/learn). Separate readiness for the same reason
     * as periphery above. With this tranche every declared
     * module has a real handler (281/281). */
    int knowledge_handlers_installed;
    /* Embodiment cluster (device_probe/embodiment_interface).
     * Separate readiness; installation claims no hardware. */
    int embodiment_handlers_installed;
    /* Environment/tool boundary handlers (environment_interface,
     * tool_use); separate readiness. */
    int environment_handlers_installed;
    /* Resource cluster (resource_governor/checked_allocation).
     * Separate readiness for the same reason as periphery. */
    int resource_handlers_installed;
    /* Active-learning cluster (active_learning/experiment_runner):
     * typed local commands, separate readiness as above. With
     * these installed every declared module has a real handler
     * (281/281). */
    int active_learning_handlers_installed;
    /* Fusion/selection cluster (perception_fusion/action_selection);
     * separate readiness, gates unset so selection abstains. */
    int fusion_selection_handlers_installed;
    /* Typed local goal command handler; separate from connected predicate. */
    int goal_handlers_installed;
    /* Stock-registration slices 1-4: the 64 necessary stock
     * modules adopted onto the node bus (generated descriptors
     * with typed TX IDs and observed TX reports,
     * stock handlers behind the shim). Separate readiness; the
     * live node count itself is node_bus_count(), measured. */
    int stock_nodes_adopted;
    /* Lane AG: self-assembly caller. Bonds formed from declared
     * routes (descriptor evidence); only STABLE bonds (tau=2
     * independent classes) are authoritative structure. Counts
     * measured from the assembly store at connect time. */
    int assembly_nodes;
    int assembly_bonds;
    int assembly_stable_bonds;
    unsigned assembly_yield_per_mille;
    /* Knowledge-base caller: self_map/self_model populated by
     * harness_connect from measured wiring (adopted stock nodes,
     * infra nodes, honest capability levels). Counts are measured
     * from the store, not asserted. world_model starts empty:
     * no fact is fabricated at wiring time. */
    int kb_populated;
    int kb_nodes;
    int kb_edges;
    int kb_capabilities;
    int errors;
} HarnessState;

/* Reset the wiring report and fabric topology. Call after module init. */
void harness_init(void);

/* Install handlers, subscriptions, and declared routes. Idempotent.
 * Returns 0 when all configured links are wired, -1 if any failed. */
int harness_connect(void);

/* Reinstall the sensor handler after a supervised module restart. */
int harness_restore_sensor_handler(void);

/* Milestone B: reinstall the cognition handler after a supervised
 * module restart (handler-only; there are no subscriptions to
 * rebuild). Sets the typed-observations readiness flag only on
 * verified success; on failure the flag is cleared and typed sending
 * stops, while the sensor timer keeps running. */
int harness_restore_cognition_handler(void);

/* Milestone B: whether the cognition handler is installed and
 * verified, i.e. whether sensors_run may send typed observations.
 * Deliberately separate from the connected predicate: a cognition
 * failure must never block the Milestone A sensor timer. */
int harness_cognition_observations_ready(void);

/* Arm/cancel the periodic sensor timer (reactor and interactive modes).
 * The interval is read from AGI_SENSOR_INTERVAL_MS, defaulting to
 * 1000 ms. */
int harness_start_periodic_sensors(void);
void harness_stop_periodic_sensors(void);
/* Arm/cancel the periodic bounded-agency wakeup (reactor and
 * interactive modes). */
int harness_start_periodic_agency(void);
void harness_stop_periodic_agency(void);

/* Production driver pump for interactive modes: fire due timers and
 * drain the kernel mailbox dispatch once (bounded by kernel_poll_once's
 * causal-round limit). Returns 0, or -1 when shutdown was requested. */
int harness_pump_once(void);

/* Stdin sensory adapter: post one interactive input line to the io
 * port as MSG_NOTIFY text (the declared system -> io route), pump
 * dispatch once, and verify the io handler stored exactly this line
 * as pending input for io_read. Returns 0 on verified delivery,
 * -1 on an empty/oversize line, missing io port, send failure, or
 * unverified delivery; the caller then falls back to direct input
 * handling and says so. This routes ingress through the message
 * path; perception itself is harness_post_text_observation below. */
int harness_post_stdin_line(const char* line);

/* io -> cognition route: post one non-command input line to the
 * cognition port as a typed TextObservation (MSG_OBSERVATION, the
 * declared io -> cognition route, sent from the io port), pump
 * dispatch once, and verify the cognition handler accepted and
 * perceived it exactly once. The mailbox drain's cognition_run
 * cycles once, as with sensor observations, so the caller must
 * not perceive, cycle, or tick agency again for this line.
 * Returns 0 on verified exactly-once perception; -1 on an
 * empty/oversize line (never truncated), missing ports/route,
 * send failure, or handler rejection — the caller then perceives
 * directly and says so. Either way the line is perceived once. */
int harness_post_text_observation(const char* line);

/* Wait for input readiness without letting the nervous system go
 * quiescent: while waiting, due timers fire and kernel messages are
 * dispatched through the real handler path, so sensors and bounded
 * agency keep running between keystrokes. The wait blocks until the
 * input is readable, the next timer deadline, a signal, or
 * max_wait_ms elapses (negative max_wait_ms waits indefinitely);
 * there is no periodic polling sweep.
 *
 * Returns 1 when input is readable (including EOF/error pending, so
 * the caller observes it via its normal read), 0 when max_wait_ms
 * elapsed or shutdown was requested, and -1 on an invalid descriptor
 * or wait failure. Messages enqueued by other producers while blocked
 * are dispatched at the next timer deadline or input event; the
 * interactive runtime has no producer threads, so no wakeup source
 * is missed today. */
int harness_wait_for_input(int input_fd, long max_wait_ms);

/* Read-only diagnostic snapshot of the most recent wiring attempt. */
const HarnessState* harness_state(void);

/* Self-assembly caller (lane AG): copy out live assembly stats.
 * Returns 0, or -1 before harness_init / on NULL. */
int harness_assembly_stats(AssemblyStats* out);

/* True only when the named bond is STABLE (authoritative). */
int harness_assembly_bond_authoritative(const char* a, const char* b);

/* Record one observed exchange outcome between bonded modules.
 * Success contributes the EXCHANGE corroboration class; failure
 * weakens (and may dissolve) the bond. Returns 0, or -1 when the
 * bond does not exist: exchange evidence never conjures a bond. */
int harness_assembly_record_exchange(const char* a, const char* b,
                                     int success);

/* Read-only live assembly store for measured emergence/yield
 * (lane AY); NULL before the assembly caller is ready. Callers
 * must not mutate through this pointer. */
const Assembly* harness_assembly(void);
/* The harness-owned unified knowledge base (self_map/self_model/
 * world_model), populated during harness_connect. Read-only for
 * callers; NULL before harness_init. */
const KnowledgeBase* harness_knowledge_base(void);

#endif
