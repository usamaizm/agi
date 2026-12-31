#ifndef PRODUCTION_CALLERS_H
#define PRODUCTION_CALLERS_H

/*
 * production_callers — Lane AI: production callers for slices that
 * landed caller-less (knowledge_base, goal_record, rsi_loop,
 * platonic, spatial_map, diagnostics, health_monitor). Called from
 * main.c one-shot commands:
 *   self          -> self_map/self_model built from live registry+bus
 *   goals         -> canonical goal records (goal_record migration)
 *   rsi status / rsi propose ... -> proposal-loop record keeping
 *   platonic check -> synthetic-anchor alignment self-check
 *   spatial observe/query -> explicit cell evidence / honest abstention
 *   health -> in-process component heartbeat + diagnostics record
 *
 * Honest limits: this wires callers, it does not deepen the slices.
 * The knowledge base is rebuilt per invocation from compiled-in
 * facts (no persistence, no world facts invented); RSI proposals
 * are recorded in-process only and promotion integrates no code;
 * the platonic check uses synthetic anchors, no external model
 * spaces; knowledge promotion stays undecided (PROPOSED only).
 */

#include "adapter_registry.h"
#include "episodic_memory.h"
#include "goal_record.h"
#include "memory_consolidation.h"
#include "world_model.h"
#include "knowledge_base.h"
#include "diagnostics.h"
#include "health_monitor.h"
#include "rsi_loop.h"
#include "spatial_map.h"
#include <stddef.h>
#include "sensor_grounding.h"
#include "active_learning.h"
#include "experiment_runner.h"

/* Build self_map (compiled modules present, tier unknown — the
 * keystone audit is not compiled in, so no tier is claimed) plus
 * infra nodes, and self_model capabilities at honest levels.
 * Returns 0, or -1 fail-closed. */
int production_callers_build_self_knowledge(KnowledgeBase* kb);

/* Testable core: explicit module names and adopted-node count. */
int production_callers_build_self_knowledge_from(
    KnowledgeBase* kb, const char* const* module_names, int module_count,
    int adopted_nodes);

/* Canonical goals from the live stores. Returns 0 or -1. */
int production_callers_canonical_goals(const Cognition* cognition,
                                       GoalRecordSet* out);

/* Process-lifetime RSI loop (record-keeping only). */
RsiLoop* production_callers_rsi_loop(void);

/* Consolidate the live episodic store at tick `now` (seconds).
 * Report only: candidates are PROPOSED, tombstones are reported,
 * nothing is deleted, written to knowledge, or persisted by this
 * caller. Policy: support>=2 from >=2 distinct sources, mean
 * effective significance >=300 milli, Jaccard >=600 milli,
 * half-life 86400 ticks, forget below 100 milli after 86400.
 * Malformed episodes fail closed (-1, *out untouched by the
 * engine). Empty store yields an exact zero report. */
int production_callers_consolidate_episodes(
    const EpisodicMemoryState* em, int64_t now, McReport* out);

/* Build a world model from live cognition relations and register
 * direct `causes` predictions for focus. Entities/relations are
 * copied exactly (strength as confidence); duplicates from the
 * live store are skipped, malformed records fail closed.
 * Returns 0 with *registered >= 0 (0 = abstain: focus observed
 * but no direct causes relation), or -1 (focus unobserved or
 * invalid). Predictions are records, never observed facts. */
int production_callers_world_predict(const Cognition* cognition,
                                     const char* focus,
                                     WorldModelState* wm,
                                     int* registered);
/* Lane AW: sample the real built-in sensors (port_queue_depth,
 * process_rss_kb, port_drops_total) through the conditioning
 * pipeline and ground each fresh reading as a PROPOSED world_model
 * fact in kb (kb is not reset; facts append). A sensor that is
 * missing or whose reading is rejected by conditioning is counted
 * in *unavailable and grounds nothing — its stale last value is
 * never grounded. Returns 0, or -1 on bad input. */
int production_callers_ground_builtin_sensors(
    KnowledgeBase* kb, SensorGroundingCounters* totals,
    int* unavailable);

/* Semantic typed-TX pair caller: sample the same built-ins and
 * publish each fresh reading as a semantic observation frame
 * from the adopted "sensors" node to "world_model", which
 * validates and grounds it PROPOSED in the harness knowledge
 * base on kernel poll. Missing/rejected readings and bus
 * refusals count in *unavailable and publish nothing. */
int production_callers_publish_semantic_observations(
    int* published, int* unavailable);

