#include "inference.h"
#include "semantic_web.h"
#include "knowledge_graph.h"
#include "memory_safety.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>


static inference_state state;

void inference_init(void) {
    state.inferences_made = 0;
    state.inferences_applied = 0;
    state.inference_quality = 0.5f;
    srand((unsigned int)time(NULL));
}

inference_state* inference_get(void) {
    return &state;
}

/* Canonical predicate name for a closed link type. The closure only
 * ever closes causes/is_a, so anything else maps to "causes" defensively
 * and is never reached in practice. */
/* The legacy connection-strength accessor is type-blind. Inference
 * decisions must distinguish parallel edges between the same nodes. */
static int has_edge_of_type(int from, int to, link_type type) {
    const web_node* node = semantic_web_node(from);
    if (!node) return 0;
    for (int e = 0; e < node->edge_count; e++) {
        if (node->edges[e].target == to && node->edges[e].type == type)
            return 1;
    }
    return 0;
}

static const char* predicate_for_link(link_type type) {
    if (type == link_is_a) return "is_a";
    return "causes";
}

/* Strength of one premise edge, type-specific. Returns 0.5 when the
 * premise edge carries no strength (design §2.4: "if a premise has no
 * strength use 0.5"). */
static float premise_strength(int from, int to, link_type type) {
    const web_node* w = semantic_web_node(from);
    if (!w) return 0.5f;
    for (int e = 0; e < w->edge_count; e++) {
        if (w->edges[e].target == to && w->edges[e].type == type) {
            return w->edges[e].strength;
        }
    }
    return 0.5f;
}

/* Canonical assertion id of one premise link, or 0 when the premise has
 * no canonical assertion (the premise was learned before the mirror
 * existed, or lives only in the web). premise_count is recorded honestly:
 * only ids that exist are listed. */
static uint64_t premise_assertion_id(int from, int to, link_type type) {
    const web_node* wf = semantic_web_node(from);
    const web_node* wt = semantic_web_node(to);
    if (!wf || !wt) return 0;
    Assertion found[4];
    int n = kg_assert_query_all(wf->word, predicate_for_link(type), wt->word,
                                -1, found, 4);
    if (n > 0) return found[0].id;
    return 0;
}

/* Record one closure-derived link as a DERIVED assertion in the
 * canonical store: confidence = product of premise confidences x 0.9,
 * premises listed when they exist in the store. A failed proposal is
 * reported on stderr and never blocks the derived web link. */
static void record_derived_assertion(int from, int to, link_type type,
                                     float confidence,
                                     const uint64_t* premises, int premise_count) {
    const web_node* wf = semantic_web_node(from);
    const web_node* wt = semantic_web_node(to);
    if (!wf || !wt) return;

    Assertion a;
    memset(&a, 0, sizeof(a));
    safe_strcpy(a.subject, wf->word, sizeof(a.subject));
    safe_strcpy(a.predicate, predicate_for_link(type), sizeof(a.predicate));
    safe_strcpy(a.object, wt->word, sizeof(a.object));
    a.category = (type == link_is_a) ? ASSERT_FORMAL : ASSERT_INTERPRETIVE;
    a.source_type = SRC_INFERENCE;
    safe_strcpy(a.source_id, "inference", sizeof(a.source_id));
    safe_strcpy(a.method, "transitive-closure", sizeof(a.method));
    a.episode_id = -1;
    a.confidence = confidence;
    a.status = ASSERT_PROPOSED;
    a.created_at = time(NULL);
    a.updated_at = a.created_at;
    a.supersedes_id = -1;
    a.retracts_id = -1;
    a.premise_count = 0;
    for (int i = 0; i < premise_count && i < 4; i++) {
        a.premise_ids[a.premise_count++] = premises[i];
    }
    safe_strcpy(a.derivation_method, "transitive-closure",
                sizeof(a.derivation_method));
    a.retraction_reason[0] = '\0';

    int64_t id = kg_assert_add(&a);
    if (id < 0) {
        fprintf(stderr,
                "[inference] kg_assert_add failed for derived '%s %s %s' "
                "(confidence %.2f); derived web link kept.\n",
                wf->word, a.predicate, wt->word, (double)confidence);
    }
}

