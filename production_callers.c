#include "production_callers.h"

#include <math.h>
#include <string.h>

#include "artifact_integrity.h"
#include "decision_engine.h"
#include "module_registry.h"
#include "sha256.h"
#include "node_bus.h"
#include "semantic_tx_observation.h"
#include "platonic.h"
#include "sensors.h"

int production_callers_build_self_knowledge(KnowledgeBase* kb) {
    return production_callers_build_self_knowledge_from(
        kb, module_port_names, MOD_COUNT, node_bus_adopted_count());
}

int production_callers_build_self_knowledge_from(
    KnowledgeBase* kb, const char* const* module_names, int module_count,
    int adopted_nodes) {
    if (!kb || !module_names || module_count < 0) return -1;
    kb_init(kb);
    for (int i = 0; i < module_count; ++i) {
        if (kb_map_add_node(kb, module_names[i], KB_NODE_MODULE,
                            KB_TIER_UNKNOWN, KB_PRESENCE_PRESENT) != KB_OK)
            return -1;
    }
    static const char* const infra[] = {
        "node_bus", "knowledge_base", "platonic", "rsi_loop",
        "goal_record", "spatial_map", "diagnostics",
        "health_monitor", "production_callers"
    };
    for (size_t i = 0; i < sizeof(infra) / sizeof(infra[0]); ++i) {
        if (kb_map_add_node(kb, infra[i], KB_NODE_INFRA,
                            KB_TIER_UNKNOWN, KB_PRESENCE_PRESENT) != KB_OK)
            return -1;
    }
    for (size_t i = 0; i < sizeof(infra) / sizeof(infra[0]); ++i) {
        if (strcmp(infra[i], "production_callers") == 0) continue;
        if (kb_map_add_edge(kb, "production_callers", infra[i],
                            "calls", 0) != KB_OK)
            return -1;
    }

    int adopted = adopted_nodes;
    if (adopted < 0) adopted = 0;
    if (kb_model_set_capability(
            kb, "node-bus-adoption",
            adopted > 0 ? KB_CAP_VERIFIED : KB_CAP_UNKNOWN,
            "stock slices 1-4 typed TX observed; dynload substrate "
            "present, no production caller",
            (uint32_t)adopted) != KB_OK)
        return -1;
    if (kb_model_set_capability(
            kb, "rsi-proposal-recording", KB_CAP_CLAIMED,
            "records decisions in-process; promotion integrates no code",
            0) != KB_OK)
        return -1;
    if (kb_model_set_capability(
            kb, "platonic-alignment", KB_CAP_CLAIMED,
            "synthetic anchors only; no external model spaces wired",
            0) != KB_OK)
        return -1;
    if (kb_model_set_capability(
            kb, "knowledge-promotion", KB_CAP_ABSENT,
            "teach/import enter PROPOSED only; promotion undecided",
            0) != KB_OK)
        return -1;
    return 0;
}

int production_callers_canonical_goals(const Cognition* cognition,
                                       GoalRecordSet* out) {
    if (!out) return -1;
    return goal_record_migrate_live(cognition, out);
}

RsiLoop* production_callers_rsi_loop(void) {
    static RsiLoop loop;
    static int ready = 0;
    if (!ready) {
        rsi_loop_init(&loop);
        ready = 1;
    }
    return &loop;
}

int production_callers_platonic_selfcheck(double* mean_cosine,
                                          double* min_cosine) {
    if (!mean_cosine || !min_cosine) return -1;
    /* Synthetic dim-4 spaces: dst is src rotated in the (0,1) plane
     * by a fixed angle, anchors are the basis vectors. This checks
     * the alignment machinery end to end; it is not evidence about
     * any real embedding space. */
    PlatonicSpace src, dst;
    if (platonic_space_init(&src, 4) != PLATONIC_OK ||
        platonic_space_init(&dst, 4) != PLATONIC_OK)
        return -1;
    const double c = 0.6, s = 0.8; /* 3-4-5 rotation, exact-ish */
    const char* keys[4] = {"a", "b", "c", "d"};
    for (int i = 0; i < 4; ++i) {
        double v[4] = {0, 0, 0, 0};
        double w[4] = {0, 0, 0, 0};
        v[i] = 1.0;
        w[0] = c * v[0] - s * v[1];
        w[1] = s * v[0] + c * v[1];
        w[2] = v[2];
        w[3] = v[3];
        if (platonic_put(&src, keys[i], v) != PLATONIC_OK ||
            platonic_put(&dst, keys[i], w) != PLATONIC_OK)
            return -1;
    }
    PlatonicAlignment alignment;
    PlatonicQuality quality;
    if (platonic_align(&src, &dst, keys, 4, &alignment, &quality) !=
        PLATONIC_OK)
        return -1;
    *mean_cosine = quality.mean_cosine;
    *min_cosine = quality.min_cosine;
    return 0;
}

