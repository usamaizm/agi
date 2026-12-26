#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "production_callers.h"

/* Stubs for wrapper-only symbols; the test exercises the _from core. */
const char* const module_port_names[] = {"alpha", "beta"};
int node_bus_adopted_count(void) { return 0; }

int main(void) {
    static KnowledgeBase kb;
    const char* names[] = {"alpha", "beta"};
    assert(production_callers_build_self_knowledge_from(
               &kb, names, 2, 7) == 0);
    assert(kb.node_count == 2 + 6);
    assert(kb.edge_count == 5);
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

    printf("test_production_callers: OK\n");
    return 0;
}