int inference_transitive_closure(void) {
    int count = 0;
    int n = semantic_web_node_count();

    for (int a = 0; a < n; a++) {
        const web_node* wa = semantic_web_node(a);
        if (!wa) continue;

        for (int ea = 0; ea < wa->edge_count; ea++) {
            int b = wa->edges[ea].target;
            link_type type_ab = wa->edges[ea].type;
            /* "related" is not transitive and is not closed. Only
             * causes/is_a close. */
            if (type_ab != link_causes && type_ab != link_is_a) continue;

            const web_node* wb = semantic_web_node(b);
            if (!wb) continue;

            for (int eb = 0; eb < wb->edge_count; eb++) {
                int c = wb->edges[eb].target;
                if (c == a) continue;
                link_type type_bc = wb->edges[eb].type;
                if (type_bc != type_ab) continue;

                if (!has_edge_of_type(a, c, type_ab)) {
                    /* Derived confidence: product of the two premise
                     * edge strengths x 0.9 (the cognition_reason
                     * factor). Premise ids are recorded only when the
                     * premises exist in the canonical store. */
                    float conf = premise_strength(a, b, type_ab) *
                                 premise_strength(b, c, type_bc) * 0.9f;
                    if (conf < 0.0f) conf = 0.0f;
                    if (conf > 1.0f) conf = 1.0f;
                    uint64_t premises[2];
                    int premise_count = 0;
                    uint64_t pa = premise_assertion_id(a, b, type_ab);
                    uint64_t pb = premise_assertion_id(b, c, type_bc);
                    if (pa != 0) premises[premise_count++] = pa;
                    if (pb != 0) premises[premise_count++] = pb;
                    record_derived_assertion(a, c, type_ab, conf,
                                             premises, premise_count);
                    /* Mark the web link derived so an inferred link is
                     * distinguishable from a learned one on disk. */
                    const web_node* wc = semantic_web_node(c);
                    if (wc) {
                        if (semantic_web_link_derived(wa->word, wc->word,
                                                      (int)type_ab, 0.5f,
                                                      "transitive-closure") != 0) {
                            fprintf(stderr,
                                    "[inference] semantic_web_link_derived failed "
                                    "for '%s %s %s'; derived assertion kept.\n",
                                    wa->word, predicate_for_link(type_ab), wc->word);
                        }
                    }
                    count++;
                }
            }
        }
    }

    if (count > 0) {
        state.inferences_made += count;
        state.inferences_applied += count;
        AGI_REPORT(semantic_web_save(), "inference_transitive_closure: saving semantic web");
    }
    return count;
}

int inference_symmetry(void) {
    int count = 0;
    int n = semantic_web_node_count();

    for (int a = 0; a < n; a++) {
        const web_node* wa = semantic_web_node(a);
        if (!wa) continue;

        for (int e = 0; e < wa->edge_count; e++) {
            int b = wa->edges[e].target;
            link_type type = wa->edges[e].type;
            if (type == link_causes || type == link_is_a) continue;

            if (!has_edge_of_type(b, a, type)) {
                semantic_web_link(b, a, type);
                count++;
            }
        }
    }

    if (count > 0) {
        state.inferences_made += count;
        state.inferences_applied += count;
        AGI_REPORT(semantic_web_save(), "inference_symmetry: saving semantic web");
    }
    return count;
}

int inference_categorize(void) {
    int count = 0;
    int n = semantic_web_node_count();

    for (int a = 0; a < n; a++) {
        const web_node* wa = semantic_web_node(a);
        if (!wa) continue;
        if (wa->definition[0]) continue;

        int is_a_targets[MAX_WEB_EDGES];
        int is_a_count = 0;
        for (int e = 0; e < wa->edge_count; e++) {
            if (wa->edges[e].type == link_is_a) {
                if (is_a_count < MAX_WEB_EDGES) is_a_targets[is_a_count++] = wa->edges[e].target;
            }
        }

        for (int i = 0; i < is_a_count; i++) {
            const web_node* parent = semantic_web_node(is_a_targets[i]);
            if (!parent || !parent->definition[0]) continue;
            if (wa->definition[0]) break;
            char def[512] = {0};
            safe_snprintf(def, sizeof(def), "a type of %s", parent->word);
            web_node* wm = (web_node*)wa;
            safe_strcpy(wm->definition, def, sizeof(wm->definition));
            count++;
        }
    }

    if (count > 0) AGI_REPORT(semantic_web_save(), "inference_categorize: saving semantic web");
    return count;
}

void inference_tick(void) {
    int total = inference_transitive_closure();
    total += inference_symmetry();
    total += inference_categorize();
    if (total > 0) {
        state.inference_quality = fminf(1.0f, state.inference_quality + 0.02f);
    }
}