SpatialGrid* production_callers_spatial_grid(void) {
    static SpatialGrid grid;
    static int ready = 0;
    if (!ready) {
        spatial_map_grid_init(&grid);
        ready = 1;
    }
    return &grid;
}

int production_callers_spatial_observe(SpatialGrid* grid, SpatialCell cell,
                                       int log_odds_delta_q,
                                       SpatialOccupancy* occupancy) {
    if (!grid || !occupancy) return -1;
    if (spatial_map_grid_observe(grid, cell, log_odds_delta_q, 0) !=
        SPATIAL_OK)
        return -1;
    *occupancy = spatial_map_grid_classify(grid, cell);
    return 0;
}

int production_callers_spatial_query(const SpatialGrid* grid,
                                     SpatialCell cell,
                                     SpatialOccupancy* occupancy) {
    if (!grid || !occupancy) return -1;
    uint64_t morton = 0;
    if (spatial_map_morton_encode(cell, &morton) != SPATIAL_OK) return -1;
    *occupancy = spatial_map_grid_classify(grid, cell);
    return *occupancy == SPATIAL_UNKNOWN ? 1 : 0;
}

int production_callers_health_report(uint64_t now_ms,
                                     ProductionHealthReport* report) {
    if (!report || now_ms == 0) return -1;
    static const char* const components[] = {"cognition", "io", "harness"};
    HealthMonitor monitor;
    DiagnosticsState diagnostics;
    health_monitor_init(&monitor);
    diagnostics_init(&diagnostics);
    for (size_t i = 0; i < sizeof(components) / sizeof(components[0]); ++i) {
        if (health_monitor_register(&monitor, components[i], 5000) < 0 ||
            !health_monitor_heartbeat(&monitor, components[i], now_ms))
            return -1;
    }
    size_t stale = health_monitor_evaluate(&monitor, now_ms);
    size_t healthy = 0;
    for (size_t i = 0; i < sizeof(components) / sizeof(components[0]); ++i) {
        const HealthComponent* component =
            health_monitor_get(&monitor, components[i]);
        if (!component) return -1;
        if (component->status == HEALTHY) healthy++;
    }
    DiagnosticsSeverity severity =
        stale == 0 ? DIAGNOSTICS_INFO : DIAGNOSTICS_WARNING;
    int code = stale == 0 ? 0 : 1;
    if (diagnostics_record(&diagnostics, severity, code,
                           stale == 0 ? "in-process components observed"
                                      : "in-process component stale") != 0)
        return -1;
    DiagnosticRecord latest;
    if (diagnostics_get(&diagnostics, diagnostics_count(&diagnostics) - 1,
                        &latest) != 0)
        return -1;
    report->components = monitor.count;
    report->healthy = healthy;
    report->stale_or_failed = stale;
    report->diagnostics_records = diagnostics_count(&diagnostics);
    report->diagnostics_dropped = diagnostics_dropped(&diagnostics);
    report->latest_severity = latest.severity;
    report->latest_code = latest.code;
    return 0;
}