/* Synthetic rotated-anchor alignment check. On success writes
 * mean/min anchor cosine. Returns 0 or -1. */
int production_callers_platonic_selfcheck(double* mean_cosine,
                                          double* min_cosine);

/* Spatial caller: explicit caller-supplied cell evidence only; no
 * sensor/device observation is invented and nothing is persisted.
 * Query returns 0 for occupied/free, 1 when abstaining because the
 * cell is unknown (unknown is not free), and -1 fail-closed. */
SpatialGrid* production_callers_spatial_grid(void);
int production_callers_spatial_observe(SpatialGrid* grid, SpatialCell cell,
                                       int log_odds_delta_q,
                                       SpatialOccupancy* occupancy);
int production_callers_spatial_query(const SpatialGrid* grid,
                                     SpatialCell cell,
                                     SpatialOccupancy* occupancy);

typedef struct {
    size_t components;
    size_t healthy;
    size_t stale_or_failed;
    size_t diagnostics_records;
    uint64_t diagnostics_dropped;
    DiagnosticsSeverity latest_severity;
    int latest_code;
} ProductionHealthReport;

/* Diagnostics/health caller for components observed executing in
 * this process. Registers cognition/io/harness, heartbeats them at
 * now_ms, evaluates at now_ms, and records the outcome in bounded
 * diagnostics. This proves in-process execution at call time only;
 * it does not claim device, service, or long-running health. */
int production_callers_health_report(uint64_t now_ms,
                                     ProductionHealthReport* report);
/* Capability bit for adapters that deliver operator input. */
#define PRODUCTION_CALLERS_CAP_INPUT 1u
#define PRODUCTION_CALLERS_ADAPTER_STDIN "stdin_sensory"
/* Build the built-in adapter registry: exactly one real adapter,
 * the stdin sensory adapter, whose invoke function is supplied by
 * main.c (it wraps harness_post_stdin_line). Desktop/browser and
 * background adapters are not registered because they do not
 * exist. Returns 0, or -1 fail-closed. */
int production_callers_build_adapter_registry(AdapterRegistry* registry,
                                              AdapterInvokeFn stdin_invoke,
                                              void* context);
/* SHA-256 digest ("sha256:<hex>") of a module-name listing, one
 * name per line. Testable core; names/count explicit. */
int production_callers_registry_digest_from(const char* const* names,
                                            int count, char* out,
                                            size_t out_capacity);
/* Register the listing digest as an artifact and verify it
 * against an independently recomputed digest. This exercises the
 * integrity store in production; with no stored reference digest
 * it proves consistency, not authenticity. On success the digest
 * is copied to digest_out when non-NULL. Returns 0 or -1. */
int production_callers_check_registry_integrity_from(
    const char* const* names, int count, char* digest_out,
    size_t digest_capacity);
int production_callers_check_registry_integrity(char* digest_out,
                                                size_t digest_capacity);
/* Rank interface modes (one_shot_cli, reactor_run, desktop,
 * background_service) on the single measured criterion
 * "implemented". Desktop/background are measured 0 (not
 * implemented); one-shot/reactor availability is supplied by the
 * caller. Returns 0 with the recommendation, or -1 abstaining
 * when no mode is implemented (best score 0). */
int production_callers_recommend_interface(int one_shot_implemented,
                                           int reactor_implemented,
                                           char* name_out,
                                           size_t name_capacity,
                                           double* score_out);
/* Active-learning + experiment-runner production caller.
 * Seeds candidates from PROPOSED/DISPUTED KG assertions, commits
 * to the named triple (added at belief 0.5 if not seeded), then
 * runs a pre-registered experiment (min=max=len(outcomes),
 * threshold 0.5) over caller-observed trial outcomes given as a
 * '0'/'1' string. Supported/refuted writes one PROPOSED assertion
 * via experiment_runner; inconclusive abstains and writes none.
 * Nothing is accepted or promoted. Outcomes are caller-supplied
 * observations, never invented here. Returns 0, or -1 fail-closed
 * with *out zeroed. */
typedef struct {
    int seeded;
    int candidate_id;
    int run_id;
    int verdict; /* ExperimentRunnerVerdict */
    int trials;
    int successes;
    int abstained;
    uint64_t assertion_id;
    float posterior;
    float wilson_low;
    float wilson_high;
    float belief_after;
} ProductionCallersExperimentReport;

int production_callers_run_active_experiment(
    const char* subject, const char* predicate, const char* object,
    const char* outcomes, ProductionCallersExperimentReport* out);

#endif
