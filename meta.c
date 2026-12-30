#include "meta.h"
#include "ecc.h"
#include "inference.h"
#include "cognition.h"
#include "semantic_web.h"
#include "memory_safety.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

static meta_state ms;

void meta_init(void) {
    memset(&ms, 0, sizeof(ms));
    ms.self_quality = 0.5f;
}

meta_state* meta_get(void) {
    return &ms;
}

void meta_record_interaction(const char* response) {
    if (!response) return;
    ms.total_interactions++;

    static char last[256] = {0};
    if (last[0] && strcmp(last, response) == 0) {
        ms.repetitions++;
        ms.self_quality = fmaxf(0.1f, ms.self_quality - 0.02f);
    } else {
        ms.unique_responses++;
        ms.self_quality = fminf(1.0f, ms.self_quality + 0.01f);
    }
    safe_strcpy(last, response, sizeof(last));
}

int meta_decide_audit(void) {
    if (ms.audit_priority < 1.0f) return 0;
    ms.audit_priority = 0.0f;
    ms.audits_run++;
    return 1;
}

int meta_decide_inference(void) {
    if (ms.inference_priority < 1.0f) return 0;
    ms.inference_priority = 0.0f;
    ms.nodes_at_last_inference = semantic_web_node_count();
    ms.inferences_triggered++;
    return 1;
}

int meta_decide_evolve(void) {
    if (ms.evolve_priority < 1.0f) return 0;
    ms.evolve_priority = 0.0f;
    ms.interactions_at_last_evolve = ms.total_interactions;
    return 1;
}

static void accumulate_priorities(void) {
    int node_count = semantic_web_node_count();

    float audit_gain = 0.02f;
    if (ms.repetitions > ms.unique_responses && ms.total_interactions > 5)
        audit_gain += 0.15f;
    if (ms.self_quality < 0.3f)
        audit_gain += 0.10f;
    if (ms.total_interactions > 0 && ms.total_interactions % 15 == 0)
        audit_gain += 0.25f;
    ms.audit_priority = fminf(2.0f, ms.audit_priority + audit_gain);

    float infer_gain = 0.03f;
    int new_nodes = node_count - ms.nodes_at_last_inference;
    if (new_nodes > 0)
        infer_gain += (float)new_nodes * 0.08f;
    if (node_count > 5)
        infer_gain += 0.04f;
    ms.inference_priority = fminf(2.0f, ms.inference_priority + infer_gain);

    float evolve_gain = 0.01f;
    if (ms.self_quality < 0.4f && ms.total_interactions > 5)
        evolve_gain += 0.08f;
    int interactions_since_evolve = ms.total_interactions - ms.interactions_at_last_evolve;
    evolve_gain += (float)interactions_since_evolve * 0.005f;
    ms.evolve_priority = fminf(2.0f, ms.evolve_priority + evolve_gain);

    float goal_gain = 0.0f;
    if (node_count > 2 && ms.total_interactions > 3) {
        for (int i = 0; i < node_count; i++) {
            const web_node* wn = semantic_web_node(i);
            if (wn && wn->familiarity < 0.4f && wn->definition[0] == '\0') {
                goal_gain = 0.15f;
                break;
            }
        }
    }
    ms.goal_priority = fminf(2.0f, ms.goal_priority + goal_gain);
}

static int decide_goal(void) {
    if (ms.goal_priority < 1.0f) return 0;
    ms.goal_priority = 0.0f;
    Cognition* cognition = cognition_module_state();
    if (!cognition) return 0;
    int node_count = semantic_web_node_count();
    for (int i = 0; i < node_count; i++) {
        const web_node* wn = semantic_web_node(i);
        if (!wn || strlen(wn->word) >= sizeof(cognition->concepts[0].name) ||
            wn->familiarity >= 0.4f || wn->definition[0] != '\0' ||
            wn->edge_count <= 0) continue;
        float priority = fmaxf(0.0f, fminf(1.0f, 1.0f - wn->familiarity));
        if (cognition_agency_propose_goal(cognition, wn->word, priority) >= 0) {
            ms.goals_proposed++;
            return 1;
        }
    }
    return 0;
}

void meta_tick(void) {
    accumulate_priorities();

    if (meta_decide_audit()) {
        ecc_report(0);
        int fixed = ecc_check_consistency();
        if (fixed > 0)
            printf("[META] Consistency check fixed %d issue(s).\n", fixed);
    }

    if (meta_decide_inference()) {
        int before = inference_get()->inferences_made;
        inference_tick();
        int after = inference_get()->inferences_made;
        if (after > before)
            printf("[META] Inferred %d new connection(s).\n", after - before);
    }

    if (meta_decide_evolve()) {
        semantic_web_evolve();
        printf("[META] Evolved semantic web.\n");
    }

    if (decide_goal()) {
        printf("[META] Proposed agency goal.\n");
    }

    /* Plans are owned and advanced by cognition's bounded agency loop. */
    Cognition* cognition = cognition_module_state();
    if (cognition) {
        ms.goals_completed = 0;
        for (int i = 0; i < cognition->goal_count; ++i)
            if (cognition->goals[i].status == 2) ms.goals_completed++;
    }
}