int production_callers_build_adapter_registry(AdapterRegistry* registry,
                                              AdapterInvokeFn stdin_invoke,
                                              void* context) {
    if (!registry || !stdin_invoke) return -1;
    adapter_registry_init(registry);
    if (!adapter_registry_register(registry,
                                   PRODUCTION_CALLERS_ADAPTER_STDIN,
                                   PRODUCTION_CALLERS_CAP_INPUT,
                                   stdin_invoke, context))
        return -1;
    return 0;
}
int production_callers_registry_digest_from(const char* const* names,
                                            int count, char* out,
                                            size_t out_capacity) {
    if (!names || count < 0 || !out || out_capacity < 72) return -1;
    Sha256Ctx ctx;
    sha256_init(&ctx);
    for (int i = 0; i < count; ++i) {
        if (!names[i]) return -1;
        sha256_update(&ctx, (const unsigned char*)names[i],
                      strlen(names[i]));
        sha256_update(&ctx, (const unsigned char*)"\n", 1);
    }
    unsigned char digest[SHA256_DIGEST_LEN];
    sha256_final(&ctx, digest);
    static const char hex[] = "0123456789abcdef";
    memcpy(out, "sha256:", 7);
    for (size_t i = 0; i < SHA256_DIGEST_LEN; ++i) {
        out[7 + 2 * i] = hex[digest[i] >> 4];
        out[8 + 2 * i] = hex[digest[i] & 0x0f];
    }
    out[71] = '\0';
    return 0;
}
int production_callers_check_registry_integrity_from(
    const char* const* names, int count, char* digest_out,
    size_t digest_capacity) {
    char registered[72];
    char recomputed[72];
    if (production_callers_registry_digest_from(names, count, registered,
                                                sizeof(registered)) != 0)
        return -1;
    ArtifactIntegrity store;
    artifact_integrity_init(&store);
    uint32_t id = artifact_integrity_register(
        &store, "compiled_module_registry", registered);
    if (id == 0) return -1;
    if (production_callers_registry_digest_from(names, count, recomputed,
                                                sizeof(recomputed)) != 0)
        return -1;
    if (!artifact_integrity_verify(&store, id, recomputed)) return -1;
    if (digest_out) {
        if (digest_capacity < sizeof(registered)) return -1;
        memcpy(digest_out, registered, sizeof(registered));
    }
    return 0;
}
int production_callers_check_registry_integrity(char* digest_out,
                                                size_t digest_capacity) {
    return production_callers_check_registry_integrity_from(
        module_port_names, MOD_COUNT, digest_out, digest_capacity);
}
int production_callers_recommend_interface(int one_shot_implemented,
                                           int reactor_implemented,
                                           char* name_out,
                                           size_t name_capacity,
                                           double* score_out) {
    if (!name_out || name_capacity == 0 || !score_out) return -1;
    DecisionProblem problem;
    decision_problem_init(&problem);
    int implemented = decision_add_criterion(&problem, "implemented", 1.0);
    if (implemented < 0) return -1;
    /* Measured availability only: desktop and background service
     * modes are not implemented (doctor reports them unavailable),
     * so they score a supplied 0 rather than being omitted. */
    const struct { const char* name; double value; } modes[] = {
        {"one_shot_cli", one_shot_implemented ? 1.0 : 0.0},
        {"reactor_run", reactor_implemented ? 1.0 : 0.0},
        {"desktop", 0.0},
        {"background_service", 0.0},
    };
    for (size_t i = 0; i < sizeof(modes) / sizeof(modes[0]); ++i) {
        uint32_t id = decision_add_candidate(&problem, modes[i].name);
        if (id == 0 ||
            !decision_set_value(&problem, id, (size_t)implemented,
                                modes[i].value))
            return -1;
    }
    DecisionResult best;
    if (!decision_recommend(&problem, &best)) return -1;
    /* Abstain rather than recommend an unimplemented mode. */
    if (best.score <= 0.0) return -1;
    const char* name = NULL;
    for (size_t i = 0; i < problem.candidate_count; ++i) {
        if (problem.candidates[i].id == best.candidate_id)
            name = problem.candidates[i].name;
    }
    if (!name || strlen(name) + 1 > name_capacity) return -1;
    memcpy(name_out, name, strlen(name) + 1);
    *score_out = best.score;
    return 0;
}

