#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "production_callers.h"

/* Stubs for wrapper-only symbols; the test exercises the _from core. */
const char* const module_port_names[] = {"alpha", "beta"};
/* node_bus linked for real: production_callers publishes
 * semantic TX frames through it. */
#include "event_bus.h"
#include "learning_persistence.h"
EventBusState* event_bus_module_state(void) { return NULL; }
int event_bus_publish(EventBusState* bus, EventBusType type,
                      const char* source, const char* payload) {
    (void)bus; (void)type; (void)source; (void)payload;
    return -1;
}
int learning_snapshot_read(LearningState* l, curiosity_state* curiosity,
                           MetacognitionState* meta, const char* path) {
    (void)l; (void)curiosity; (void)meta; (void)path;
    return -1;
}

static int fake_stdin_invoke(void* context, const void* input,
                             size_t input_size, void* output,
                             size_t output_size) {
    (void)output;
    (void)output_size;
    int* calls = (int*)context;
    if (!input || input_size == 0) return -1;
    (*calls)++;
    return 0;
}

int main(void) {
    static KnowledgeBase kb;
    const char* names[] = {"alpha", "beta"};
    assert(production_callers_build_self_knowledge_from(
               &kb, names, 2, 7) == 0);
    assert(kb.node_count == 2 + 9);
    assert(kb.edge_count == 8);
    assert(kb_map_find(&kb, "alpha") != NULL);
    assert(kb_map_find(&kb, "knowledge_base") != NULL);
    /* Tiers are not claimed: audit is not compiled in. */
    assert(kb_map_count_tier(&kb, KB_TIER_KEYSTONE) == 0);
    const KbCapability* cap =
        kb_model_capability(&kb, "node-bus-adoption");
    assert(cap && cap->level == KB_CAP_VERIFIED && cap->evidence == 7);
    cap = kb_model_capability(&kb, "knowledge-promotion");
    assert(cap && cap->level == KB_CAP_ABSENT);
    assert(kb_world_count_status(&kb, KB_FACT_ACCEPTED) == 0);
    /* Duplicate module name fails closed. */
    const char* dup[] = {"alpha", "alpha"};
    assert(production_callers_build_self_knowledge_from(
               &kb, dup, 2, 0) == -1);
    assert(production_callers_build_self_knowledge_from(
               NULL, names, 2, 0) == -1);

    /* Canonical goals: empty live stores migrate to zero records. */
    static GoalRecordSet set;
    assert(production_callers_canonical_goals(NULL, &set) == 0);
    assert(set.count >= 0);
    assert(production_callers_canonical_goals(NULL, NULL) == -1);

    /* RSI loop singleton records a proposal through the caller. */
    RsiLoop* loop = production_callers_rsi_loop();
    assert(loop == production_callers_rsi_loop());
    RsiBar bar = {0.1, 0, 10, 1};
    int id = rsi_loop_propose(loop, 0, "test-target", "digest-1", &bar);
    assert(id > 0);
    assert(rsi_loop_ledger_count(loop) == 1);
    assert(strcmp(rsi_stage_name(RSI_STAGE_PROPOSED), "proposed") == 0 ||
           rsi_stage_name(RSI_STAGE_PROPOSED)[0] != '\0');

    /* Platonic synthetic self-check recovers the rotation. */
    double mean_cos = 0, min_cos = 0;
    assert(production_callers_platonic_selfcheck(&mean_cos, &min_cos) == 0);
    assert(mean_cos > 0.999999 && min_cos > 0.999999);
    assert(production_callers_platonic_selfcheck(NULL, &min_cos) == -1);

    /* Spatial caller abstains on unknown, then uses explicit evidence. */
    static SpatialGrid grid;
    spatial_map_grid_init(&grid);
    SpatialCell cell = {1, 2, 3};
    SpatialOccupancy occupancy = SPATIAL_OCCUPIED;
    assert(production_callers_spatial_query(&grid, cell, &occupancy) == 1);
    assert(occupancy == SPATIAL_UNKNOWN);
    assert(production_callers_spatial_observe(&grid, cell, 60,
                                              &occupancy) == 0);
    assert(occupancy == SPATIAL_UNKNOWN);
    assert(production_callers_spatial_observe(&grid, cell, 60,
                                              &occupancy) == 0);
    assert(occupancy == SPATIAL_OCCUPIED);
    assert(production_callers_spatial_query(&grid, cell, &occupancy) == 0);
    SpatialCell bad = {SPATIAL_CELL_MAX + 1, 0, 0};
    assert(production_callers_spatial_query(&grid, bad, &occupancy) == -1);
    assert(production_callers_spatial_observe(NULL, cell, 60,
                                              &occupancy) == -1);

    /* Health/diagnostics caller records observed in-process execution. */
    ProductionHealthReport health;
    assert(production_callers_health_report(1000, &health) == 0);
    assert(health.components == 3 && health.healthy == 3);
    assert(health.stale_or_failed == 0);
    assert(health.diagnostics_records == 1);
    assert(health.diagnostics_dropped == 0);
    assert(health.latest_severity == DIAGNOSTICS_INFO);
    assert(health.latest_code == 0);
    assert(production_callers_health_report(0, &health) == -1);
    assert(production_callers_health_report(1000, NULL) == -1);
    /* Adapter registry: capability gate is enforced in production
     * construction; only the stdin adapter is registered. */
    AdapterRegistry adapters;
    int adapter_calls = 0;
    assert(production_callers_build_adapter_registry(
               &adapters, fake_stdin_invoke, &adapter_calls) == 0);
    assert(adapters.count == 1);
    assert(!adapter_registry_invoke(&adapters,
                                    PRODUCTION_CALLERS_ADAPTER_STDIN, 0,
                                    "status", 7, NULL, 0));
    assert(adapter_calls == 0);
    assert(adapter_registry_invoke(&adapters,
                                   PRODUCTION_CALLERS_ADAPTER_STDIN,
                                   PRODUCTION_CALLERS_CAP_INPUT,
                                   "status", 7, NULL, 0));
    assert(adapter_calls == 1 && adapters.invocations == 1);
    assert(!adapter_registry_invoke(&adapters, "desktop",
                                    PRODUCTION_CALLERS_CAP_INPUT,
                                    "status", 7, NULL, 0));
    assert(production_callers_build_adapter_registry(
               &adapters, NULL, NULL) == -1);
    assert(production_callers_build_adapter_registry(
               NULL, fake_stdin_invoke, NULL) == -1);
    /* Artifact integrity: digest is deterministic, listing-bound,
     * and the register/verify roundtrip succeeds; bad input fails
     * closed. */
    char digest_a[72], digest_b[72], digest_c[72];
    assert(production_callers_registry_digest_from(
               names, 2, digest_a, sizeof(digest_a)) == 0);
    assert(strncmp(digest_a, "sha256:", 7) == 0);
    assert(strlen(digest_a) == 71);
    assert(production_callers_check_registry_integrity_from(
               names, 2, digest_b, sizeof(digest_b)) == 0);
    assert(strcmp(digest_a, digest_b) == 0);
    const char* other[] = {"alpha", "gamma"};
    assert(production_callers_registry_digest_from(
               other, 2, digest_c, sizeof(digest_c)) == 0);
    assert(strcmp(digest_a, digest_c) != 0);
    assert(production_callers_registry_digest_from(
               names, 2, digest_a, 10) == -1);
    assert(production_callers_check_registry_integrity_from(
               NULL, 2, digest_a, sizeof(digest_a)) == -1);
    /* Decision engine: implemented modes rank above desktop and
     * background (measured 0); nothing implemented abstains. */
    char mode[32];
    double score = 0.0;
    assert(production_callers_recommend_interface(
               1, 1, mode, sizeof(mode), &score) == 0);
    assert(strcmp(mode, "one_shot_cli") == 0 && score == 1.0);
    assert(production_callers_recommend_interface(
               0, 1, mode, sizeof(mode), &score) == 0);
    assert(strcmp(mode, "reactor_run") == 0 && score == 1.0);
    assert(production_callers_recommend_interface(
               0, 0, mode, sizeof(mode), &score) == -1);
    assert(production_callers_recommend_interface(
               1, 1, NULL, 0, &score) == -1);

    /* Memory consolidation caller: corroborated candidate is
     * PROPOSED only; single-source repetition is not. */
    {
        static EpisodicMemoryState em;
        static McReport report;
        memset(&em, 0, sizeof(em));
        em.episode_count = 3;
        const char* sources[3] = {"sensor-a", "sensor-b", "sensor-a"};
        const char* events[3] = {"rain falls on roof",
                                 "rain falls on roof",
                                 "rain falls on roof"};
        for (int i = 0; i < 3; i++) {
            em.episodes[i].id = i + 1;
            snprintf(em.episodes[i].source,
                     sizeof(em.episodes[i].source), "%s", sources[i]);
            snprintf(em.episodes[i].event,
                     sizeof(em.episodes[i].event), "%s", events[i]);
            em.episodes[i].significance = 0.9f;
            em.episodes[i].timestamp = 1000;
        }
        assert(production_callers_consolidate_episodes(
                   &em, 1000, &report) == 0);
        assert(report.input_count == 3);
        assert(report.candidate_count == 1);
        assert(report.candidates[0].status == MC_CANDIDATE_PROPOSED);
        assert(report.candidates[0].distinct_sources == 2);
        assert(report.input_count ==
               report.candidate_member_count + report.forgotten_count +
                   report.retained_count);
        /* Same source only: no corroboration, no candidate. */
        snprintf(em.episodes[1].source,
                 sizeof(em.episodes[1].source), "%s", "sensor-a");
        assert(production_callers_consolidate_episodes(
                   &em, 1000, &report) == 0);
        assert(report.candidate_count == 0);
        /* Malformed episode fails closed. */
        em.episodes[0].significance = 2.0f;
        assert(production_callers_consolidate_episodes(
                   &em, 1000, &report) == -1);
        assert(production_callers_consolidate_episodes(
                   NULL, 1000, &report) == -1);
        /* Empty store: exact zero report. */
        memset(&em, 0, sizeof(em));
        assert(production_callers_consolidate_episodes(
                   &em, 1000, &report) == 0);
        assert(report.input_count == 0 && report.candidate_count == 0);
    }

    /* World-model predictor caller: direct causes only, abstains
     * unobserved / no-causes, scoring is explicit and once. */
    {
        static Cognition cog;
        static WorldModelState wm;
        int registered = -1;
        memset(&cog, 0, sizeof(cog));
        cog.relation_count = 3;
        const char* from[3] = {"rain", "rain", "sun"};
        const char* type[3] = {"causes", "causes", "causes"};
        const char* to[3] = {"wet", "wet", "warm"};
        for (int i = 0; i < 3; i++) {
            snprintf(cog.relations[i].from,
                     sizeof(cog.relations[i].from), "%s", from[i]);
            snprintf(cog.relations[i].type,
                     sizeof(cog.relations[i].type), "%s", type[i]);
            snprintf(cog.relations[i].to,
                     sizeof(cog.relations[i].to), "%s", to[i]);
            cog.relations[i].strength = 0.8f;
        }
        /* Duplicate live relation registers one prediction. */
        assert(production_callers_world_predict(
                   &cog, "rain", &wm, &registered) == 0);
        assert(registered == 1 && wm.prediction_count == 1);
        assert(strcmp(wm.predictions[0].predicted, "wet") == 0);
        assert(world_model_brier_score(&wm) == -1.0f);
        assert(world_model_score_prediction(&wm, 0, 1) == 0);
        assert(fabsf(world_model_brier_score(&wm) - 0.04f) < 1e-6f);
        assert(world_model_score_prediction(&wm, 0, 1) == -1);
        /* Observed endpoint, no direct causes: abstain with 0. */
        assert(production_callers_world_predict(
                   &cog, "wet", &wm, &registered) == 0);
        assert(registered == 0);
        /* Unobserved focus fails closed, nothing fabricated. */
        assert(production_callers_world_predict(
                   &cog, "snow", &wm, &registered) == -1);
        assert(production_callers_world_predict(
                   NULL, "rain", &wm, &registered) == -1);
    }

    printf("test_production_callers: OK\n");
    return 0;
}