int production_callers_consolidate_episodes(
    const EpisodicMemoryState* em, int64_t now, McReport* out) {
    if (!em || !out || em->episode_count < 0 ||
        em->episode_count > EPISODIC_MEMORY_MAX_EPISODES)
        return -1;
    static McEpisode episodes[EPISODIC_MEMORY_MAX_EPISODES];
    for (int i = 0; i < em->episode_count; ++i) {
        const EpisodicMemoryEntry* e = &em->episodes[i];
        if (e->id <= 0 || e->source[0] == '\0' || e->event[0] == '\0' ||
            !isfinite(e->significance) || e->significance < 0.0f ||
            e->significance > 1.0f || e->recall_count < 0 ||
            (int64_t)e->timestamp > now)
            return -1;
        McEpisode* m = &episodes[i];
        memset(m, 0, sizeof(*m));
        m->id = (uint32_t)e->id;
        memcpy(m->source, e->source, sizeof(m->source));
        memcpy(m->text, e->event, sizeof(m->text));
        m->significance_milli = (int)(e->significance * 1000.0f + 0.5f);
        m->recall_count = e->recall_count;
        m->timestamp = (int64_t)e->timestamp;
    }
    static const McPolicy policy = {2, 2, 300, 600, 86400, 100, 86400};
    return mc_consolidate(episodes, em->episode_count, now, &policy,
                          out) == MC_OK ? 0 : -1;
}

int production_callers_world_predict(const Cognition* cognition,
                                     const char* focus,
                                     WorldModelState* wm,
                                     int* registered) {
    if (!cognition || !focus || !focus[0] || !wm || !registered ||
        cognition->relation_count < 0 ||
        cognition->relation_count > MAX_RELATIONS)
        return -1;
    memset(wm, 0, sizeof(*wm));
    for (int i = 0; i < cognition->relation_count; ++i) {
        const Relation* r = &cognition->relations[i];
        if (!r->from[0] || !r->to[0] || !r->type[0] ||
            !isfinite(r->strength) || r->strength < 0.0f ||
            r->strength > 1.0f)
            return -1;
        if (!world_model_find_entity(wm, r->from) &&
            world_model_observe_entity(wm, r->from, "relation-endpoint",
                                       r->strength) < 0)
            return -1;
        if (!world_model_find_entity(wm, r->to) &&
            world_model_observe_entity(wm, r->to, "relation-endpoint",
                                       r->strength) < 0)
            return -1;
        /* Duplicate live relations are skipped, not double-counted. */
        int duplicate = 0;
        for (int j = 0; j < wm->relation_count; ++j) {
            const WorldRelation* w = &wm->relations[j];
            if (strcmp(w->from, r->from) == 0 &&
                strcmp(w->relation, r->type) == 0 &&
                strcmp(w->to, r->to) == 0)
                duplicate = 1;
        }
        if (!duplicate &&
            world_model_add_relation(wm, r->from, r->type, r->to,
                                     r->strength) < 0)
            return -1;
    }
    int n = world_model_predict(wm, focus);
    if (n < 0) return -1;
    *registered = n;
    return 0;
}

static const SensorGroundingBinding builtin_bindings[] = {
    {"port_queue_depth", "message_bus", "queue_depth", "messages"},
    {"process_rss_kb", "process", "resident_set_size", "os_units"},
    {"port_drops_total", "message_bus", "dropped_messages",
     "messages"},
};
#define BUILTIN_BINDING_COUNT \
    (sizeof(builtin_bindings) / sizeof(builtin_bindings[0]))

/* Sample one built-in through conditioning. Returns 0 with a
 * fresh observation, -1 when missing/rejected (stale last value
 * is never returned). */
static int sample_builtin(size_t i, Observation* obs) {
    int id = sensor_id_by_name(builtin_bindings[i].sensor_name);
    float value = 0.0f, precision = 0.0f;
    int64_t measured_ms = 0;
    if (id < 0 ||
        sensor_read(id, &value, &measured_ms, &precision) != AGI_OK) {
        return -1;
    }
    memset(obs, 0, sizeof(*obs));
    obs->magic = OBSERVATION_MAGIC;
    obs->seq = 0; /* unsequenced: direct read, not the bus stream */
    obs->measured_ms = measured_ms;
    memcpy(obs->source, builtin_bindings[i].sensor_name,
           strlen(builtin_bindings[i].sensor_name) + 1);
    obs->sensor_id = id;
    obs->modality = OBS_SENSOR;
    obs->value = value;
    obs->precision = precision;
    return 0;
}

int production_callers_ground_builtin_sensors(
    KnowledgeBase* kb, SensorGroundingCounters* totals,
    int* unavailable) {
    if (!kb || !totals || !unavailable) return -1;
    memset(totals, 0, sizeof(*totals));
    *unavailable = 0;
    for (size_t i = 0; i < BUILTIN_BINDING_COUNT; i++) {
        Observation obs;
        if (sample_builtin(i, &obs) != 0) {
            (*unavailable)++;
            continue;
        }
        const SensorGroundingBinding* bindings = builtin_bindings;
        SensorGroundingState state;
        sensor_grounding_state_init(&state);
        (void)sensor_grounding_ground(kb, &state, &bindings[i], &obs,
                                      NULL);
        totals->grounded += state.counters.grounded;
        totals->duplicates += state.counters.duplicates;
        totals->rejected_invalid += state.counters.rejected_invalid;
        totals->rejected_stale += state.counters.rejected_stale;
        totals->rejected_conflict += state.counters.rejected_conflict;
    }
    return 0;
}

int production_callers_publish_semantic_observations(
    int* published, int* unavailable) {
    if (!published || !unavailable) return -1;
    *published = 0;
    *unavailable = 0;
    for (size_t i = 0; i < BUILTIN_BINDING_COUNT; i++) {
        Observation obs;
        if (sample_builtin(i, &obs) != 0) {
            (*unavailable)++;
            continue;
        }
        if (semantic_tx_observation_publish(&builtin_bindings[i],
                                            &obs) == 0) {
            (*published)++;
        } else {
            (*unavailable)++;
        }
    }
    return 0;
}

int production_callers_run_active_experiment(
    const char* subject, const char* predicate, const char* object,
    const char* outcomes, ProductionCallersExperimentReport* out) {
    if (!out) return -1;
    memset(out, 0, sizeof(*out));
    if (!subject || !predicate || !object || !outcomes) return -1;
    size_t n = strlen(outcomes);
    if (n == 0 || n > 1000) return -1;
    for (size_t i = 0; i < n; ++i)
        if (outcomes[i] != '0' && outcomes[i] != '1') return -1;
    if (strlen(predicate) > 27) return -1; /* room for NOT twin */

    static ActiveLearningState al;
    static ExperimentRunnerState runner;
    static ExperimentsState ledger;
    active_learning_init(&al);
    experiment_runner_init(&runner);
    experiments_init(&ledger);

    int seeded = active_learning_seed_from_knowledge_graph(&al, 16, 1.0f, 1.0f);
    if (seeded < 0) return -1;
    out->seeded = seeded;

    int candidate_id = 0;
    for (int i = 0; i < al.candidate_count; ++i) {
        const ActiveLearningCandidate* c = &al.candidates[i];
        if (c->status == ACTIVE_LEARNING_OPEN &&
            strcmp(c->subject, subject) == 0 &&
            strcmp(c->predicate, predicate) == 0 &&
            strcmp(c->object, object) == 0) {
            candidate_id = c->id;
            break;
        }
    }
    if (candidate_id == 0) {
        candidate_id = active_learning_add_candidate(
            &al, subject, predicate, object, 0.5f, 1.0f, 1.0f);
        if (candidate_id <= 0) return -1;
    }
    out->candidate_id = candidate_id;

    int run_id = experiment_runner_propose_from_candidate(
        &runner, &al, candidate_id, "active-experiment", "caller-observed",
        (int)n, (int)n, 0.5f);
    if (run_id <= 0) return -1;
    out->run_id = run_id;
    if (experiment_runner_attach_ledger(&runner, run_id, &ledger, 0.5f) != 0)
        return -1;
    if (experiment_runner_start(&runner, run_id) != 0) return -1;
    for (size_t i = 0; i < n; ++i) {
        if (experiment_runner_record_trial(&runner, run_id,
                                           outcomes[i] == '1') != 0)
            return -1;
    }
    if (experiment_runner_conclude(&runner, run_id, &ledger, &al) != 0)
        return -1;
    const ExperimentRun* run = experiment_runner_get(&runner, run_id);
    const ActiveLearningCandidate* cand =
        active_learning_get(&al, candidate_id);
    if (!run || !cand) return -1;
    out->verdict = (int)run->verdict;
    out->trials = run->trials;
    out->successes = run->successes;
    out->abstained = run->verdict == EXPERIMENT_RUNNER_INCONCLUSIVE;
    out->assertion_id = run->assertion_id;
    out->posterior = run->posterior;
    out->wilson_low = run->wilson_low;
    out->wilson_high = run->wilson_high;
    out->belief_after = cand->belief;
    return 0;
}
